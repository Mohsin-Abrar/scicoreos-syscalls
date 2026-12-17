#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv) {
	size_t mb = 80;
	if (argc > 1) {
		long v = strtol(argv[1], NULL, 10);
		if (v > 0)
			mb = (size_t)v;
	}

	size_t bytes = mb * 1024UL * 1024UL;
	size_t page_sz = (size_t)sysconf(_SC_PAGESIZE);
	unsigned char *buf = malloc(bytes);
	if (!buf) {
		perror("malloc");
		return 1;
	}

	/* Touch every page so resident memory (RSS) crosses 64 MB */
	for (size_t i = 0; i < bytes; i += page_sz) {
		buf[i] = (unsigned char)(i & 0xff);
	}

	printf("PID=%d allocated and faulted %zu MB. Sleeping 30s...\n",
	       (int)getpid(), mb);
	fflush(stdout);
	sleep(30);

	free(buf);
	return 0;
}
