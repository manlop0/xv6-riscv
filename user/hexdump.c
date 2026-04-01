#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(2, "Usage: hexdump <num_bytes> <file>\n");
        exit(1);
    }

    int n = atoi(argv[1]);
    if (n <= 0) {
        fprintf(2, "num_bytes must be a positive integer\n");
        exit(1);
    }

    int fd = open(argv[2], O_RDONLY);
    if (fd < 0) {
        fprintf(2, "Cannot open file %s\n", argv[2]);
        exit(1);
    }

    unsigned char* buf = malloc(n);
    if (buf == 0) {
        fprintf(2, "Memory allocation failed\n");
        close(fd);
        exit(1);
    }

    int bytes_read = read(fd, buf, n);
    if (bytes_read < 0) {
        fprintf(2, "hexdump: read error\n");
        free(buf);
        close(fd);
        exit(1);
    }

    char hex_chars[] = "0123456789ABCDEF";
    for(int i = 0; i < bytes_read; i++) {
        printf("%c%c ", hex_chars[(buf[i] >> 4) & 0xF], hex_chars[buf[i] & 0xF]);
    }
    printf("\n");

    close(fd);
    exit(0);
}