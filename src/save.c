#include <stdint.h>
#include <string.h>
#include <lv2/sysfs.h>
#include "save.h"

#define SAVE_PATH "/dev_hdd0/tmp/thelogicgame.sav"

int save_exists(void)
{
    int fd;
    if (sysFsOpen(SAVE_PATH, SYS_O_RDONLY, &fd, NULL, 0) < 0)
        return 0;
    sysFsClose(fd);
    return 1;
}

int save_load(void)
{
    int fd;
    if (sysFsOpen(SAVE_PATH, SYS_O_RDONLY, &fd, NULL, 0) < 0)
        return 0;

    uint8_t data[4] = {0,0,0,0};
    uint64_t nread = 0;
    sysFsRead(fd, data, 4, &nread);
    sysFsClose(fd);

    if (nread < 4) return 0;

    int level = data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);
    if (level < 0 || level > 100) return 0;
    return level;
}

void save_save(int level)
{
    int fd;
    if (sysFsOpen(SAVE_PATH, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC, &fd, NULL, 0) < 0)
        return;

    uint8_t data[4];
    data[0] =  level        & 0xFF;
    data[1] = (level >>  8) & 0xFF;
    data[2] = (level >> 16) & 0xFF;
    data[3] = (level >> 24) & 0xFF;

    uint64_t nwritten = 0;
    sysFsWrite(fd, data, 4, &nwritten);
    sysFsClose(fd);
}