#define _GNU_SOURCE
#include <errno.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static double now_sec(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static double cpu_sec(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
	return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static void run_worker(const char *label, int policy, int param_val, double duration_sec)
{
	double t0 = now_sec();
	double c0 = cpu_sec();
	volatile unsigned long long counter = 0;

	if (policy == SCHED_RR) {
		struct sched_param sp;
		memset(&sp, 0, sizeof(sp));
		sp.sched_priority = param_val;
		if (sched_setscheduler(0, SCHED_RR, &sp) != 0) {
			fprintf(stderr, "[%s] sched_setscheduler(SCHED_RR, prio=%d) failed: %s\n",
				label, param_val, strerror(errno));
		}
	} else {
		errno = 0;
		if (setpriority(PRIO_PROCESS, 0, param_val) != 0 && errno != 0) {
			fprintf(stderr, "[%s] setpriority(nice=%d) failed: %s\n",
				label, param_val, strerror(errno));
		}
	}

	while ((now_sec() - t0) < duration_sec) {
		counter++;
	}

	double wall = now_sec() - t0;
	double cput = cpu_sec() - c0;
	double share = (wall > 0.0) ? (cput / wall) * 100.0 : 0.0;

	printf("PID=%-6d %-18s cpu_time=%.3fs wall=%.3fs cpu_share=%.2f%% sink=%llu\n",
	       (int)getpid(), label, cput, wall, share, counter);
	fflush(stdout);
}

int main(void)
{
	double dur = 2.0;
	struct {
		const char *label;
		int policy;
		int val;
	} jobs[] = {
		{ "nice_high_10",  SCHED_OTHER, 10 },
		{ "nice_low_-5",   SCHED_OTHER, -5 },
		{ "rr_prio_10",    SCHED_RR,    10 },
		{ "rr_prio_20",    SCHED_RR,    20 },
	};
	size_t n = sizeof(jobs) / sizeof(jobs[0]);
	pid_t pids[4];

	printf("Running schedtest (%.1fs per worker)...\n", dur);
	for (size_t i = 0; i < n; i++) {
		pid_t pid = fork();
		if (pid < 0) {
			perror("fork");
			return 1;
		}
		if (pid == 0) {
			run_worker(jobs[i].label, jobs[i].policy, jobs[i].val, dur);
			_exit(0);
		}
		pids[i] = pid;
	}

	for (size_t i = 0; i < n; i++) {
		waitpid(pids[i], NULL, 0);
	}
	return 0;
}
