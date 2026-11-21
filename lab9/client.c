/*
Questions to answer at top of client.c:
(You should not need to change the code in client.c)
1. What is the address of the server it is trying to connect to (IP address and port number).
Answer 1: The address of the server is 127.0.0.1 and the port number is 8000

2. Is it UDP or TCP? How do you know?
Answer 2: The second argument in the socket syscall is SOCK_STREAM. This tells us that the type of
the socket to be created is TCP. It also uses connect, write and read syscalls which are only used
in TCP.

3. The client is going to send some data to the server. Where does it get this data from? How can
you tell in the code?
Answer 3: The client is reading the datas using read() and file descriptor STDIN_FILENO. The
data can be fed by a user from regular standard input using a keyboard. The client then sends the
data it read to the server using write().

4. How does the client program end? How can you tell that in the code?
Answer 4: The client program ends by closing the socket it created using close (sfd) and then
exiting with a status value EXIT_SUCCESS indicating success.
The program also ends if socket(), inet_pton(), connect(), read() or wite() fails. In this case, it
exits early with satuts value EXIT_FAILURE.
It also ends if an empty line is sent while reading data from the user's input or an end of
input/file is detected.
*/

#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 8000
#define BUF_SIZE 64
#define ADDR "127.0.0.1"

#define handle_error(msg)                                                                          \
  do {                                                                                             \
    perror(msg);                                                                                   \
    exit(EXIT_FAILURE);                                                                            \
  } while (0)

int main() {
  struct sockaddr_in addr;
  int sfd;
  ssize_t num_read;
  char buf[BUF_SIZE];

  sfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sfd == -1) {
    handle_error("socket");
  }

  memset(&addr, 0, sizeof(struct sockaddr_in));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(PORT);
  if (inet_pton(AF_INET, ADDR, &addr.sin_addr) <= 0) {
    handle_error("inet_pton");
  }

  int res = connect(sfd, (struct sockaddr *)&addr, sizeof(struct sockaddr_in));
  if (res == -1) {
    handle_error("connect");
  }

  while ((num_read = read(STDIN_FILENO, buf, BUF_SIZE)) > 1) {
    if (write(sfd, buf, num_read) != num_read) {
      handle_error("write");
    }
    printf("Just sent %zd bytes.\n", num_read);
  }

  if (num_read == -1) {
    handle_error("read");
  }

  close(sfd);
  exit(EXIT_SUCCESS);
}
