/* Compile this unit with the Rockbox include paths, apart from newlib. */
#include "plugin.h"
#include <errno.h>
#include "crank_rb_libc.h"

static bool audio_buffer_owned;

int rb_crank_libc_init(void)
{
    size_t size = 0;
    rb->audio_stop();
    void *buffer = rb->plugin_get_audio_buffer(&size);
    audio_buffer_owned = buffer != NULL;
    if (buffer && crank_newlib_set_heap(buffer, size) == 0)
        return 0;
    rb_crank_libc_close();
    return -1;
}

void rb_crank_libc_close(void)
{
    if (audio_buffer_owned) {
        audio_buffer_owned = false;
        rb->plugin_release_audio_buffer();
    }
}

static void fs_set_error(int error)
{
    *rb->__errno() = error;
}

int rb_crank_fs_errno(void)
{
    int error = *rb->__errno();
    /* Rockbox follows Newlib's errno numbering except for EOVERFLOW. */
    return error == EOVERFLOW ? 139 : error;
}

int rb_crank_fs_open(const char *path, unsigned flags)
{
    int oflag = flags & 3;
    if (flags & CRANK_RB_OPEN_APPEND) oflag |= O_APPEND;
    if (flags & CRANK_RB_OPEN_CREATE) oflag |= O_CREAT;
    if (flags & CRANK_RB_OPEN_TRUNCATE) oflag |= O_TRUNC;
    if (flags & CRANK_RB_OPEN_EXCLUSIVE) oflag |= O_EXCL;
    return rb->open(path, oflag);
}

int rb_crank_fs_close(int fd) { return rb->close(fd); }
long rb_crank_fs_read(int fd, void *buf, size_t bytes) { return rb->read(fd, buf, bytes); }
long rb_crank_fs_write(int fd, const void *buf, size_t bytes) { return rb->write(fd, buf, bytes); }
long rb_crank_fs_seek(int fd, long offset, int origin) { return rb->lseek(fd, offset, origin); }
int rb_crank_fs_mkdir(const char *path) { return rb->mkdir(path); }
int rb_crank_fs_rmdir(const char *path) { return rb->rmdir(path); }
int rb_crank_fs_unlink(const char *path) { return rb->remove(path); }
int rb_crank_fs_rename(const char *from, const char *to) { return rb->rename(from, to); }
void *rb_crank_fs_opendir(const char *path) { return rb->opendir(path); }
int rb_crank_fs_closedir(void *dir) { return rb->closedir(dir); }

static void info_from_dir(CrankRbFileInfo *result, struct dirinfo info)
{
    result->directory = (info.attribute & ATTR_DIRECTORY) != 0;
    result->read_only = (info.attribute & ATTR_READ_ONLY) != 0;
    result->size = info.size;
    result->mtime = info.mtime;
}

int rb_crank_fs_readdir(void *dir, char *name, CrankRbFileInfo *result)
{
    fs_set_error(0);
    struct dirent *entry = rb->readdir(dir);
    if (!entry)
        return *rb->__errno() == 0 ? 0 : -1;

    /* Rockbox's native directory entry holds one complete UTF-8 name. */
    size_t length = rb->strlen(entry->d_name);
    if (length >= CRANK_RB_PATH_MAX) {
        fs_set_error(ENAMETOOLONG);
        return -1;
    }
    rb->memcpy(name, entry->d_name, length + 1);
    info_from_dir(result, rb->dir_get_info(dir, entry));
    return 1;
}

int rb_crank_fs_fstat(int fd, CrankRbFileInfo *result)
{
    long size = rb->filesize(fd);
    if (size < 0)
        return -1;
    *result = (CrankRbFileInfo) { .size = size };
    return 0;
}

int rb_crank_fs_stat(const char *path, CrankRbFileInfo *result)
{
    size_t length = rb->strlen(path);
    char parent[MAX_PATH];
    char name[CRANK_RB_PATH_MAX];
    if (length >= sizeof(parent)) {
        fs_set_error(ENAMETOOLONG);
        return -1;
    }
    if (length == 1) {
        *result = (CrankRbFileInfo) { .directory = 1 };
        return 0;
    }
    const char *basename = rb->strrchr(path, '/');
    if (!basename || !basename[1]) {
        if (rb->dir_exists(path)) {
            *result = (CrankRbFileInfo) { .directory = 1 };
            return 0;
        }
        fs_set_error(ENOENT);
        return -1;
    }
    size_t parent_size = basename == path ? 1 : (size_t) (basename - path);
    rb->memcpy(parent, path, parent_size);
    parent[parent_size] = '\0';
    DIR *dir = rb->opendir(parent);
    if (!dir)
        return -1;
    int status;
    while ((status = rb_crank_fs_readdir(dir, name, result)) > 0) {
        if (!rb->strcasecmp(name, basename + 1)) {
            rb->closedir(dir);
            return 0;
        }
    }
    int error = status == 0 ? ENOENT : *rb->__errno();
    rb->closedir(dir);
    fs_set_error(error);
    return -1;
}

int64_t rb_crank_fs_epoch(void)
{
    struct tm date = *rb->get_time();
    return rb->mktime(&date);
}

uint32_t rb_crank_fs_ticks(void) { return *rb->current_tick; }
unsigned rb_crank_fs_hz(void) { return HZ; }

