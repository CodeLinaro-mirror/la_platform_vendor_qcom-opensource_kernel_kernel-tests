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
#include <poll.h>


#include <unistd.h>

/* #define DEBUG */
#define COMMAND_MAX_LEN 3
#define COMMAND_OFF_STR "0"
#define APP_NAME "piezo-test-gpmn"

#define FREQUENCY_FILE_PATH "/sys/kernel/piezo/frequency"
#define DURATION_FILE_PATH "/sys/kernel/piezo/duration"
#define DUTY_CYCLE_FILE_PATH "/sys/kernel/piezo/duty_cycle"
#define COMMAND_FILE_PATH "/sys/kernel/piezo/command"

#define MAX_STR_LEN 10
#define NUM_COMMAND 18

static int fdFreq, fdDuration, fdDutyCycle, fdCommand;
static uint numCommand = NUM_COMMAND;

struct piezoTestSet
{
   char strFrequency[MAX_STR_LEN];
   char strDuration[MAX_STR_LEN];
   char strDutyCycle[MAX_STR_LEN];
};


static struct piezoTestSet arrPiezoTestSet[NUM_COMMAND] =
{
    {"1000", "5000", "25"},
    {"2000", "5000", "25"},
    {"3000", "5000", "25"},
    {"4000", "5000", "25"},
    {"5000", "5000", "25"},
    {"6000", "5000", "25"},
    {"1000", "6000", "50"},
    {"2000", "6000", "50"},
    {"3000", "6000", "50"},
    {"4000", "6000", "50"},
    {"5000", "6000", "50"},
    {"6000", "6000", "50"},
    {"1000", "4000", "75"},
    {"2000", "4000", "75"},
    {"3000", "4000", "75"},
    {"4000", "4000", "75"},
    {"5000", "4000", "75"},
    {"6000", "4000", "75"},
};

#ifdef DEBUG
#define DEBUG_PIEZO_TEST(...) printf(__VA_ARGS__);
#else
#define DEBUG_PIEZO_TEST(...)
#endif

int init_fds(void)
{
    int result = -1;

    fdFreq = open(FREQUENCY_FILE_PATH, O_RDWR);
    if (fdFreq < 0)
    {
        printf("Cannot open frequnency fd \n");
        exit(1);
    }

    fdDuration = open(DURATION_FILE_PATH, O_RDWR);
    if (fdDuration < 0)
    {
        printf("Cannot open duration fd \n");
        exit(1);
    }

    fdDutyCycle = open(DUTY_CYCLE_FILE_PATH, O_RDWR);
    if (fdDutyCycle < 0)
    {
        printf("Cannot open fdDutyCycle \n");
        exit(1);
    }

    fdCommand = open(COMMAND_FILE_PATH, O_RDWR);
    if (fdCommand < 0)
    {
        printf("Cannot open fdCommand \n");
        exit(1);
    }

    result = 0;

    return result;
}

int write_to_setting(
    const char *strFreq, const char *strDuration, const char *strDutyCycle)
{
   int result;

   result = write(fdFreq, strFreq, strlen(strFreq));
   DEBUG_PIEZO_TEST("write result: %d \n", result);
   result = write(fdDuration, strDuration, strlen(strDuration));
   DEBUG_PIEZO_TEST("write result: %d \n", result);
   result = write(fdDutyCycle, strDutyCycle, strlen(strDutyCycle));
   DEBUG_PIEZO_TEST("write result: %d \n", result);

   return result;
}


int write_to_command(const char *strCommand)
{
   int result;

   result = write(fdCommand, strCommand, strlen(strCommand));
   DEBUG_PIEZO_TEST("write result: %d \n", result);

   return result;
}


int main(int argc, char **argv)
{
    int result, err, rv;
    int i=0;
    struct pollfd fds;
    char buf[100] = {0};

    result = init_fds();

    result = write_to_setting(arrPiezoTestSet[i].strFrequency,
                              arrPiezoTestSet[i].strDuration,
                              arrPiezoTestSet[i].strDutyCycle);
    result = write_to_command("1");

      do {
        fds.fd = fdCommand;
        fds.events = POLLERR|POLLPRI;

         /* Dummy read for poll */
        result = read( fdCommand, buf, 100 );

        fds.revents = 0;

        /* Start polling to send another request */
        err = poll(&fds, 1, -1);
        if (err == -1) {
            printf(APP_NAME" Error waiting for command off \n");
            break;
        }

       if(fds.revents & (POLLERR|POLLPRI) )
       {
            DEBUG_PIEZO_TEST("triggered\n");
            result = read(fdCommand, buf, 2);
            DEBUG_PIEZO_TEST( "Attribute file value: %02X (%c) [%d]\n", buf[0], buf[0], result );
            DEBUG_PIEZO_TEST( "Attribute file value: %02X (%s) [%d]\n", buf[0], buf, result );

            /* Next command set */
            i++;
            result = write_to_setting(arrPiezoTestSet[i].strFrequency,
                              arrPiezoTestSet[i].strDuration,
                              arrPiezoTestSet[i].strDutyCycle);
            result = write_to_command("1");
            fds.revents = 0;
            numCommand--;

        }

    } while (numCommand > 0);

    DEBUG_PIEZO_TEST(APP_NAME" exiting numCommand value: %d \n", numCommand);

    close(fdFreq);
    close(fdDuration);
    close(fdDutyCycle);
    close(fdCommand);

    return(0);
}

