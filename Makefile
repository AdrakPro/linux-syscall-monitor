obj-m += syscall_monitor.o

syscall_monitor-objs := \
	src/main.o \
	src/command_handler.o \
	src/blocklist_stub.o \
	src/syscall_buffer_stub.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

KERNEL_GCC := $(KDIR)/scripts/gcc-x86_64-$(shell uname -r)-$(shell uname -m)/bin/gcc

ifeq ($(wildcard $(KERNEL_GCC)),)
    CC := gcc
else
    CC := $(KERNEL_GCC)
endif

INCLUDE_DIR := $(PWD)/include

EXTRA_CFLAGS := -I$(INCLUDE_DIR)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules EXTRA_CFLAGS="$(EXTRA_CFLAGS)" CC=$(CC)

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
