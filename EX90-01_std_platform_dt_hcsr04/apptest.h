#ifndef APPTEST_H
#define APPTEST_H

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "my_ioctl.h"

#define DEV_NAME "/dev/myhcsr04"
#define RBUF_MAX 100
#define DETECT_DISTANCE_CM 10
#define WRONG_LIMIT 3
#define SYSTEM_DOWN 6
#define LOCKOUT_SECONDS 60
#define CHILD_SUCCESS 10

/* This application currently builds as one source file. */
pid_t pid;
static int fd = -1;
static int lock = 1;
static int observer = 0;
static int detected;
static int wrong_cnt;
static volatile sig_atomic_t stop_requested;

static void sigint_handler(int sig)
{
	stop_requested = 1;
}

struct buzzer_note {
    int freq;
    int duration_ms;
};

enum buzzer_sound {
	BUZZER_ACCESS,
	BUZZER_SUCCESS,
	BUZZER_FAILURE,
	BUZZER_LOCK
};

static const struct buzzer_note access_notes[] = {
	{1175, 180}, {1175, 180}, {1175, 180}, {1175, 180}, {1175, 180}
};
static const struct buzzer_note success_notes[] = {
	{523, 130}, {659, 130}, {784, 130}, {1047, 280}
};
static const struct buzzer_note failure_notes[] = {
	{440, 180}, {330, 180}, {220, 280}
};
static const struct buzzer_note lock_notes[] = {
	{262, 220}, {262, 220}, {196, 380}
};

#endif
