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
#include <stdlib.h>
#include <pthread.h>

static pthread_t g_radio_log_thread;
static pthread_t g_event_log_thread;

void *exec_radio_logcat_thread(void *data)
{
    int rc = 0;

    (void)data;

    rc = system("/system/bin/logcat -b radio -r 1024 -n 9 -v threadtime -f /data/logs/log-radio");

    if(rc != 0)
    {
        printf("qm8626-log :logcat radio failed : %d\n", rc);
    }

    return NULL;
}


void *exec_event_logcat_thread(void *data)
{
    int rc = 0;

    (void)data;

    rc = system("/system/bin/logcat -b event -r 1024 -n 1 -v threadtime -f /data/logs/log-event");

    if(rc != 0)
    {
        printf("qm8626-log :logcat event failed : %d\n", rc);
    }

    return NULL;
}

int main(int argc, char **argv)
{
    int ret = 0;

    printf("qm8626-log : native app starts : %d\n", ret);

    ret = pthread_create(&g_radio_log_thread, NULL, exec_radio_logcat_thread, NULL);

    if(ret != 0)
    {
        printf("qm8626-log :logcat radio thread failed : %d\n", ret);
    }

    ret = pthread_create(&g_event_log_thread, NULL, exec_event_logcat_thread, NULL);

    if(ret != 0)
    {
        printf("qm8626-log :logcat event thread failed : %d\n", ret);
    }

    ret = system("/system/bin/logcat -r 1024 -n 9 -v threadtime -f /data/logs/log-main");

    if(ret != 0)
    {
        printf("qm8626-log :logcat main failed : %d\n", ret);
    }

    return ret;
}


