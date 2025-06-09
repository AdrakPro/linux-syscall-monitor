#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>

int main() {
    // Create test file
    if (creat("testfile", 0644) < 0) {
        perror("creat");
        return 1;
    }

    // Test chown32
    if (chown("testfile", 1000, 1000) < 0) {
        perror("chown");
    }

    // Test lchown32
    if (lchown("testfile", 1000, 1000) < 0) {
        perror("lchown");
    }

    // Test fchown32
    int fd = open("testfile", O_RDWR);
    printf("Opened fd: %d\n", fd);
    if (fd < 0) {
        perror("open");
    } else {
        if (fchown(fd, 1000, 1000) < 0) {
            perror("fchown");
        }
        close(fd);
    }

    return 0;
}
