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
#include <cutils/properties.h>


static unsigned int
is_qm8626(void)
{
    int fd;
    char buffer[10];
    ssize_t n;
    unsigned int ret = 0;

    fd = open("/sys/devices/soc0/hw_platform",O_RDONLY);

    if (fd >= 0) {
        n = read(fd, buffer, (sizeof("QM8626")-1));

        if(n >= 0) {
            if(strncmp(buffer, "QM8626", (sizeof("QM8626")-1)) == 0)
                ret = 1;
        } else {
            printf("Cant read /sys/devices/soc0/hw_platform\n");
        }
        close(fd);
    } else {
        printf("Cant open /sys/devices/soc0/hw_platform\n");
    }
    return(ret);
}

static unsigned int
is_qm8626_subtype_1(void)
{
    int fd;
    char buffer[2];
    ssize_t n;
    unsigned int ret = 0;

    fd = open("/sys/devices/soc0/platform_subtype_id",O_RDONLY);

    if (fd >= 0) {
        n = read(fd, buffer, (sizeof("1")-1));
        if(n >= 0) {
            if(strncmp(buffer, "1", (sizeof("1")-1)) == 0)
                ret = 1;
        } else {
            printf("Cant read /sys/devices/soc0/platform_subtype_id\n");
        }
        close(fd);
    } else {
        printf("Cant open /sys/devices/soc0/platform_subtype_id\n");
    }

    return(ret);
}

int main(int argc, char **argv)
{
    int engineModefd, engineLoadfd, qm8626Greenfd, qm8626Redfd,tempfd;
    int getPropResult;
    char value[PROPERTY_VALUE_MAX];
    unsigned int extled_1 = 0;      /* LP5521 Enable */
    unsigned int extled_2 = 0;      /* LP55231 Enable */
    unsigned int intled_1 = 0;      /* Qm8626 internal LEDS Enable */
    unsigned int lp5521_found = 0;
    unsigned int subtype_1 = 0;

    if ( is_qm8626() == 0 )
        return(0);

    tempfd = open("/dev/kmsg", O_WRONLY);
    write(tempfd, "QM8626 Initialise leds...\n",27);
    close(tempfd);

    if (property_get("persist.qm8626.extleds_1.enable", value, NULL))
        if (strcmp(value, "0") == 0)
            extled_1 = 0;
        else
            extled_1 = 1;
    else
        printf("Cant get property extleds_1\n");

    if (property_get("persist.qm8626.extleds_2.enable", value, NULL))
        if (strcmp(value, "0") == 0)
            extled_2 = 0;
        else
            extled_2 = 1;
    else
        printf("Cant get property extleds_2\n");

    if (property_get("persist.qm8626.intleds_1.enable", value, NULL))
        if (strcmp(value, "0") == 0)
            intled_1 = 0;
        else
            intled_1 = 1;
    else
        printf("Cant get property intleds_1\n");


    /* Turn off Red LED on MPP6 */
    qm8626Redfd = open("/sys/class/leds/qm8626_red/brightness", O_WRONLY);
    if (qm8626Redfd >= 0) {
        write(qm8626Redfd, "0", 1);
        close(qm8626Redfd);
    }
    else
        printf("Cannot open qm8626_red brightness\n");

    if (intled_1) {
        /* Turn on Green LED on MPP4 */
        qm8626Greenfd = open("/sys/class/leds/qm8626_green/brightness", O_WRONLY);
        if (qm8626Greenfd < 0) {
            printf("Cannot open qm8626_green brightness\n");
            exit(1);
        }
        write(qm8626Greenfd, "4", 1);
        close(qm8626Greenfd);
    }

    /* Subtype 1 uses LP5521 and has specific requirement */
    if(is_qm8626_subtype_1()) {
       engineModefd = open("/sys/class/leds/green/device/engine2_mode", O_WRONLY);

        if (engineModefd >= 0) {
            write(engineModefd, "load", 5);
            close(engineModefd);

            engineLoadfd = open("/sys/class/leds/green/device/engine2_load", O_WRONLY);
            if (engineLoadfd >= 0) {
                write(engineLoadfd, "4080600040006000A010", 21);
                close(engineLoadfd);

                engineModefd = open("/sys/class/leds/green/device/engine2_mode", O_WRONLY);
                if (engineModefd >= 0) {
                    write(engineModefd, "run", 4);
                    close(engineModefd);
                }
                else
                    printf("Cannot open LP5521 engine_Mode - HWID:1, for run\n");
            }
            else
                printf("Cannot open LP5521 engine_load - HWID:1\n");
        }
        else
            printf("Cannot open LP5521 engine_Mode, for load - HWID:1\n");

        return(0);
    }

    /* If LP5521 is present and extled_1 is enabled we use this device to indicate
       that Qm8626 has initialised.If LP5521 is not present we try LP55231 if
       extled_2 is enabled.
    */

    if(extled_1) {
        engineModefd = open("/sys/class/leds/green/brightness", O_WRONLY);

        if (engineModefd >= 0) {
            lp5521_found = 1;
            write(engineModefd, "4", 1);
            close(engineModefd);
            engineModefd = open("/sys/class/leds/blue/brightness", O_WRONLY);
            if (engineModefd >= 0) {
                write(engineModefd, "2", 1);
                close(engineModefd);
            }
            else
                printf("Cannot open LP5521 blue/brightness\n");
        }
        else
            printf("Cannot open LP5521 green/brightness\n");
    }

    if(extled_2 && !(lp5521_found)) {
        engineModefd = open("/sys/class/leds/lp5523:channel2/device/engine1_mode", O_WRONLY);

        if (engineModefd >= 0) {
            write(engineModefd, "load", 5);
            close(engineModefd);

            engineLoadfd = open("/sys/class/leds/lp5523:channel2/device/engine1_load", O_WRONLY);
            if (engineLoadfd >= 0) {
                write(engineLoadfd, "9D0108FF40007E007E00A001", 25);
                close(engineLoadfd);

                engineModefd = open("/sys/class/leds/lp5523:channel2/device/engine1_mode", O_WRONLY);
                if (engineModefd >= 0) {
                    write(engineModefd, "run", 4);
                    close(engineModefd);
                }
                else
                    printf("Cannot open LP55231 engine_Mode, for run\n");
            }
            else
                printf("Cannot open LP55231 engine_load\n");
        }
        else
            printf("Cannot open LP55231 engine_Mode, for load\n");
    }

    return(0);

}
