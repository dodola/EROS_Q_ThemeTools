#ifndef CRANK_RB_DIRENT_H
#define CRANK_RB_DIRENT_H
#include "../crank_rb_libc.h"
#include <sys/types.h>
#ifdef __cplusplus
extern "C" {
#endif

#define DT_UNKNOWN 0
#define DT_DIR 4
#define DT_REG 8

typedef struct CrankRbDir DIR;

struct dirent {
    ino_t d_ino;
    unsigned char d_type;
    char d_name[CRANK_RB_PATH_MAX];
};

DIR *opendir(const char *path);
struct dirent *readdir(DIR *dir);
int closedir(DIR *dir);

#ifdef __cplusplus
}
#endif
#endif
