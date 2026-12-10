#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include "my_ioctl.h"

#define DEV_NAME "/dev/myhcsr04"
#define RBUF_MAX 100

#define CONF_HCSR04 1

pid_t pid;
int main(int argc, char *argv[])
{
	int fd;
	pid_t pid_temp;
	int ret, dist, status;
	static const int scale[] = { 262, 294, 330, 349, 392, 440, 494, 523 };

	fd = open(DEV_NAME, O_RDWR);
	if(fd == -1) {
		printf("apptest: %s (%d)\n", strerror(errno), __LINE__);
		return EXIT_FAILURE;
	}
	printf("apptest: %s opened\n", DEV_NAME);

	if(argc == 3) {
		if(strcmp(argv[1], "D") == 0) {
			int ret;
			int dist;

			printf("apptest: call ioctl() with MY_IOCTL_CMD_GET_DIST\n");
			ret = ioctl(fd, MY_IOCTL_CMD_GET_DIST, &dist);
			printf("apptest: return value is %d\n", ret);
			printf("apptest: distence is %d us (%f cm)\n", dist, dist / 58.0);
		}
	}

	for(;;) {
		ret = ioctl(fd, MY_IOCTL_CMD_GET_DIST, &dist);
		if(ret == -1) {
			printf("apptest: %s (%d)\n", strerror(errno), __LINE__);
			break;
		}

		status = ((dist / 58.0) < 15) ? 1 : 0;
		if(status == 1) {
			pid_temp = fork();
			if(pid_temp == -1) {
				printf("[%d] error: %s (%d)\n", pid, strerror(errno), __LINE__);
				break;
			}
			else if(pid_temp == 0) {

				close(fd);
				return EXIT_SUCCESS;
			}
			else {
				int ww;
				waitpid(pid_temp, &ww, 0);
				printf("apptest: Child process exited successfully\n");
			}
		}

		usleep(100 * 1000);
	}

	close(fd);
	printf("apptest: %s closed\n", DEV_NAME);

	return EXIT_SUCCESS;
}