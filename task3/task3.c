#include <sys/wait.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>


int main(int argc, char *argv[]) {

    int pipefd[2];
    if (pipe(pipefd) < 0) {
        perror("Error: pipe failed\n");
        exit(EXIT_FAILURE);
    }

    int pid = fork();

    if (pid < 0) {
        perror("Error: fork failed\n");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        if (close(pipefd[1]) < 0) {
            perror("Error: close pipefd-1 failed\n");
            exit(EXIT_FAILURE);
        }

        char buf[4096];
        ssize_t bytes_read;

        while ((bytes_read = read(pipefd[0], buf, sizeof(buf) - 1)) > 0) {
            ssize_t w = 0;
            while (w < bytes_read) {
                ssize_t n = write(1, buf + w, bytes_read - w);
                if (n < 0) {
                    perror("Error: write failed\n");
                    exit(EXIT_FAILURE);
                }
                w += n;
            }
        }

        if (bytes_read < 0) {
            perror("Error: read failed\n");
            exit(EXIT_FAILURE);
        }

        if (close(pipefd[0]) < 0) {
            perror("Error: close pipefd-0 failed\n");
            exit(EXIT_FAILURE);
        }

        exit(EXIT_SUCCESS);

    } else {
        if (close(pipefd[0]) < 0) {
            perror("Error: close pipefd-0 failed\n");
            exit(EXIT_FAILURE);
        }

        for (int i = 1; i < argc; i++) {
            char *buf = argv[i];
            int len = strlen(buf);
            int w = 0;

            while (w < len) {
                ssize_t n = write(pipefd[1], buf + w, len - w);
                if (n < 0) {
                    perror("Error: write failed\n");
                    exit(EXIT_FAILURE);
                }
                w += n;
            }

            if (write(pipefd[1], "\n", 1) < 0) {
                perror("Error: write failed\n");
                exit(EXIT_FAILURE);
            }
        }
        

        if (close(pipefd[1]) < 0) {
            perror("Error: close pipefd-1 failed\n");
            exit(EXIT_FAILURE);
        }

        wait(NULL);
        exit(EXIT_SUCCESS);
    }
}