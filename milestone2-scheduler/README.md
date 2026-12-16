# SciCoreOS — CPU Scheduler & `/proc/schedinfo_g10` (Milestone 2)

Custom Linux kernel **6.18.67-scicoreos-g10** (Group 10) on Ubuntu 24.04 (VMware) with a **150 ms** `SCHED_RR` timeslice (`((10 mod 4) + 1) * 50 ms`), loadable `/proc/schedinfo_g10` module with policy and nice-range filtering, and the `schedtest` benchmark utility.

## Contents
- `schedinfo.c` & `Makefile`: Kernel module exposing `/proc/schedinfo_g10` with `policy_filter`, `min_nice`, and `max_nice` module parameters.
- `schedtest.c`: User-space C benchmark comparing `SCHED_OTHER` nice levels and `SCHED_RR` priorities.
- `rr_timeslice_150ms.patch`: Patch updating `RR_TIMESLICE` in `include/linux/sched/rt.h` from `100 ms` to `150 ms`.
- `verification_output.txt`: Captured verification output on kernel `6.18.67-scicoreos-g10`.
