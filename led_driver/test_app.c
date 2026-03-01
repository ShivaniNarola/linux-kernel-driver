#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

int main(int argc, char *argv[])
{
    int fd;
    if (argc != 2) {
        printf("Usage: %s <0|1>\n", argv[0]);
        return -1;
    }

    fd = open("/dev/led_driver", O_WRONLY);
    if (fd < 0) {
        perror("Failed to open /dev/led_driver");
        return -1;
    }

    if (write(fd, argv[1], strlen(argv[1])) < 0) {
        perror("Write failed");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

