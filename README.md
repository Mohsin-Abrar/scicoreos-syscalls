# SciCoreOS — Custom Linux Kernel & System Calls (Milestone 1)

Custom Linux kernel **6.18.67-scicoreos-g10** built and verified on Ubuntu 24.04 (VMware) with a custom boot banner and two custom x86_64 system calls.

## Features Implemented
- **Custom Boot Banner:** Logs `SciCoreOS Boot Banner: Custom Linux 6.18.67-scicoreos-g10 (Group 10)` at kernel boot (`dmesg`).
- **Syscall `548` (`scicoreos_hello`):** Logs invocation in the kernel ring buffer and returns `42`.
- **Syscall `549` (`scicoreos_sum`):** Adds two `long` arguments, logs the result in `dmesg`, and returns the sum (`15 + 27 = 42`).

## Files in This Repository
- `test_syscalls.c` — User-space C test program invoking syscalls `548` and `549`.
- `verification_output.txt` — Captured `uname -r`, `dmesg`, and test execution logs.

## How to Build & Run the Test
```bash
gcc -Wall -Wextra -o test_syscalls test_syscalls.c
./test_syscalls
sudo dmesg | grep -i "SciCoreOS" | tail -n 15

## Milestone 2 — CPU Scheduler (`milestone2-scheduler/`)
Added custom `150 ms` `SCHED_RR` timeslice patch (`linux-6.18.67-scicoreos-g10`), `/proc/schedinfo_g10` module with policy/nice filtering, `schedtest` benchmark, and captured verification output.

## Milestone 3 — Memory Management (`milestone3-memory/`)
Added loadable `memstat.ko` kernel module exposing `/proc/memstat_g10` with a **64 MB** RSS threshold check and `dmesg` warning, `memtest.c` test harness, and captured verification output.

## Milestone 4 — Device Driver & I/O (`milestone4-devio/`)
Added `group_dev.ko` character device driver exposing `/dev/group10` with a mutex-protected **3 KB** buffer and `ioctl` clear/count commands, `devtest.c` concurrent-writer test suite, and captured verification output.
