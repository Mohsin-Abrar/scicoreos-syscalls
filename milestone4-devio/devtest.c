#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define DEV_PATH "/dev/group10"
#define GROUP_IOC_MAGIC  'G'
#define GROUP_IOC_CLEAR  _IO(GROUP_IOC_MAGIC, 1)
#define GROUP_IOC_COUNT  _IOR(GROUP_IOC_MAGIC, 2, int)

int main(void) {
	int fd = open(DEV_PATH, O_RDWR);
	if (fd < 0) {
		perror("open");
		return 1;
	}

	/* Clear any leftover bytes before starting */
	if (ioctl(fd, GROUP_IOC_CLEAR) < 0) {
		perror("ioctl CLEAR");
		close(fd);
		return 1;
	}

	pid_t p1 = fork();
	if (p1 < 0) {
		perror("fork 1");
		close(fd);
		return 1;
	}
	if (p1 == 0) {
		int wfd = open(DEV_PATH, O_WRONLY);
		if (wfd < 0) {
			perror("child1 open");
			_exit(1);
		}
		const char *msg1 = "PROC1_CHUNK_0123456789ABCDEF\n";
		for (int i = 0; i < 20; i++) {
			ssize_t w = write(wfd, msg1, strlen(msg1));
			if (w < 0) {
				perror("child1 write");
				close(wfd);
				_exit(1);
			}
		}
		printf("Child 1 (PID %d) finished 20 writes\n", (int)getpid());
		close(wfd);
		_exit(0);
	}

	pid_t p2 = fork();
	if (p2 < 0) {
		perror("fork 2");
		close(fd);
		return 1;
	}
	if (p2 == 0) {
		int wfd = open(DEV_PATH, O_WRONLY);
		if (wfd < 0) {
			perror("child2 open");
			_exit(1);
		}
		const char *msg2 = "PROC2_BLOCK_FEDCBA9876543210\n";
		for (int i = 0; i < 20; i++) {
			ssize_t w = write(wfd, msg2, strlen(msg2));
			if (w < 0) {
				perror("child2 write");
				close(wfd);
				_exit(1);
			}
		}
		printf("Child 2 (PID %d) finished 20 writes\n", (int)getpid());
		close(wfd);
		_exit(0);
	}

	int status = 0;
	waitpid(p1, &status, 0);
	waitpid(p2, &status, 0);

	int byte_count = -1;
	if (ioctl(fd, GROUP_IOC_COUNT, &byte_count) < 0) {
		perror("ioctl COUNT");
		close(fd);
		return 1;
	}
	printf("Buffer byte count after 2 concurrent writers: %d bytes (max 3072)\n",
	       byte_count);

	char *read_buf = calloc((size_t)byte_count + 1, 1);
	if (!read_buf) {
		perror("calloc");
		close(fd);
		return 1;
	}
	off_t pos = 0;
	ssize_t nread = pread(fd, read_buf, (size_t)byte_count, pos);
	printf("Read back %zd bytes from %s\n", nread, DEV_PATH);
	free(read_buf);

	if (ioctl(fd, GROUP_IOC_CLEAR) < 0) {
		perror("ioctl CLEAR after read");
		close(fd);
		return 1;
	}

	byte_count = -1;
	if (ioctl(fd, GROUP_IOC_COUNT, &byte_count) < 0) {
		perror("ioctl COUNT after clear");
		close(fd);
		return 1;
	}
	printf("Buffer byte count after GROUP_IOC_CLEAR: %d bytes\n", byte_count);

	close(fd);
	return 0;
}
