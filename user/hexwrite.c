#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

int parse_hex_char(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(2, "Usage: hexwrite <hex_string> <file>\n");
        exit(1);
    }

    char* hexstr = argv[1];
    int len = strlen(hexstr);
    if (len % 2 != 0) {
        fprintf(2, "Hex string must have an even number of characters\n");
        exit(1);
    }

    int fd = open(argv[2], O_WRONLY);
    if (fd < 0) {
        fprintf(2, "Cannot open file %s\n", argv[2]);
        exit(1);
    }

    int num_bytes = len / 2;
    char* bytes = malloc(num_bytes);
    if (bytes == 0) {
        fprintf(2, "Memory allocation failed\n");
        close(fd);
        exit(1);
    }

    for (int i = 0; i < num_bytes; i++) {
        int high = parse_hex_char(hexstr[2*i]);
        int low = parse_hex_char(hexstr[2*i + 1]);
        if (high == -1 || low == -1) {
            fprintf(2, "Invalid hex character in input\n");
            free(bytes);
            close(fd);
            exit(1);
        }
        bytes[i] = (high << 4) | low;
    }

    if (write(fd, bytes, num_bytes) != num_bytes) {
        fprintf(2, "Failed to write to file %s\n", argv[2]);
        free(bytes);
        close(fd);
        exit(1);
    }

    free(bytes);
    close(fd);
    exit(0);
}