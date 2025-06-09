# Linux Syscall Monitor

[![Build and Test](https://github.com/apriorit/linux-syscall-monitor-spring-2025/actions/workflows/ci.yml/badge.svg)](https://github.com/apriorit/linux-syscall-monitor-spring-2025/actions/workflows/ci.yml)

A Linux kernel module that monitors selected system calls and can block specific processes from being executed.

## Table of Contents

- [Project Purpose](#project-purpose)
- [Architecture](#architecture)
   - [Components](#components)
   - [Procfs Commands](#procfs-commands)
- [Documentation](#documentation)
- [Build & Run](#build--run)
   - [Prerequisites](#prerequisites)
   - [Building](#building)
   - [Testing](#testing)
   - [Linting](#linting)
   - [Debugging](#debugging)

## Project Purpose

To provide a monitoring and control mechanism over selected Linux system calls (e.g. `execve`, `open`, `write`, etc.) by:

- Logging them to kernel log or via procfs.
- Allowing dynamic control over syscall log level.
- Blocking specified executables from running.

## Architecture

### Components

- `main.c`
  Initializes the `/proc/syscall_monitor` directory with `control` and `monitor` entries.

- `command_handler.c`
  Implements the read/write handlers for `/proc/syscall_monitor/control` to manage logging, syscall level, and path-based blocking.

- `blocklist.c`
  Implementation for managing a linked list of blocked executable paths.

- `syscall_buffer.c`
  Implementation for buffering syscall log events, used by the `/proc/syscall_monitor/monitor` read handler.

- `syscall_hooks.c`
  Main logic of hooking with ftrace to syscalls (64-bit and 32-bit).

- `ftrace_helper.c`
  Helper class for ftrace hooking.

### Procfs Commands

Write the following commands to `/proc/syscall_monitor/control`:

| Command                       | Effect                             |
|-------------------------------|------------------------------------|
| `startlogging`                | Enables syscall logging            |
| `stoplogging`                 | Disables syscall logging           |
| `setsyscalllevel <1/2/3>`     | Adjusts monitored syscall level    |
| `block <path>`                | Blocks execution of binary at path |
| `unblock <path>`              | Unblocks execution at path         |

For example to enable logging:

```bash
echo "startlogging" | sudo tee syscall_monitor > /dev/null
```

To read syscall log output, use:

```bash
cat /proc/syscall_monitor/monitor
```

## Documentation

To create docs locally, install Doxygen manually and run:

```bash
doxygen -u && doxygen
cd docs/
python3 -m http.server 8000 # requires python to run
```

## Build & Run

### Prerequisites

On Debian-based systems run:

```bash
sudo apt update
sudo apt install gcc make ccache build-essential linux-headers-$(uname -r) -y
```

Note that you need to take additional steps to run this program in WSL2 environment. [See this post reference](https://stackoverflow.com/questions/79295182/how-to-get-wsl2-kernel-headers).

### Building

Run following commands to build the `syscall_monitor.ko` file. It automatically cleans previous build items and makes using all available threads. Returns 0 when the driver is accessible.

```bash
chmod +x build.sh
./build.sh
sudo insmod syscall_monitor.ko # to load the driver
./build.sh clean # to clean the environment after building
```

### Testing

Run following commands to perform tests. It automatically removes previous driver and loads again. Automatically removes the driver, return 0 if all test cases succeed.
<!-- in final version, update line above to say that driver is not removable after installing -->

```bash
chmod +x tests/test_all.sh
./tests/test_all.sh
ls /proc/syscall_monitor # see the interface manually
cat /proc/syscall_monitor/monitor # check the monitor output
```

### Linting

Following lint requires `clang-format-14` package.

```bash
find . -type f \( -name '*.c' -o -name '*.h' \) -exec clang-format-14 -i {} +
```

### Debugging

While performing build and test steps above, you can have separate commandline window opened with tracking kernel output in realtime.

```bash
sudo dmesg -wH | grep "syscall_monitor"
```
