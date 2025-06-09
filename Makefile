obj-m += syscall_monitor.o

syscall_monitor-objs := \
	src/main.o \
	src/ftrace_helper.o \
	src/syscall_hooks.o \
	src/command_handler.o \
	src/syscall_buffer.o \
	src/blocklist.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

# Default to 64-bit if not specified
ARCH_BIT ?= 64

ifeq ($(ARCH_BIT),32)
    ARCH := i386
    KERNEL_GCC := $(KDIR)/scripts/gcc-i386-$(shell uname -r)-$(shell uname -m)/bin/gcc
    EXTRA_CFLAGS += -m32 -std=gnu99 -DCONFIG_X86_32
else
    ARCH := x86_64
    KERNEL_GCC := $(KDIR)/scripts/gcc-x86_64-$(shell uname -r)-$(shell uname -m)/bin/gcc
    EXTRA_CFLAGS += -std=gnu99 -DCONFIG_X86_64
endif

ifeq ($(wildcard $(KERNEL_GCC)),)
    CC := gcc
else
    CC := $(KERNEL_GCC)
endif

INCLUDE_DIR := $(PWD)/include

EXTRA_CFLAGS := -I$(INCLUDE_DIR) -O3 \
	-Wall \
	-Wextra \
	-Wshadow \
	-Wformat \
	-Wstrict-prototypes \
	-Wcast-align \
	-Wwrite-strings \
	-Wno-pointer-arith

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules EXTRA_CFLAGS="$(EXTRA_CFLAGS)"

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

# Specific targets for 32-bit and 64-bit builds
32:
	$(MAKE) ARCH_BIT=32

64:
	$(MAKE) ARCH_BIT=64
