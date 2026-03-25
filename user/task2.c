#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

void print_args(int pid, int argc, char *argv[], int use_mutex, int mutex) {
  for (int i = 1; i < argc; i++) {
    if (use_mutex) {
        mutex_lock(mutex);
    }

    char* arg = argv[i];
    for (int j = 0; arg[j] != '\0'; j++) {
      printf("pid %d: arg %d, char '%c'\n", pid, i, arg[j]);
    }

    if (use_mutex) {
        mutex_unlock(mutex);
    }
  }
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    fprintf(2, "At least one argument is required\n");
    exit(1);
  }

  printf("\n=== Running without mutex ===\n");
  int pid = fork();
  if (pid < 0) {
    fprintf(2, "Fork failed\n");
    exit(1);
  } else if (pid == 0) {
    print_args(getpid(), argc, argv, 0, 0);
    exit(0);
  } else {
    print_args(getpid(), argc, argv, 0, 0);
    wait(0);
  }

  printf("\n=== Running with mutex ===\n");
  int mu = mutex();
  if (mu < 0) {
    fprintf(2, "Mutex creation failed\n");
    exit(1);
  }
  pid = fork();
  if (pid < 0) {
    fprintf(2, "Fork failed\n");
    exit(1);
  } else if (pid == 0) {
    print_args(getpid(), argc, argv, 1, mu);
    exit(0);
  } else {
    print_args(getpid(), argc, argv, 1, mu);
    wait(0);
    close(mu);
  }

  exit(0);
}