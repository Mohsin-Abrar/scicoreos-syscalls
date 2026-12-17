# SciCoreOS — Memory Management & `/proc/memstat_g10` (Milestone 3)

Out-of-tree Linux kernel module (`memstat.ko`) for **linux-6.18.67-scicoreos-g10** (Group 10) on Ubuntu 24.04 (VMware), exposing `/proc/memstat_g10` to track per-process resident memory (RSS), page faults, and VMA count against a **64 MB** threshold (`pr_warn` on exceedance).

## Contents
- `memstat.c` & `Makefile`: Kernel module implementing `/proc/memstat_g10` and the `64 MB` threshold check.
- `memtest.c`: User-space C test utility that allocates and faults pages below and above `64 MB`.
- `verification_output.txt`: Captured `32 MB` (below threshold) and `80 MB` (above threshold) verification output and `dmesg` logs.
