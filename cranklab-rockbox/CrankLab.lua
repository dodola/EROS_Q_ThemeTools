-- Rockbox host for the CrankLab Crank Paddle example.
require("buttons")

local button = rb.buttons
local band = bit.band
local folder = rb.current_path()
local game_path = folder .. "/games/crank-paddle/main.lua"
local save_path = folder .. "/crank-paddle-score.txt"
local black = rb.lcd_rgbpack(0, 0, 0)
local white = rb.lcd_rgbpack(255, 255, 255)
local grey = rb.lcd_rgbpack(112, 112, 112)
local width, height = 320, 192
local left = (rb.LCD_WIDTH - width) / 2
local top = (rb.LCD_HEIGHT - height) / 2
local graphics = { kColorBlack = black, kColorWhite = white }
local input = 0
local save_error

local function scale(value)
    return (value * 4 + 2) / 5
end

function graphics.clear(color)
    rb.lcd_set_background(color)
    rb.lcd_set_foreground(color)
    rb.lcd_fillrect(left, top, width, height)
end

function graphics.setColor(color)
    rb.lcd_set_foreground(color)
end

function graphics.drawText(text, x, y)
    rb.lcd_putsxy(left + scale(x), top + scale(y), text)
end

local function half_circle(radius, y)
    local x = radius
    while x * x + y * y > radius * radius do
        x = x - 1
    end
    return x
end

function graphics.fillCircleAtPoint(x, y, radius)
    local cx, cy, r = left + scale(x), top + scale(y), scale(radius)
    for row = -r, r do
        local line = cy + row
        if line >= top and line < top + height then
            local half = half_circle(r, row)
            rb.lcd_hline(cx - half, cx + half, line)
        end
    end
end

function graphics.fillRoundRect(x, y, w, h, corner_radius)
    local dx, dy = left + scale(x), top + scale(y)
    local dw, dh = scale(x + w) - scale(x), scale(y + h) - scale(y)
    local radius = math.min(scale(corner_radius), dw / 2, (dh - 1) / 2)
    for row = 0, dh - 1 do
        local inset = 0
        if row < radius then
            inset = radius - half_circle(radius, radius - row)
        elseif row >= dh - radius then
            inset = radius - half_circle(radius, row - (dh - 1 - radius))
        end
        rb.lcd_hline(dx + inset, dx + dw - 1 - inset, dy + row)
    end
end

local datastore = {}

function datastore.read(name)
    if name ~= "score" then return nil end
    local file = io.open(save_path, "r")
    if not file then return nil end
    local best = tonumber(file:read("*l"))
    file:close()
    if best and best >= 0 then return { best = best } end
end

function datastore.write(data, name)
    assert(name == "score")
    local temporary = save_path .. ".tmp"
    local file, message = io.open(temporary, "w")
    if not file then save_error = message; return false end
    local written, write_message = file:write(tostring(data.best) .. "\n")
    local closed, close_message = file:close()
    if not written or not closed then
        save_error = write_message or close_message or "Could not write score"
        return false
    end
    local renamed, rename_message = os.rename(temporary, save_path)
    if not renamed then save_error = rename_message; return false end
    return true
end

local frequencies = { 262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494, 523 }
local playdate = {
    graphics = graphics,
    datastore = datastore,
    kButtonLeft = 1,
    kButtonRight = 2,
    sound = { kWaveSquare = 1, synth = {} },
}

function playdate.buttonIsPressed(key)
    return band(input, key) ~= 0
end

function playdate.sound.synth.new()
    return {
        playMIDINote = function(_, note, volume_percent, milliseconds)
            local frequency = frequencies[note - 59]
            if frequency then
                rb.beep_play(frequency, milliseconds, volume_percent * 20)
            end
        end,
    }
end

local function process_input()
    input = 0
    local held = rb.button_status()
    if band(held, button.BUTTON_PREV) ~= 0 then input = input + playdate.kButtonLeft end
    if band(held, button.BUTTON_NEXT) ~= 0 then input = input + playdate.kButtonRight end

    for _ = 1, 16 do
        local event = rb.button_get(false)
        if event == 0 then return true end
        if event == button.BUTTON_POWER or rb.default_event_handler(event) == rb.SYS_USB_CONNECTED then
            return false
        end
        local wheel = band(event, button.BUTTON_SCROLL_BACK + button.BUTTON_SCROLL_FWD)
        if band(event, button.BUTTON_REL) == 0 then
            if wheel == button.BUTTON_SCROLL_BACK then playdate.cranked(-12) end
            if wheel == button.BUTTON_SCROLL_FWD then playdate.cranked(12) end
        end
        if event == button.BUTTON_MENU or event == button.BUTTON_PLAY then playdate.AButtonDown() end
        if event == button.BUTTON_BACK then playdate.BButtonDown() end
    end
    return true
end

local function run()
    local game = assert(loadfile(game_path))
    setfenv(game, setmetatable({ playdate = playdate }, { __index = _G }))
    game()

    rb.lcd_set_background(grey)
    rb.lcd_clear_display()
    rb.lcd_set_foreground(white)
    rb.lcd_setfont(rb.FONT_SYSFIXED)
    rb.lcd_putsxy(left + 5, top + height + 6, "Wheel: move   Play: pause   Power: exit")

    local next_frame, phase = rb.current_tick(), 0
    while process_input() do
        playdate.update()
        rb.lcd_update()
        phase = phase + rb.HZ
        next_frame = next_frame + phase / 30
        phase = phase % 30
        local delay = next_frame - rb.current_tick()
        if delay > 0 then
            rb.sleep(delay)
        else
            next_frame = rb.current_tick()
            rb.yield()
        end
    end
    playdate.gameWillTerminate()
    if save_error then rb.splash(2 * rb.HZ, save_error) end
end

local foreground, background = rb.lcd_get_foreground(), rb.lcd_get_background()
local ok, message = pcall(run)
rb.lcd_set_foreground(foreground)
rb.lcd_set_background(background)
rb.lcd_setfont(rb.FONT_UI)
if not ok then rb.splash(3 * rb.HZ, tostring(message)) end
