#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>

int main() {
    int fd;
    char buffer[1024];

    // Open file (open syscall)
    fd = open("test.txt", O_CREAT | O_RDWR, 0644);
    if (fd < 0) {
        perror("open failed");
        return 1;
    }

    // Write to file (write syscall)
    write(fd, "Test data\n", 10);

    // Seek in file (lseek syscall)
    lseek(fd, 0, SEEK_SET);

    // Read from file (read syscall)
    read(fd, buffer, 10);

    // Close file (close syscall)
    close(fd);

    // Change permissions (chmod syscall)
    chmod("test.txt", 0600);

    // Remove file (unlink syscall)
    unlink("test.txt");

    return 0;
}
