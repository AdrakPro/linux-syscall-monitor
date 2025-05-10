# Linux Syscall Monitor

[![Build and Test](https://github.com/apriorit/linux-syscall-monitor-spring-2025/actions/workflows/ci.yml/badge.svg)](https://github.com/apriorit/linux-syscall-monitor-spring-2025/actions/workflows/ci.yml)

A Linux kernel module that monitors selected system calls and can block specific processes from being executed.

## Table of Contents

- [Project Purpose](#project-purpose)
- [Architecture](#architecture)
   - [Components](#components)
   - [Procfs Commands](#procfs-commands)
- [Build & Run](#build--run)
   - [Prerequisites](#prerequisites)
   - [Building](#building)
   - [Testing](#testing)
   - [Debugging](#debugging)

## Project Purpose

To provide a monitoring and control mechanism over selected Linux system calls (e.g. `execve`, `open`, `write`, etc.) by:

- Logging them to kernel log or via procfs.
- Allowing dynamic control over syscall log level.
- Blocking specified executables from running.

## Architecture

### Components

- `main.c`  
  Initializes and registers `/proc/syscallmon`.

- `command_handler.c`  
  Implements command handling and read/write operations for the procfs node.

- `blocklist_stub.c`  
  Placeholder implementation for managing a list of blocked executable paths (to be replaced by actual blocking logic from Member 3).

- `syscall_buffer_stub.c`  
  Placeholder implementation for buffering syscall log events (to be replaced by actual circular buffer logic from Member 1).

### Procfs Commands

| Command                       | Effect                                   |
|-------------------------------|------------------------------------------|
| `startlogging`                | Enables syscall logging                  |
| `stoplogging`                 | Disables syscall logging                 |
| `setsyscalllevel <1/2/3>`     | Adjusts monitored syscall level          |
| `block <path>`                | Blocks execution of binary at path (stub)|
| `unblock <path>`              | Unblocks execution at path (stub)        |

## Build & Run

### Prerequisites

On Debian-based systems run:

```bash
sudo apt update
sudo apt install gcc make build-essential linux-headers-$(uname -r) -y
```

### Building

Run following commands to build the `syscall_monitor.ko` file. It automatically cleans previous build items and makes using all available threads. Returns 0 when the driver is accessible.

```bash
chmod +x build.sh
./build.sh
sudo insmod syscall_monitor.ko
```

### Testing

Run following commands to perform tests. It automatically removes previous driver and loads again. Automatically removes the driver, return 0 if all test cases succeed.

```bash
chmod +x tests/test.sh
./tests/test.sh
cat /proc/syscallmon
```

### Debugging

While performing build and test steps above, you can have separate commandline window opened with tracking kernel output in realtime.

```bash
sudo dmesg -wH
```
