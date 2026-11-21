#include <arpa/inet.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUF_SIZE 64
#define PORT 8000
#define LISTEN_BACKLOG 32

#define handle_error(msg)                                                                          \
  do {                                                                                             \
    perror(msg);                                                                                   \
    exit(EXIT_FAILURE);                                                                            \
  } while (0)

// Shared counters for: total # messages, and counter of clients (used for
// assigning client IDs)
int total_message_count = 0;
int client_id_counter = 1;

// Mutexs to protect above global state.
pthread_mutex_t count_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t client_id_mutex = PTHREAD_MUTEX_INITIALIZER;

struct client_info {
  int cfd;
  int client_id;
};

void *handle_client(void *arg) {
  struct client_info *client = (struct client_info *)arg;

  // TODO: print the message received from client
  // TODO: increase total_message_count per message
  int client_fd = client->cfd;
  int client_id = client->client_id;

  char buffer[BUF_SIZE];
  ssize_t bytes_read = 0;
  while ((bytes_read = read(client_fd, buffer, BUF_SIZE)) >= 1) {
    buffer[bytes_read] = '\0';

    pthread_mutex_lock(&count_mutex);
    total_message_count++;
    printf("Msg #  %d; Client ID %d: %s", total_message_count, client_id, buffer);
    pthread_mutex_unlock(&count_mutex);
  }

  if (bytes_read == -1) {
    handle_error("Read failed");
  }

  if (bytes_read == 0) {
    if (close(client_fd) == -1) {
      handle_error("Close failed");
    }
  }

  printf("Ending thread for client %d\n", client_id);

  free(client);
  client = NULL;

  return NULL;
}

int main() {
  struct sockaddr_in addr;
  int sfd;

  sfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sfd == -1) {
    handle_error("socket");
  }

  memset(&addr, 0, sizeof(struct sockaddr_in));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(PORT);
  addr.sin_addr.s_addr = htonl(INADDR_ANY);

  if (bind(sfd, (struct sockaddr *)&addr, sizeof(struct sockaddr_in)) == -1) {
    handle_error("bind");
  }

  if (listen(sfd, LISTEN_BACKLOG) == -1) {
    handle_error("listen");
  }

  for (;;) {
    // TODO: create a new thread when a new connection is encountered
    // TODO: call handle_client() when launching a new thread, and provide
    // client_info

    struct client_info *new_client = (struct client_info *)malloc(sizeof(struct client_info));

    if (new_client == NULL) {
      handle_error("Malloc failed");
    }

    new_client->cfd = accept(sfd, NULL, NULL);

    if (new_client->cfd == -1) {
      free(new_client);
      handle_error("Accept failed");
    }

    pthread_mutex_lock(&client_id_mutex);
    new_client->client_id = client_id_counter;
    client_id_counter++;
    printf("New client created! ID %d on socket FD %d\n", (client_id_counter - 1), new_client->cfd);
    pthread_mutex_unlock(&client_id_mutex);

    pthread_t thread;

    if (pthread_create(&thread, NULL, handle_client, new_client) == -1) {
      free(new_client);
      handle_error("Pthread create failed");
    }

    pthread_detach(thread);
  }

  if (close(sfd) == -1) {
    handle_error("close");
  }

  return 0;
}
