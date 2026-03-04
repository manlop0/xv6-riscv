#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int pid = fork();

  if (pid < 0) {
    fprintf(2, "Error: fork failed\n");
    exit(1);
  }

  if (pid == 0) {
    pause(50);
    exit(1);
  } else {
    printf("Parent PID: %d, Child PID: %d\n", getpid(), pid);

    if (kill(pid) < 0) {
        fprintf(2, "Error: kill failed\n");
    }

    int status;
    int cpid = wait(&status);

    if (cpid < 0) {
        fprintf(2, "Error: wait failed\n");
        exit(1);
    }

    printf("Child %d finished with status %d\n", cpid, status);
    exit(0);
  }
}
