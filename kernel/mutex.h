#include "sleeplock.h"

struct mutex {
  struct sleeplock lock;
};