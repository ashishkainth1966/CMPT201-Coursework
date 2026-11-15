#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int main() {

  open("tmp", O_RDWR | O_CREAT, S_IUSR);

  const char *message = "Hello World!\n";

  write("tmp", message, strlen(message));

  return 0;
}
