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
#define PASS_KEY "1234"
#define DETECT_DISTANCE_CM 40
#define WRONG_LIMIT 3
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

#endif
