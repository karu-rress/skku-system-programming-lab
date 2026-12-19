#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>

void println(const char *str) {
    while (*str) {
        if (*str == '\n') {
            printf("[\\n]");
        }
        else if (*str == '\r') {
            printf("[\\r]");
        }
        else {
            putchar(*str);
        }
        str++;
    }
    putchar('\n');
}

int main() {
    char filename[] = "hello-dos.txt";
    int fd;
    char buffer[16];

    fd = open(filename, O_RDWR | O_CREAT, 0755);
    read(fd, buffer, 6);
    println(buffer);
    read(fd, buffer + 6, 2);
    println(buffer);

    lseek(fd, -2, SEEK_CUR);
    buffer[0] = '\n';
    write(fd, buffer, 1);

    lseek(fd, 8, SEEK_SET);
    strcpy(buffer, "How");
    write(fd, buffer, 3);

    close(fd);

    fd = open(filename, O_WRONLY | O_CREAT | O_EXCL, 0755);
    if (fd < 0)
        printf("errno : %d, error code - EEXIST : %d\n", errno, EEXIST);

    return 0;
}
