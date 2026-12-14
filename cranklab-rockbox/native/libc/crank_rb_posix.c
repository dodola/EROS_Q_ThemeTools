/* Compile this unit with newlib, apart from the Rockbox firmware headers. */
#include "crank_rb_libc.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <reent.h>
#include <setjmp.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/times.h>
#include <time.h>
#include <unistd.h>

#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC 4
#endif

enum { STREAM_FIRST_FILE = 3 };

static unsigned char *heap_begin;
static size_t heap_end, heap_used;
static uint32_t start_tick;
static jmp_buf exit_target;
static int exit_guard;
static int exit_status;

/* Link --wrap=exit,--wrap=_exit so Rockbox CRT keeps its original symbols. */
void __real_exit(int status) __attribute__((noreturn));
void __real__exit(int status) __attribute__((noreturn));
void __wrap_exit(int status) __attribute__((noreturn));
void __wrap__exit(int status) __attribute__((noreturn));

int rb_crank_libc_run(int (*entry)(void *), void *context)
{
    if (exit_guard || !entry)
        return -1;
    exit_guard = 1;
    int status;
    if (setjmp(exit_target) == 0)
        status = entry(context);
    else
        status = exit_status;
    exit_guard = 0;
    return status;
}

void __wrap_exit(int status)
{
    if (!exit_guard)
        __real_exit(status);
    exit_status = status;
    longjmp(exit_target, 1);
}

void __wrap__exit(int status)
{
    if (!exit_guard)
        __real__exit(status);
    __wrap_exit(status);
}

int crank_newlib_set_heap(void *buffer, size_t size)
{
    size_t skip = (size_t)(-(uintptr_t)buffer) & 15;
    if (!buffer || skip >= size)
        return -1;
    heap_begin = (unsigned char *)buffer + skip;
    heap_end = size - skip;
    heap_used = 0;
    start_tick = rb_crank_fs_ticks();
    return 0;
}

static int fs_errno(void)
{
    int error = rb_crank_fs_errno();
    return error ? error : EIO;
}

static int fail(struct _reent *reent, int error)
{
    reent->_errno = error;
    return -1;
}

static int fs_result(struct _reent *reent, int result)
{
    return result >= 0 ? result : fail(reent, fs_errno());
}

/* Rockbox file APIs take absolute paths. Keep file names and UTF-8 intact. */
static const char *absolute_path(struct _reent *reent, const char *path,
                                 char buffer[CRANK_RB_PATH_MAX])
{
    if (!path || !path[0]) {
        fail(reent, ENOENT);
        return NULL;
    }
    if (path[0] == '/')
        return path;
    size_t length = strlen(path);
    if (length >= CRANK_RB_PATH_MAX - 1) {
        fail(reent, ENAMETOOLONG);
        return NULL;
    }
    buffer[0] = '/';
    memcpy(buffer + 1, path, length + 1);
    return buffer;
}

void *_sbrk_r(struct _reent *reent, ptrdiff_t increment)
{
    /* Releasing heap pages is optional. Newlib can recycle free blocks. */
    if (!heap_begin || increment < 0 ||
        (size_t)increment > heap_end - heap_used) {
        fail(reent, ENOMEM);
        return (void *)-1;
    }
    unsigned char *current = heap_begin + heap_used;
    heap_used += (size_t)increment;
    return current;
}

int _open_r(struct _reent *reent, const char *path, int flags, int mode)
{
    char buffer[CRANK_RB_PATH_MAX];
    (void) mode;
    const char *name = absolute_path(reent, path, buffer);
    if (!name)
        return -1;
    unsigned native_flags = flags & O_ACCMODE;
    if (flags & O_APPEND) native_flags |= CRANK_RB_OPEN_APPEND;
    if (flags & O_CREAT) native_flags |= CRANK_RB_OPEN_CREATE;
    if (flags & O_TRUNC) native_flags |= CRANK_RB_OPEN_TRUNCATE;
    if (flags & O_EXCL) native_flags |= CRANK_RB_OPEN_EXCLUSIVE;
    if (native_flags % 4 > CRANK_RB_OPEN_BOTH)
        return fail(reent, EINVAL);
    int fd = rb_crank_fs_open(name, native_flags);
    return fd >= 0 ? fd + STREAM_FIRST_FILE : fail(reent, fs_errno());
}

int _close_r(struct _reent *reent, int fd)
{
    if (fd < 0) return fail(reent, EBADF);
    if (fd < STREAM_FIRST_FILE) return 0;
    return fs_result(reent, rb_crank_fs_close(fd - STREAM_FIRST_FILE));
}

_ssize_t _read_r(struct _reent *reent, int fd, void *data, size_t size)
{
    if (fd == STDIN_FILENO) return 0;
    if (fd < STREAM_FIRST_FILE) return fail(reent, EBADF);
    return fs_result(reent, rb_crank_fs_read(fd - STREAM_FIRST_FILE, data, size));
}

_ssize_t _write_r(struct _reent *reent, int fd, const void *data, size_t size)
{
    if (fd == STDOUT_FILENO || fd == STDERR_FILENO)
        return size;
    if (fd < STREAM_FIRST_FILE) return fail(reent, EBADF);
    return fs_result(reent, rb_crank_fs_write(fd - STREAM_FIRST_FILE, data, size));
}

_off_t _lseek_r(struct _reent *reent, int fd, _off_t offset, int whence)
{
    if (fd < 0) return fail(reent, EBADF);
    if (fd < STREAM_FIRST_FILE) return fail(reent, ESPIPE);
    long position = rb_crank_fs_seek(fd - STREAM_FIRST_FILE, offset, whence);
    return position >= 0 ? position : fail(reent, fs_errno());
}

static void fill_stat(struct stat *result, const CrankRbFileInfo *info)
{
    memset(result, 0, sizeof(*result));
    result->st_mode = (info->directory ? S_IFDIR | 0555 : S_IFREG | 0444);
    if (!info->read_only)
        result->st_mode |= 0222;
    result->st_size = info->size;
    result->st_mtime = info->mtime;
    result->st_ctime = info->mtime;
    result->st_atime = info->mtime;
    result->st_nlink = 1;
}

int _stat_r(struct _reent *reent, const char *path, struct stat *result)
{
    char buffer[CRANK_RB_PATH_MAX];
    const char *name = absolute_path(reent, path, buffer);
    if (!name) return -1;
    CrankRbFileInfo info;
    if (rb_crank_fs_stat(name, &info) < 0)
        return fail(reent, fs_errno());
    fill_stat(result, &info);
    return 0;
}

int _fstat_r(struct _reent *reent, int fd, struct stat *result)
{
    if (fd < 0) return fail(reent, EBADF);
    if (fd < STREAM_FIRST_FILE) {
        memset(result, 0, sizeof(*result));
        result->st_mode = S_IFCHR | 0666;
        result->st_nlink = 1;
        return 0;
    }
    CrankRbFileInfo info;
    if (rb_crank_fs_fstat(fd - STREAM_FIRST_FILE, &info) < 0)
        return fail(reent, fs_errno());
    fill_stat(result, &info);
    return 0;
}

int _unlink_r(struct _reent *reent, const char *path)
{
    char buffer[CRANK_RB_PATH_MAX];
    const char *name = absolute_path(reent, path, buffer);
    return name ? fs_result(reent, rb_crank_fs_unlink(name)) : -1;
}

int _rename_r(struct _reent *reent, const char *old_path, const char *new_path)
{
    char old_buffer[CRANK_RB_PATH_MAX], new_buffer[CRANK_RB_PATH_MAX];
    const char *source = absolute_path(reent, old_path, old_buffer);
    const char *destination = absolute_path(reent, new_path, new_buffer);
    if (!source || !destination)
        return -1;
    return fs_result(reent, rb_crank_fs_rename(source, destination));
}

int _mkdir(const char *path, mode_t mode)
{
    char buffer[CRANK_RB_PATH_MAX];
    const char *name = absolute_path(_REENT, path, buffer);
    (void) mode;
    return name ? fs_result(_REENT, rb_crank_fs_mkdir(name)) : -1;
}

int _rmdir(const char *path)
{
    char buffer[CRANK_RB_PATH_MAX];
    const char *name = absolute_path(_REENT, path, buffer);
    return name ? fs_result(_REENT, rb_crank_fs_rmdir(name)) : -1;
}

struct CrankRbDir {
    void *rockbox_dir;
    struct dirent entry;
};

DIR *opendir(const char *path)
{
    char buffer[CRANK_RB_PATH_MAX];
    const char *name = absolute_path(_REENT, path, buffer);
    if (!name)
        return NULL;
    DIR *dir = malloc(sizeof(*dir));
    if (!dir)
        return NULL;
    dir->rockbox_dir = rb_crank_fs_opendir(name);
    if (!dir->rockbox_dir) {
        int error = fs_errno();
        free(dir);
        errno = error;
        return NULL;
    }
    return dir;
}

struct dirent *readdir(DIR *dir)
{
    if (!dir) {
        errno = EBADF;
        return NULL;
    }
    CrankRbFileInfo info;
    int result = rb_crank_fs_readdir(dir->rockbox_dir, dir->entry.d_name, &info);
    if (result <= 0) {
        if (result < 0) errno = fs_errno();
        return NULL;
    }
    dir->entry.d_ino = 0;
    dir->entry.d_type = info.directory ? DT_DIR : DT_REG;
    return &dir->entry;
}

int closedir(DIR *dir)
{
    if (!dir)
        return fail(_REENT, EBADF);
    int result = rb_crank_fs_closedir(dir->rockbox_dir);
    int error = result < 0 ? fs_errno() : 0;
    free(dir);
    return error ? fail(_REENT, error) : 0;
}

int _isatty_r(struct _reent *reent, int fd)
{
    if (fd >= 0 && fd < STREAM_FIRST_FILE) return 1;
    reent->_errno = fd < 0 ? EBADF : ENOTTY;
    return 0;
}

int _gettimeofday_r(struct _reent *reent, struct timeval *time, void *timezone)
{
    (void) reent;
    (void) timezone;
    if (time) {
        time->tv_sec = rb_crank_fs_epoch();
        time->tv_usec = (uint64_t)(rb_crank_fs_ticks() % rb_crank_fs_hz()) *
                        1000000 / rb_crank_fs_hz();
    }
    return 0;
}

int clock_gettime(clockid_t clock_id, struct timespec *time)
{
    if (clock_id == CLOCK_REALTIME) {
        struct timeval wall;
        _gettimeofday_r(_REENT, &wall, NULL);
        time->tv_sec = wall.tv_sec;
        time->tv_nsec = wall.tv_usec * 1000;
        return 0;
    }
    if (clock_id != CLOCK_MONOTONIC)
        return fail(_REENT, EINVAL);
    uint32_t ticks = rb_crank_fs_ticks() - start_tick;
    unsigned hz = rb_crank_fs_hz();
    time->tv_sec = ticks / hz;
    time->tv_nsec = (uint64_t)(ticks % hz) * 1000000000 / hz;
    return 0;
}

clock_t _times_r(struct _reent *reent, struct tms *times)
{
    (void) reent;
    clock_t value = (uint64_t)(rb_crank_fs_ticks() - start_tick) *
                    CLOCKS_PER_SEC / rb_crank_fs_hz();
    if (times) {
        memset(times, 0, sizeof(*times));
        times->tms_utime = value;
    }
    return value;
}

int _getpid_r(struct _reent *reent) { (void) reent; return 1; }
int _kill_r(struct _reent *reent, int pid, int sig)
{
    if (pid == 1 && sig == 0) return 0;
    return fail(reent, ESRCH);
}

int _link_r(struct _reent *reent, const char *old_path, const char *new_path)
{
    (void) old_path;
    (void) new_path;
    return fail(reent, ENOSYS);
}

void *_sbrk(ptrdiff_t size) { return _sbrk_r(_REENT, size); }
void *sbrk(ptrdiff_t size) { return _sbrk_r(_REENT, size); }
int _open(const char *path, int flags, ...) { return _open_r(_REENT, path, flags, 0); }
int _close(int fd) { return _close_r(_REENT, fd); }
_ssize_t _read(int fd, void *data, size_t size) { return _read_r(_REENT, fd, data, size); }
_ssize_t _write(int fd, const void *data, size_t size) { return _write_r(_REENT, fd, data, size); }
_off_t _lseek(int fd, _off_t offset, int whence) { return _lseek_r(_REENT, fd, offset, whence); }
int _stat(const char *path, struct stat *result) { return _stat_r(_REENT, path, result); }
int _fstat(int fd, struct stat *result) { return _fstat_r(_REENT, fd, result); }
int _isatty(int fd) { return _isatty_r(_REENT, fd); }
int _unlink(const char *path) { return _unlink_r(_REENT, path); }
int _rename(const char *from, const char *to) { return _rename_r(_REENT, from, to); }
int _gettimeofday(struct timeval *time, void *zone) { return _gettimeofday_r(_REENT, time, zone); }
int stat(const char *path, struct stat *result) { return _stat_r(_REENT, path, result); }
int fstat(int fd, struct stat *result) { return _fstat_r(_REENT, fd, result); }
int mkdir(const char *path, mode_t mode) { return _mkdir(path, mode); }
int rmdir(const char *path) { return _rmdir(path); }
int unlink(const char *path) { return _unlink(path); }
int gettimeofday(struct timeval *time, void *zone) { return _gettimeofday(time, zone); }
clock_t times(struct tms *result) { return _times_r(_REENT, result); }
int getpid(void) { return _getpid_r(_REENT); }
int kill(int pid, int signal) { return _kill_r(_REENT, pid, signal); }

int access(const char *path, int mode)
{
    struct stat info;
    if (mode & ~(R_OK | W_OK | X_OK))
        return fail(_REENT, EINVAL);
    if (stat(path, &info) < 0)
        return -1;
    if (((mode & W_OK) && !(info.st_mode & S_IWUSR)) ||
        ((mode & X_OK) && !(info.st_mode & S_IXUSR)))
        return fail(_REENT, EACCES);
    return 0;
}

char *getcwd(char *buffer, size_t size)
{
    if (!buffer) {
        if (!size) size = 2;
        if (size < 2) {
            errno = ERANGE;
            return NULL;
        }
        buffer = malloc(size);
        if (!buffer) return NULL;
    }
    if (size < 2) {
        errno = ERANGE;
        return NULL;
    }
    buffer[0] = '/';
    buffer[1] = '\0';
    return buffer;
}
