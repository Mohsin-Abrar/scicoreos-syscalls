# SciCoreOS Build & Troubleshooting Log (Group 10)

Environment: Ubuntu 24.04 on VMware, Linux kernel `6.18.67-scicoreos-g10`, GCC, Make, and Git.

## 1. Repository & Branching Workflow
- **Action:** Consolidated milestones (`milestone2-scheduler/`, `milestone3-memory/`, `milestone4-devio/`) into the `scicoreos-syscalls` repository on `main` with per-milestone `README.md` files and `verification_output.txt` logs.
- **Issue & Fix:** Attempting to push an independently initialized subdirectory directly into an existing remote caused unrelated root histories; resolved by cloning `scicoreos-syscalls` into `~/SciCoreOS/repo-sync/scicoreos-syscalls`, placing each milestone in its own folder, and updating the root `README.md`.

## 2. Milestone 2 — CPU Scheduler (`150 ms` `SCHED_RR` & `/proc/schedinfo_g10`)
- **Action:** Configured `SCHED_RR` timeslice to `150 ms` (`((10 mod 4) + 1) × 50 ms`), built and loaded the `/proc/schedinfo_g10` module, and ran `schedtest` across scheduling policies/nice values.

## 3. Milestone 3 — Memory Management (`64 MB` Threshold & `/proc/memstat_g10`)
- **Action:** Created `~/SciCoreOS/modules/memstat/memstat.c` and `Makefile`, built `memstat.ko` against `/home/mohsin/SciCoreOS/kernel/linux-6.18.67`, loaded it with `sudo insmod memstat.ko`, and tested with `~/SciCoreOS/tests/memtest` (`32 MB` below threshold and `80 MB` above `64 MB`).
- **Issue & Fix:** Launching `memtest 80 &` via a non-`exec` background wrapper captured the wrapper shell PID (`bash`) in `$!` rather than `memtest`'s PID; resolved by using `bash -c 'exec ~/SciCoreOS/tests/memtest ...' &` so `$!` matches the `memtest` process PID and triggers the `pr_warn` threshold check in `dmesg`.

## 4. Milestone 4 — Character Device Driver (`/dev/group10`, `3 KB` Buffer)
- **Action:** Created `~/SciCoreOS/modules/group_dev/group_dev.c` and `Makefile`, built `group_dev.ko` against `linux-6.18.67`, loaded it with `sudo insmod group_dev.ko`, and ran `~/SciCoreOS/tests/devtest` with two concurrent writer child processes, `GROUP_IOC_COUNT`, `pread`, and `GROUP_IOC_CLEAR`.
- **Issue & Fix:** `/dev/group10` initially created with `root:root` `0600` permissions; set permissions to `0666` (`sudo chmod 0666 /dev/group10`) for user-space test execution.
