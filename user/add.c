#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

int main(int argc, char *argv[]) {
    char buf[256];
    int i = 0;
    char c;
    int n;
    
    printf("Enter two numbers: ");
    
    while(i < sizeof(buf) - 1) {
        n = read(0, &c, 1);
        if (n < 0) {
            fprintf(2, "Error reading input\n");
            exit(1);
        }
        if (n == 0 || c == '\n') {
            break;
        }
        buf[i++] = c;
    }

    if (i == sizeof(buf) - 1 && c != '\n' && n != 0) {
        fprintf(2, "Error: Buffer overflow. Input is too long.\n");
        exit(1);
    }

    buf[i] = '\0';

    printf("|%s|\n", buf);

    if (i == 0) {
        fprintf(2, "No input provided\n");
        exit(1);
    }

    int space_idx = -1;
    int space_cnt = 0;
    for (int j = 0; j < i; j++) {
        char c = buf[j];
        
        if (c == ' ') {
            space_cnt++;
            space_idx = j;
        } else if (c < '0' || c > '9') {
            fprintf(2, "Error: Invalid character '%c' in input\n", c);
            exit(1);
        }
    }

    if (space_cnt != 1 || space_idx <= 0 || space_idx == i - 1) {
        fprintf(2, "Error: invalid format. Expected format: 'num1 num2'\n");
        exit(1);
    }

    buf[space_idx] = '\0';

    int num1 = atoi(buf);
    int num2 = atoi(buf + space_idx + 1);

    int sum = add(num1, num2);

    printf("Sum: %d\n", sum);
    exit(0);
}