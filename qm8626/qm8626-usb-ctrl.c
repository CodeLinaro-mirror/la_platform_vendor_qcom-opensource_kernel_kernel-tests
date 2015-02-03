/* Copyright (c) 2015, The Linux Foundation. All rights reserved.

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
#include <cutils/properties.h>


int main(int argc, char **argv)
{
    int tempfd;
    char value[PROPERTY_VALUE_MAX];
    unsigned int usbClientOnly = 0; /* USB Client Mode Only Supported */

    tempfd = open("/dev/kmsg", O_WRONLY);
    write(tempfd, "QM8626 Initialise.usb ctrl..\n",30);
    close(tempfd);

    if (property_get("persist.qm8626.usbclonly.enable", value, NULL)) {
        if (strcmp(value, "0") == 0)
            usbClientOnly = 0;
        else
            usbClientOnly = 1;
    }
    else {
        printf("Cant get property usbclonly,forcing client only\n");
        usbClientOnly =1;
    }


    tempfd = open("/sys/class/gpio/gpio33/value", O_WRONLY);

    if (tempfd < 0) {
        tempfd = open("/sys/class/gpio/export", O_WRONLY);
        if (tempfd < 0) {
            printf("Cannot open /sys/class/gpio/export\n");
            exit(1);
        }
        write(tempfd, "33", 2);
        close(tempfd);

        tempfd = open("/sys/class/gpio/gpio33/direction", O_WRONLY);
        if (tempfd < 0) {
            printf("Cannot open /sys/class/gpio/gpio33/direction\n");
            exit(1);
        }
        write(tempfd, "out", 3);
        close(tempfd);

        tempfd = open("/sys/class/gpio/gpio33/value", O_WRONLY);
    }

    if (tempfd < 0) {
        printf("Cannot open /sys/class/gpio/gpio33/value\n");
        exit(1);
    }

    if (usbClientOnly == 0)
        write(tempfd, "0", 1);
    else
        write(tempfd, "1", 1);

    close(tempfd);

    return(0);
}
