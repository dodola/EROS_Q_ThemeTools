param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('Pack', 'Unpack')]
    [string] $Action
)

$ErrorActionPreference = 'Stop'
$scriptPath = $MyInvocation.MyCommand.Path
$toolsPath = Split-Path -Parent $scriptPath
$workspace = Split-Path -Parent $toolsPath

function Test-IsAdministrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

function Invoke-FirmwareTool($Tool, [string[]] $Arguments, [switch] $CheckExtraction) {
    $toolPath = Join-Path $toolsPath $Tool
    Assert-NonEmptyFile $toolPath
    # Windows PowerShell can represent native stderr as non-terminating errors.
    $ErrorActionPreference = 'Continue'
    $global:LASTEXITCODE = -1
    if ($CheckExtraction) {
        $output = & $toolPath @Arguments 2>&1
        $exitCode = $global:LASTEXITCODE
        $output | ForEach-Object { Write-Host $_ }
        if ($output -match '(?i)\b(?:warn(?:ing)?|error|fail(?:ed|ure)?)\b') {
            throw "$Tool reported incomplete extraction."
        }
    } else {
        if ($Tool -eq 'mkfs.ubifs\mkfs.ubifs') {
            # The bundled executable has no .exe suffix and is launched by cmd.exe.
            & (Join-Path $env:SystemRoot 'System32\cmd.exe') /d /c 'tools\mkfs.ubifs\mkfs.ubifs' @Arguments
        } else {
            & $toolPath @Arguments
        }
        $exitCode = $global:LASTEXITCODE
    }
    if ($exitCode -ne 0) { throw "$Tool exited with code $exitCode." }
}

function Assert-NonEmptyFile($Path) {
    $file = Get-Item -LiteralPath $Path -Force -ErrorAction SilentlyContinue
    if ($file -isnot [IO.FileInfo] -or $file.Length -eq 0) {
        throw "Missing or empty file: $Path"
    }
}

function Assert-UpdatePackage($Directory) {
    $manifestPath = Join-Path $Directory 'update.txt'
    Assert-NonEmptyFile $manifestPath
    Assert-NonEmptyFile (Join-Path $Directory 'version.txt')
    $manifest = [IO.File]::ReadAllText($manifestPath)

    $md5 = [Security.Cryptography.MD5]::Create()
    try {
        foreach ($section in @('kernel', 'rootfs')) {
            $fileName = @{ kernel = 'uimage.bin'; rootfs = 'system.ubi' }[$section]
            $block = [regex]::Match($manifest, "(?im)^\s*$section\s*=\s*\{([^}]+)\}").Groups[1].Value
            $pathPattern = [regex]::Escape("autoupdate/$fileName")
            $expected = [regex]::Match($block, '(?im)^\s*md5\s*=\s*([0-9a-f]{32})\s*$').Groups[1].Value
            if ($block -notmatch "(?im)^\s*file_path\s*=\s*$pathPattern\s*$" -or !$expected) {
                throw "Invalid manifest entry: $section"
            }
            $imagePath = Join-Path $Directory $fileName
            Assert-NonEmptyFile $imagePath
            $stream = [IO.File]::OpenRead($imagePath)
            try {
                $actual = [BitConverter]::ToString($md5.ComputeHash($stream)).Replace('-', '')
            } finally {
                $stream.Dispose()
            }
            if ($actual -ne $expected) { throw "MD5 mismatch: $fileName" }
        }
    } finally {
        $md5.Dispose()
    }
}

function Publish-StagedPaths([string[]] $Paths) {
    $backup = New-Item -ItemType Directory -Path (Join-Path $stage 'backup')
    $originals = New-Object System.Collections.Stack
    $published = New-Object System.Collections.Stack

    try {
        foreach ($path in $Paths) {
            $destination = Join-Path $workspace $path
            if (Test-Path -LiteralPath $destination) {
                $saved = Join-Path $backup.FullName (Split-Path -Leaf $path)
                Move-Item -LiteralPath $destination -Destination $saved
                $originals.Push($path)
            }
            Move-Item -LiteralPath (Join-Path $stage $path) -Destination $destination
            $published.Push($path)
        }
    } catch {
        $publishError = $_
        try {
            foreach ($path in $published) {
                Move-Item -LiteralPath (Join-Path $workspace $path) -Destination (Join-Path $stage $path)
            }
            foreach ($path in $originals) {
                $saved = Join-Path $backup.FullName (Split-Path -Leaf $path)
                Move-Item -LiteralPath $saved -Destination (Join-Path $workspace $path)
            }
        } catch {
            $script:preserveStage = $true
            throw "Publish failed: $publishError Rollback failed: $_ Recovery files: $stage"
        }
        throw $publishError
    }
}

function New-FirmwarePackage {
    if (!(Test-Path -LiteralPath 'system' -PathType Container)) { throw 'Missing system directory.' }
    Assert-NonEmptyFile (Join-Path $workspace 'perms.txt')
    Assert-NonEmptyFile (Join-Path $workspace 'autoupdate\update.txt')

    $stagedUpdate = New-Item -ItemType Directory -Path (Join-Path $stage 'autoupdate')
    Get-ChildItem -LiteralPath 'autoupdate' -Force | Where-Object { $_.Name -ne 'system.ubi' } |
        ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $stagedUpdate.FullName -Recurse -Force }

    # mkfs.ubifs uses the relative system paths recorded in the workspace's perms.txt.
    $image = Join-Path $stageName 'autoupdate\system.ubi'
    Invoke-FirmwareTool 'mkfs.ubifs\mkfs.ubifs' @('mkfs.ubifs', '-x', 'lzo', '-d', 'system', '-e', '0x1F000', '-c', '1024', '-m', '0x800', '-o', $image)
    Assert-NonEmptyFile (Join-Path $workspace $image)

    Push-Location -LiteralPath $stage
    try {
        Invoke-FirmwareTool 'rebuild_update.exe' @('-i', 'autoupdate\update.txt', '-o', 'autoupdate\update.txt', '-x', 'bootloader')
        Assert-UpdatePackage $stagedUpdate.FullName
        Invoke-FirmwareTool 'mkisofs.exe' @('-r', '-o', 'update_new.upt', 'autoupdate')
        Assert-NonEmptyFile (Join-Path $stage 'update_new.upt')
        Invoke-FirmwareTool '7z\7z.exe' @('t', 'update_new.upt')
    } finally {
        Pop-Location
    }
    Publish-StagedPaths @('autoupdate\system.ubi', 'autoupdate\update.txt', 'update_new.upt')
}

function Expand-FirmwarePackage {
    $archive = Join-Path $workspace 'update.upt'
    $stagedUpdate = Join-Path $stage 'autoupdate'
    Push-Location -LiteralPath $stage
    try {
        Invoke-FirmwareTool '7z\7z.exe' @('x', '-y', $archive, '-oautoupdate')
        # The firmware tools and manifest expect lowercase archive member names.
        foreach ($entry in (Get-ChildItem -LiteralPath $stagedUpdate -Force)) {
            $lower = $entry.Name.ToLowerInvariant()
            if ($entry.Name -ceq $lower) { continue }
            $temporary = [Guid]::NewGuid().ToString('N')
            Rename-Item -LiteralPath $entry.FullName -NewName $temporary
            Rename-Item -LiteralPath (Join-Path $stagedUpdate $temporary) -NewName $lower
        }
        Assert-UpdatePackage $stagedUpdate
        Invoke-FirmwareTool 'ubi_reader\ubireader_extract_files.exe' @('autoupdate\system.ubi', '-o', 'system', '-k') -CheckExtraction
        Assert-NonEmptyFile (Join-Path $stage 'perms.txt')
        Assert-NonEmptyFile (Join-Path $stage 'system\init')
        if (!(Test-Path -LiteralPath 'system\usr\resource\litegui' -PathType Container)) {
            throw 'Missing theme resources in the extracted system.'
        }
    } finally {
        Pop-Location
    }
    Publish-StagedPaths @('autoupdate', 'system', 'perms.txt')
}

$lock = $null
$stage = $null
$script:preserveStage = $false
try {
    if ($Action -eq 'Unpack') { Assert-NonEmptyFile (Join-Path $workspace 'update.upt') }
    if ($Action -eq 'Unpack' -and !(Test-IsAdministrator)) {
        $arguments = '-NoProfile -ExecutionPolicy Bypass -File "{0}" -Action Unpack' -f $scriptPath
        $elevated = Start-Process -FilePath (Join-Path $PSHOME 'powershell.exe') -ArgumentList $arguments -Verb RunAs -Wait -PassThru
        exit $elevated.ExitCode
    }

    $lock = New-Object IO.FileStream -ArgumentList @(
        (Join-Path $workspace '.firmware.lock'), [IO.FileMode]::OpenOrCreate,
        [IO.FileAccess]::ReadWrite, [IO.FileShare]::None, 4096, [IO.FileOptions]::DeleteOnClose
    )
    $stageName = '.firmware-' + [Guid]::NewGuid().ToString('N')
    $stage = (New-Item -ItemType Directory -Path (Join-Path $workspace $stageName)).FullName
    Push-Location -LiteralPath $workspace
    try {
        if ($Action -eq 'Pack') { New-FirmwarePackage } else { Expand-FirmwarePackage }
    } finally {
        Pop-Location
    }
    Write-Host "$Action completed."
} catch {
    [Console]::Error.WriteLine("${Action} failed: $_")
    exit 1
} finally {
    try {
        if ($stage -and !$script:preserveStage) { [IO.Directory]::Delete($stage, $true) }
    } catch {
        [Console]::Error.WriteLine("Could not clean temporary directory ${stage}: $_")
    } finally {
        if ($lock) { $lock.Dispose() }
    }
}
