#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>

#define MAX_BUF_SIZE 1024

int main(void)
{
	int fd, ret;
	char buf[MAX_BUF_SIZE];
	char *msg = "abcd 1234\n";

	/* write to /dev/kmsg */

	fd = open("/dev/kmsg", O_WRONLY);
	if(fd == -1) {
		printf("kmsgtest: %s (%d)\n", strerror(errno), __LINE__);
		return EXIT_FAILURE;
	}

	if(write(fd, msg, strlen(msg)) == -1) {
		printf("kmsgtest: %s (%d)\n", strerror(errno), __LINE__);
		return EXIT_FAILURE;
	}

	close(fd);

	/* read from /dev/kmsg */

	// fd = open("/dev/kmsg", O_RDONLY);
	fd = open("/dev/kmsg", O_RDONLY | O_NONBLOCK);
	if(fd == -1) {
		printf("kmsgtest: %s (%d)\n", strerror(errno), __LINE__);
		return EXIT_FAILURE;
	}

	for(;;) {
		ret = read(fd, buf, MAX_BUF_SIZE-1); 
		if(ret == -1) {
			printf("kmsgtest: %s (%d)\n", strerror(errno), __LINE__);
			return EXIT_FAILURE;
		}
		if(ret > 0) {
			buf[ret] = '\0';
			printf("%s", buf);
		}
	}

	close(fd);

	return EXIT_SUCCESS;
}


