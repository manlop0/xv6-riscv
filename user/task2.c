#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int pipefd[2];

  if (pipe(pipefd) < 0) {
    fprintf(2, "Error: pipe failed\n");
    exit(1);
  }

  int pid = fork();

  if (pid < 0) {
    fprintf(2, "Error: fork failed\n");
    exit(1);
  }

  if (pid == 0) {
    if (close(0) < 0) {
        fprintf(2, "Error: close 0 failed\n");
        exit(1);
    }

    if (dup(pipefd[0]) < 0) {
        fprintf(2, "Error: dup pipefd failed\n");
        exit(1);
    }

    if (close(pipefd[0]) < 0) {
        fprintf(2, "Error: close pipefd-0 failed\n");
        exit(1);
    }
    
    if (close(pipefd[1]) < 0) {
        fprintf(2, "Error: close pipefd-1 failed\n");
        exit(1);
    }

    char *wc_argv[] = {"/wc", 0};
    exec("/wc", wc_argv);

    fprintf(2, "Error: exec failed\n");
    exit(1);
  } else {
    if (close(pipefd[0]) < 0) {
        fprintf(2, "Error: close pipefd-0 failed\n");
        exit(1);
    }

    for (int i = 1; i < argc; i++) {
        char *buf = argv[i];
        int len = strlen(buf);
        int w = 0;

        while (w < len) {
            int n = write(pipefd[1], buf + w, len - w);
            if (n < 0) {
                fprintf(2, "Error: write failed\n");
                exit(1);
            }
            w += n;
        }

        if (write(pipefd[1], "\n", 1) < 0) {
            fprintf(2, "Error: write failed\n");
            exit(1);
        }
    }

    if (close(pipefd[1]) < 0) {
        fprintf(2, "Error: close pipefd-1 failed\n");
        exit(1);
    }

    wait(0);
    exit(0);
  }
}
