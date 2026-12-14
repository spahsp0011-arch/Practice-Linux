#include "apptest.h"
#include <sys/stat.h>

static char pass_key[RBUF_MAX];

static int load_password(void)
{
	int ret, pfd;
	char extra;
	int has_newline;

	/* open password file */
	pfd = open("password.txt", O_RDONLY);
	if(pfd == -1) {
		perror("apptest: open password.txt");
		return -1;
	}

	ret = read(pfd, pass_key, sizeof(pass_key) - 1);
	if(ret == -1) {
		perror("apptest: read password.txt");
		close(pfd);
		return -1;
	}
	else if(ret == 0) {
		fprintf(stderr, "apptest: password.txt is empty\n");
		close(pfd);
		return -1;
	}
	pass_key[ret] = '\0';
	has_newline = strchr(pass_key, '\n') != NULL;
	pass_key[strcspn(pass_key, "\r\n")] = '\0';
	if(ret == sizeof(pass_key) - 1 && !has_newline) {
		ret = read(pfd, &extra, 1);
		if(ret == -1) {
			perror("apptest: read password.txt");
			close(pfd);
			return -1;
		}
		if(ret > 0 && extra != '\n') {
			fprintf(stderr, "apptest: password in password.txt is too long\n");
			close(pfd);
			return -1;
		}
	}
	pass_key[strcspn(pass_key, "\r\n")] = '\0';
	if(pass_key[0] == '\0') {
		fprintf(stderr, "apptest: password.txt contains an empty password\n");
		close(pfd);
		return -1;
	}

	if(close(pfd) == -1) {
		perror("apptest: close password.txt");
		return -1;
	}
	return 0;
}

static int save_password(const char *new_password)
{
	int ret, pfd;
	size_t length = strlen(new_password);

	pfd = open("password.txt", O_WRONLY | O_CREAT | O_TRUNC, S_IWUSR);
	if(pfd == -1) {
		perror("apptest: open password.txt");
		return -1;
	}

	ret = write(pfd, new_password, length);
	if(ret != length) {
		perror("apptest: write password.txt");
		close(pfd);
		return -1;
	}
	ret = write(pfd, "\n", 1);
	if(ret != 1) {
		perror("apptest: write password.txt");
		close(pfd);
		return -1;
	}

	/* close password file */
	if(close(pfd) == -1) {
		perror("apptest: close password.txt");
		return -1;
	}
	return 0;
}


static int buzzer_op(enum buzzer_sound sound)
{
	const struct buzzer_note *notes;
	size_t count, i;
	int ret = 0;

	switch(sound) {
	case BUZZER_ACCESS:
		notes = access_notes;
		count = sizeof(access_notes) / sizeof(access_notes[0]);
		break;
	case BUZZER_SUCCESS:
		notes = success_notes;
		count = sizeof(success_notes) / sizeof(success_notes[0]);
		break;
	case BUZZER_FAILURE:
		notes = failure_notes;
		count = sizeof(failure_notes) / sizeof(failure_notes[0]);
		break;
	case BUZZER_LOCK:
		notes = lock_notes;
		count = sizeof(lock_notes) / sizeof(lock_notes[0]);
		break;
	default:
		return -1;
	}

	for(i = 0; i < count; i++) {
		ret = ioctl(fd, MY_IOCTL_CMD_BUZZER_ON, &notes[i].freq);
		if(ret == -1) {
			perror("apptest: buzzer on");
			break;
		}
		usleep(notes[i].duration_ms * 1000);
		if(ioctl(fd, MY_IOCTL_CMD_BUZZER_OFF) == -1) {
			perror("apptest: buzzer off");
			ret = -1;
			break;
		}
		usleep(60 * 1000);
	}

	if(ioctl(fd, MY_IOCTL_CMD_BUZZER_OFF) == -1) {
		perror("apptest: buzzer off");
		ret = -1;
	}
	return ret;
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
		if(strcmp(password, pass_key) == 0) {
			printf("Password accepted.\n");
			wrong_cnt = 0;
			buzzer_op(BUZZER_SUCCESS);
			return CHILD_SUCCESS;
		}

		wrong_cnt++;
		printf("Wrong password (%d/%d).\n", wrong_cnt, SYSTEM_DOWN);
		buzzer_op(BUZZER_FAILURE);
		if(wrong_cnt == WRONG_LIMIT) {
			printf("Password entry is blocked for %d seconds.\n", LOCKOUT_SECONDS);
			buzzer_op(BUZZER_LOCK);
			if(ioctl(fd, MY_IOCTL_LOCK_ENTER_PASSWORD) == -1) {
				perror("apptest: password lockout ioctl");
				return EXIT_FAILURE;
			}
			printf("Password entry is available again.\n");
		}
		else if(wrong_cnt >= SYSTEM_DOWN) {
			printf("SYSTEM DOWN !!\n");
			if(kill(pid, SIGINT) == -1)
				perror("apptest: signal parent to stop");
			return EXIT_FAILURE;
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
	else {
		printf("Unknown command. Use ON or OFF.\n");
	}

	pthread_exit(NULL);
}

int main(int argc, char *argv[])
{
	pthread_t input_tid;
	int ret;

	if(argc == 3 && strcmp(argv[1], "P") == 0) {
		if(save_password(argv[2]) == -1)
			return EXIT_FAILURE;
		printf("Password updated in password.txt.\n");
		return EXIT_SUCCESS;
	}
	if(argc != 1) {
		fprintf(stderr, "Usage: %s [P new_password]\n", argv[0]);
		return EXIT_FAILURE;
	}

	pid = getpid();
	if(signal(SIGINT, sigint_handler) == SIG_ERR) {
		perror("apptest: signal SIGINT");
		return EXIT_FAILURE;
	}
	if(load_password() == -1)
		return EXIT_FAILURE;

	fd = open(DEV_NAME, O_RDWR);
	if(fd == -1) {
		perror("apptest: open");
		return EXIT_FAILURE;
	}

	ret = ioctl(fd, MY_IOCTL_CMD_LOCK);
	if(ret == -1) {
		perror("apptest: initial lock ioctl");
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
					buzzer_op(BUZZER_ACCESS);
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
						pid_t pid_wait;
						do {
							pid_wait = waitpid(pid_temp, &child_status, 0);
						} while(pid_wait == -1 && errno == EINTR);
						if(pid_wait == -1) {
							perror("apptest: waitpid");
							stop_requested = 1;
							break;
						}
						if(stop_requested)
							break;

						if(child_status == (CHILD_SUCCESS << 8)) {
							ret = ioctl(fd, MY_IOCTL_CMD_UNLOCK);
							if(ret == -1) {
								perror("apptest: unlock ioctl");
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
				ret = ioctl(fd, MY_IOCTL_CMD_LOCK);
				if(ret == -1) {
					perror("apptest: relock ioctl");
					break;
				}
				lock = 1;
				observer = 0;
				detected = 0;
				buzzer_op(BUZZER_LOCK);
				printf("Vault locked. Monitoring remains OFF.\n");
			}
		}

		usleep(100 * 1000);
	}

	close(fd);
	printf("apptest: %s closed\n", DEV_NAME);
	return EXIT_SUCCESS;
}
