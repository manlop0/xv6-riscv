#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

int main() {
  int mu = mutex();
  if (mu < 0) {
    fprintf(2, "Mutex creation failed\n");
    exit(1);
  }


  printf("\n=== Test 1: read/write mutex ===\n");

  char buf[8];

  if (read(mu, buf, 1) < 0) {
    printf("SUCCESS: read failed as expected\n");
  } else {
    printf("FAIL: read succeeded unexpectedly\n");
  }

  if (write(mu, "a", 1) < 0) {
    printf("SUCCESS: write failed as expected\n");
  } else {
    printf("FAIL: write succeeded unexpectedly\n");
  }


  printf("\n=== Test 2: unlocking mutex owned by another process ===\n");
  int pid = fork();
  if (pid < 0) {
    fprintf(2, "Fork failed\n");
    exit(1);
  } else if (pid == 0) {
    mutex_lock(mu);
    pause(10);
    mutex_unlock(mu);
    exit(0);
  }
  pause(2);
  if (mutex_unlock(mu) < 0) {
    printf("SUCCESS: unlock failed as expected\n");
  } else {
    printf("FAIL: unlock succeeded unexpectedly\n");
  }
  wait(0);


  printf("\n=== Test 3(a): closing locked mutex by owner ===\n");
  pid = fork();
  if (pid < 0) {
    fprintf(2, "Fork failed\n");
    exit(1);
  } else if (pid == 0) {
    mutex_lock(mu);
    close(mu);
    pause(5);
    exit(0);
  }
  pause(2);
  if (mutex_lock(mu) == 0) {
    printf("SUCCESS: mutex was automatically unlocked when owner closed it\n");
    mutex_unlock(mu);
  } else {
    printf("FAIL: mutex remained locked after owner closed it\n");
  }
  wait(0);


  printf("\n=== Test 3(b): closing locked mutex by non-owner ===\n");
  mutex_lock(mu);
  pid = fork();
  if (pid < 0) {
    fprintf(2, "Fork failed\n");
    exit(1);
  } else if (pid == 0) {
    close(mu);
    exit(0);
  }
  wait(0);
  if (mutex_unlock(mu) == 0) {
    printf("SUCCESS: mutex remained locked by owner even after another process closed it\n");
  } else {
    printf("FAIL: mutex was unlocked by closing it in another process\n");
  }


  printf("\n=== Test 4: process exit with locked mutex ===\n");
  pid = fork();
  if (pid < 0) {
    fprintf(2, "Fork failed\n");
    exit(1);
  } else if (pid == 0) {
    mutex_lock(mu);
    exit(0);
  }
  wait(0);

  if (mutex_lock(mu) == 0) {
    printf("SUCCESS: mutex unlocked when owner exited.\n");
  } else {
    printf("FAIL: mutex still locked after owner exited\n");
  }

  close(mu);
  exit(0);
}