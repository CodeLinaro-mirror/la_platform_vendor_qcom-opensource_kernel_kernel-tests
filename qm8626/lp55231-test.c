/* Copyright (c) 2014-2015, The Linux Foundation. All rights reserved.

 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <inttypes.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <getopt.h>
#include <sys/ioctl.h>
#include <unistd.h>


int main(int argc, char **argv)
{
    int engineModefd, engineLoadfd;

    engineModefd = open("/sys/class/leds/lp5523:channel2/device/engine1_mode", O_WRONLY);
    if (engineModefd < 0) {
        printf("Cannot open engine_Mode\n");
        exit(1);
    }

    write(engineModefd, "load", 5);
    close(engineModefd);

    engineLoadfd = open("/sys/class/leds/lp5523:channel2/device/engine1_load", O_WRONLY);
    if (engineLoadfd < 0) {
        printf("Cannot open engine_load\n");
        exit(1);
    }

    write(engineLoadfd, "9C099C8E40FF7E0040007E009D80A2820000000100020040000400080010", 61);
    close(engineLoadfd);

    engineModefd = open("/sys/class/leds/lp5523:channel2/device/engine1_mode", O_WRONLY);
    if (engineModefd < 0) {
        printf("Cannot open engine_Mode\n");
        exit(1);
    }

    write(engineModefd, "run", 4);
    close(engineModefd);

    return(0);

}
