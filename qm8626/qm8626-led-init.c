/* Copyright (c) 2014, The Linux Foundation. All rights reserved.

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

    /* If LP5521 is present at 0x32 qm8626 uses this device for Network selection LED
      If LP5521 is not present we try LP55231 and if that is available we use that
    */
    engineModefd = open("/sys/class/leds/green/device/engine2_mode", O_WRONLY);

    if (engineModefd < 0) {

        printf("Cannot open LP5521 engine_Mode, trying LP55231\n");

        engineModefd = open("/sys/class/leds/lp5523:channel2/device/engine1_mode", O_WRONLY);
        if (engineModefd < 0) {
            printf("Cannot open 55231 engine_Mode\n");
            exit(1);
        }

        write(engineModefd, "load", 5);
        close(engineModefd);

        engineLoadfd = open("/sys/class/leds/lp5523:channel2/device/engine1_load", O_WRONLY);
        if (engineLoadfd < 0) {
            printf("Cannot open 55231 engine_load\n");
            exit(1);
        }

        write(engineLoadfd, "9D0108FF40007E007E00A001", 25);
        close(engineLoadfd);

        engineModefd = open("/sys/class/leds/lp5523:channel2/device/engine1_mode", O_WRONLY);
        if (engineModefd < 0) {
            printf("Cannot open 55231 engine_Mode\n");
            exit(1);
        }

        write(engineModefd, "run", 4);
        close(engineModefd);

    }
    else {
        write(engineModefd, "load", 5);
        close(engineModefd);

        engineLoadfd = open("/sys/class/leds/green/device/engine2_load", O_WRONLY);
        if (engineLoadfd < 0) {
            printf("Cannot open 5521 engine_load\n");
            exit(1);
        }

        write(engineLoadfd, "067D067D40007F00", 17);
        close(engineLoadfd);

        engineModefd = open("/sys/class/leds/green/device/engine2_mode", O_WRONLY);
        if (engineModefd < 0) {
            printf("Cannot open 5521 engine_Mode\n");
            exit(1);
        }

        write(engineModefd, "run", 4);
        close(engineModefd);

    }

    return(0);

}