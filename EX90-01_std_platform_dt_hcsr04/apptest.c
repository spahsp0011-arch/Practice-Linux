#include "apptest.h"

static void sigint_handler(int sig)
{
	stop_requested = 1;
}

static int auth_process(void)
{
	char password[RBUF_MAX];

	wrong_cnt = 0;
	for(;;) {
		printf("Password: ");
		fflush(stdout);
		if(fgets(password, sizeof(password), stdin) == NULL)
			return EXIT_FAILURE;

		password[strcspn(password, "\r\n")] = '\0';
		if(strcmp(password, PASS_KEY) == 0) {
			printf("Password accepted.\n");
			return CHILD_SUCCESS;
		}

		wrong_cnt++;
		printf("Wrong password (%d/%d).\n", wrong_cnt, WRONG_LIMIT);
		if(wrong_cnt >= WRONG_LIMIT) {
			printf("Password entry is blocked for %d seconds.\n", LOCKOUT_SECONDS);
			if(ioctl(fd, MY_IOCTL_LOCK_ENTER_PASSWORD) == -1) {
				perror("apptest: password lockout ioctl");
				return EXIT_FAILURE;
			}
			wrong_cnt = 0;
			printf("Password entry is available again.\n");
		}
	}
}

static void *input_thread(void *arg)
{
	char command[RBUF_MAX];

	printf("Monitoring is OFF. Type ON to enable: ");
	fflush(stdout);
	if(fgets(command, sizeof(command), stdin) == NULL) {
		stop_requested = 1;
		pthread_exit(NULL);
	}

	command[strcspn(command, "\r\n")] = '\0';
	if(strcmp(command, "ON") == 0) {
		observer = 1;
		detected = 0;
		printf("Monitoring enabled.\n");
	}
	else if(strcmp(command, "OFF") == 0) {
		observer = 0;
		printf("Monitoring disabled.\n");
	}
	else {
		printf("Unknown command. Use ON or OFF.\n");
	}

	pthread_exit(NULL);
}

int main(void)
{
	pthread_t input_tid;
	int ret;
	pid = getpid();
	if(signal(SIGINT, sigint_handler) == SIG_ERR) {
		perror("apptest: signal SIGINT");
		return EXIT_FAILURE;
	}
	fd = open(DEV_NAME, O_RDWR);
	if(fd == -1) {
		perror("apptest: open");
		return EXIT_FAILURE;
	}

	ret = ioctl(fd, MY_IOCTL_CMD_LED_ON_R);
	if(ret == 0)
		ret = ioctl(fd, MY_IOCTL_CMD_LED_OFF_G);
	if(ret == -1) {
		perror("apptest: initial locked LED ioctl");
		close(fd);
		return EXIT_FAILURE;
	}

	while(!stop_requested) {
		if(lock == 1 && observer == 0) {
			ret = pthread_create(&input_tid, NULL, input_thread, NULL);
			if(ret != 0) {
				fprintf(stderr, "apptest: pthread_create(input): %s\n", strerror(ret));
				break;
			}
			ret = pthread_join(input_tid, NULL);
			if(ret != 0) {
				fprintf(stderr, "apptest: pthread_join(input): %s\n", strerror(ret));
				break;
			}
			if(stop_requested)
				break;
			if(observer == 0)
				continue;
		}

		if(lock == 1 && observer == 1) {
			if(!detected) {
				int dist;
				ret = ioctl(fd, MY_IOCTL_CMD_GET_DIST, &dist);
				if(ret == -1) {
					perror("apptest: distance ioctl");
					break;
				}
				if((dist / 58.0) < DETECT_DISTANCE_CM) {
					detected = 1;
					printf("Access detected. Hold the key for 2 seconds to enter a password.\n");
				}
			}

			if(detected) {
				int key_2sec_flag = 0;
				ret = ioctl(fd, MY_IOCTL_CMD_TWO, &key_2sec_flag);
				if(ret == -1) {
					perror("apptest: switch ioctl");
					break;
				}

				if(key_2sec_flag) {
					observer = 0;
					printf("Monitoring disabled. Password input started.\n");
					fflush(stdout);

					pid_t pid_temp = fork();
					if(pid_temp == -1) {
						perror("apptest: fork");
						stop_requested = 1;
						break;
					}
					else if(pid_temp == 0) {
						int result = auth_process();
						close(fd);
						exit(result);
					}
					else {
						int child_status = 0;
						pid_t pid_wait = waitpid(pid_temp, &child_status, 0);
						if(pid_wait == -1) {
							perror("apptest: waitpid");
							stop_requested = 1;
							break;
						}

						printf("child_status raw = %d\n", child_status);
						if(child_status == (CHILD_SUCCESS << 8)) {
							ret = ioctl(fd, MY_IOCTL_CMD_LED_OFF_R);
							if(ret == 0)
								ret = ioctl(fd, MY_IOCTL_CMD_LED_ON_G);
							if(ret == -1) {
								perror("apptest: unlock LED ioctl");
								stop_requested = 1;
								break;
							}
							lock = 0;
							detected = 0;
							printf("Vault unlocked. Monitoring disabled.\n");
						}
						else {
							detected = 0;
							printf("Authentication ended without unlocking.\n");
						}
					}
				}
			}
		}
		else if(lock == 0) {
			int key_2sec_flag = 0;
			ret = ioctl(fd, MY_IOCTL_CMD_TWO, &key_2sec_flag);
			if(ret == -1) {
				perror("apptest: switch ioctl");
				break;
			}

			if(key_2sec_flag) {
				ret = ioctl(fd, MY_IOCTL_CMD_LED_OFF_G);
				if(ret == 0)
					ret = ioctl(fd, MY_IOCTL_CMD_LED_ON_R);
				if(ret == -1) {
					perror("apptest: relock LED ioctl");
					break;
				}
				lock = 1;
				observer = 0;
				detected = 0;
				printf("Vault locked. Monitoring remains OFF.\n");
			}
		}

		usleep(100 * 1000);
	}

	close(fd);
	printf("apptest: %s closed\n", DEV_NAME);
	return EXIT_SUCCESS;
}
