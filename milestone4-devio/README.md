# SciCoreOS — Device Driver & I/O `/dev/group10` (Milestone 4)

Character device driver kernel module (`group_dev.ko`) for **linux-6.18.67-scicoreos-g10** (Group 10) on Ubuntu 24.04 (VMware), exposing `/dev/group10` with a mutex-protected **3 KB (`3072` bytes)** buffer (`((10 mod 4) + 1) KB`), `open`/`release`/`read`/`write` operations, and `ioctl` commands to clear the buffer (`GROUP_IOC_CLEAR`) and query the byte count (`GROUP_IOC_COUNT`).

## Contents
- `group_dev.c` & `Makefile`: Character device driver for `/dev/group10` with mutex synchronization and `ioctl` support.
- `devtest.c`: User-space test program spawning two concurrent writer processes, checking byte count via `ioctl`, reading back data, and clearing the buffer via `ioctl`.
- `verification_output.txt`: Captured `devtest` execution and `dmesg` output.
