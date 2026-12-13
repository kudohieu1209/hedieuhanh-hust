#include "kernel/types.h"
#include "kernel/fs/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  sync();
  exit(0);
}
