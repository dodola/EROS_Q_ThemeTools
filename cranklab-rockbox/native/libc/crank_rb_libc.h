#ifndef CRANK_RB_LIBC_H
#define CRANK_RB_LIBC_H
#include <stddef.h>
#include <stdint.h>

#define CRANK_RB_PATH_MAX 260

enum {
    CRANK_RB_OPEN_READ = 0,
    CRANK_RB_OPEN_WRITE = 1,
    CRANK_RB_OPEN_BOTH = 2,
    CRANK_RB_OPEN_APPEND = 4,
    CRANK_RB_OPEN_CREATE = 8,
    CRANK_RB_OPEN_TRUNCATE = 16,
    CRANK_RB_OPEN_EXCLUSIVE = 32
};

typedef struct {
    int directory;
    int read_only;
    long size;
    int64_t mtime;
} CrankRbFileInfo;

int rb_crank_libc_init(void);
void rb_crank_libc_close(void);
int rb_crank_libc_run(int (*entry)(void *), void *context);

int crank_newlib_set_heap(void *buffer, size_t size);
int rb_crank_fs_errno(void);
int rb_crank_fs_open(const char *path, unsigned flags);
int rb_crank_fs_close(int fd);
long rb_crank_fs_read(int fd, void *buffer, size_t bytes);
long rb_crank_fs_write(int fd, const void *buffer, size_t bytes);
long rb_crank_fs_seek(int fd, long offset, int origin);
int rb_crank_fs_stat(const char *path, CrankRbFileInfo *result);
int rb_crank_fs_fstat(int fd, CrankRbFileInfo *result);
int rb_crank_fs_mkdir(const char *path);
int rb_crank_fs_rmdir(const char *path);
int rb_crank_fs_unlink(const char *path);
int rb_crank_fs_rename(const char *from, const char *to);
void *rb_crank_fs_opendir(const char *path);
int rb_crank_fs_readdir(void *dir, char *name, CrankRbFileInfo *result);
int rb_crank_fs_closedir(void *dir);
int64_t rb_crank_fs_epoch(void);
uint32_t rb_crank_fs_ticks(void);
unsigned rb_crank_fs_hz(void);

#endif
