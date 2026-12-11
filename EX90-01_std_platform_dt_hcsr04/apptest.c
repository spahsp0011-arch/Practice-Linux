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
#define PASS_KEY 1234


pid_t pid;

int main(int argc, char *argv[])
{
	int fd, rlen, len, lock;
	char rbuf[RBUF_MAX];
	pid_t pid_temp;
	int ret, dist, status, observer, wrong_cnt, warning;
	static const int scale[] = { 262, 294, 330, 349, 392, 440, 494, 523 };

	fd = open(DEV_NAME, O_RDWR);
	if(fd == -1) {
		printf("%s (%d)\n", strerror(errno));	
		return EXIT_FAILURE;
	}
	
	ret = ioctl(fd, MY_IOCTL_CMD_LED_ON_R);
	if(fd == -1) {
		printf("%s (%d)\n", strerror(errno));
		return EXIT_FAILURE;
	}

	
	if(argc == 3) {
		if(strcmp(argv[1], "O") == 0 && lock == 1){
			if(strcmp(argv[2], "ON") == 0) observer = 1;
			else if(strcmp(argv[2], "OFF") == 0) observer = 0;
		}
	}
	

	for(;;) {

		int key_2sec_flag;

		if(status != 1 && observer == 1){
			ret = ioctl(fd, MY_IOCTL_CMD_GET_DIST, &dist);
			if(ret == -1) {
				printf("apptest: %s (%d)\n", strerror(errno), __LINE__);
				break;
			}
			status = ((dist / 58.0) < 15) ? 1 : 0;
		}

		if(status == 1) {
			ret = ioctl(fd, MY_IOCTL_CMD_TWO, &key_2sec_flag);
			//buzzer 접근감지음 

			if(key_2sec_flag){
				key_2sec_flag = 0;

				pid_temp = fork();
				if(pid_temp == -1) {
					printf("[%d] error: %s (%d)\n", pid, strerror(errno), __LINE__);
					break;
				}
				else if(pid_temp == 0){
					if(argc == 3) {
						if(strcmp(argv[1], "P") == 0 && warning != 1) {
							int ret;
			
							if(strcmp(argv[2], PASS_KEY) == 0 ){
								//buzzer 성공음
								wrong_cnt = 0;
								ret = ioctl(fd, MY_IOCTL_CMD_LED_ON_G);
								if(fd == -1) {
									printf("%s (%d)\n", strerror(errno));
									return EXIT_FAILURE;
								}
								ret = ioctl(fd, MY_IOCTL_CMD_LED_OFF_R);
								if(fd == -1) {
									printf("%s (%d)\n", strerror(errno));
									return EXIT_FAILURE;
								}
								lock = 0;
							}
							else{
								printf("Enter Wrong key!!(Wrong Count : %d)\n", ++wrong_cnt);
								//buzzer 실패음
								if(wrong_cnt == 3){ 
									warning = 1;
									ret = ioctl(fd, MY_IOCTL_LOCK_ENTER_PASSWORD, &warning);
									if(fd == -1) {
										printf("%s (%d)\n", strerror(errno));
										return EXIT_FAILURE;
									}
								}
							}
						}
	
					}
				}
			}
			int entering;
			wait(&entering);
			observer = 0;

			if(key_2sec_flag){
				//buzzer
				lock = 1;
			}
		}
		
	
		
	}

	close(fd);
	printf("apptest: %s closed\n", DEV_NAME);

	return EXIT_SUCCESS;
}