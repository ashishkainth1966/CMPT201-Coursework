#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 8001
#define BUF_SIZE 1024
#define ADDR "127.0.0.1"

#define handle_error(msg)                                                                          \
  do {                                                                                             \
    perror(msg);                                                                                   \
    exit(EXIT_FAILURE);                                                                            \
  } while (0)

#define NUM_MSG 5

static const char *messages[NUM_MSG] = {"Hello", "Apple", "Car", "Green", "Dog"};

int main() {
  int sfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sfd == -1) {
    handle_error("socket");
  }

  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(struct sockaddr_in));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(PORT);
  if (inet_pton(AF_INET, ADDR, &addr.sin_addr) <= 0) {
    handle_error("inet_pton");
  }

  if (connect(sfd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
    handle_error("connect");
  }

  char buf[BUF_SIZE];
  for (int i = 0; i < NUM_MSG; i++) {
    sleep(1);
    // prepare message
    // this pads the desination with NULL
    strncpy(buf, messages[i], BUF_SIZE);

    if (write(sfd, buf, BUF_SIZE) == -1) {
      handle_error("write");
    } else {
      printf("Sent: %s\n", messages[i]);
    }
  }

  exit(EXIT_SUCCESS);
}

/*
Questions to answer at top of server.c:
(You should not need to change client.c)
Understanding the Client:
1. How is the client sending data to the server? What protocol?
Answer: The TCP protocol is being used as the socket being created uses domain AF_INET and type
SOCK_STREAM. It then uses connect to connect to IP address 127.0.0.1 an port number 8001. The
client sends data to the server using write() and a char messages array. The client sleep for one
second before sending a message. It then copies the message from the char messages array into a
char buf. The client then uses the char buf anf it's size BUF_SIZE to write into the connected
socket.

2. What data is the client sending to the server?
Answer: The client sends five messages to the server using write() and a char *messages[NUM_MSG]
array where NUM_MSG is 5. It uses a for loop to send "Hello", "Dog", "Car", "Green" and "Dog"
to the server. The client sleep for one second before sending a message. It then copies the message
from the char messages array index i into a char buf of size 1024 bytes using strncpy. The client
then uses the char buf and it's size BUF_SIZE which is 1024 to write to the connected socket.

Understanding the Server:
1. Explain the argument that the `run_acceptor` thread is passed as an argument.
Answer: The argument passed to the 'run_acceptor' thread is a pointer to a struct acceptor_args.
The pointer contains an atomic_bool variable called 'run'. This variable is used to run a while
loop inside the 'run_acceptor' function while it is true. The loop runs and keeps accepting new
clients and creates a thread for each accepted client until it is terminated.
The element 'list_handle' contains a pointer to a struct list_handle. This pointer points to a
shared linked list containing info about the last list node and list's node count. The list_handle
is then passed to each client created.
The third element in the argument is a pointer to a mutex. This mutex is then passed down to each
client created. Each client uses the mutex to add messages to the same shared list. This mutex help
prevent two client threads access and try to add a message to the same shared list at the same
time.

2. How are received messages stored?
Answer: The received messages are stored in a shared singly linked list. Each client thread creates
a new_node to be added to the list using malloc. It also assigns 1024 bytes in memory using malloc
to copy the actual message in the new_mode's data buffer for each node. It then used memcpy to copy
the message in the new_node's data buffer. The client then acquires a mutex, calls the
add_to_list() function and safely adds the new_node to the end of the shared singly linked list.
After adding the message the mutex is released.

3. What does `main()` do with the received messages?
Answer: The main thread uses a while loop to keep waiting until MAX_CLIENTS * NUM_MSG_PER_CLIENT
number of messages are received. After receiving the required number of messaged it sets the
acceptor thread's aargs argument's run element to false and calls pthread_join on the
acceptor_thread. It then checks to make sure that enough messaged were received. It then calls the
collect_all(head) function which loops through the shared singly linked list. It then prints the
message stored in each node's data buffer. After printing the data buffer's message, it frees the
data buffer and it's node. It then prints the number of collected messages and checks to see if
all messages were collected and then print the results.

4. How are threads used in this sample code?
Answer: There are three different threads used in this sample code. Main thread, acceptor thread
and client threads.
The main thread starts the acceptor thread. It also keeps a check to see if required number of
messages have been recieved. Once received, it change's the run variable in the acceptor thread's
argument to notify it to stop. It then joins the acceptor thread, prints all the collected messages,
frees the linked list and check and prints if enough messages were received or not.
The acceptor thread generates the server's listening socket and set it to be non-blocking, It then
runs a while loop that accepts MAX_CLIENTS which is 4 clients. After acceoting a client, it creates
a thread for that client. Once, the while loop terminates, it uses a for loop, to set each client
thread's run flag to false, wait on the client and the close the client socket.
The client thread sets its own socket to be non blocking. It then read messages from it's own
socket using a while loop. If bytes read by the client's read are more than 0, it then adds the
message into the shared singly linked list using a mutex. Once it detects that the acceptor thread
has set the client's run flag to be false, the read while loop terminates and the client thread
calls close(cfd) to close it's own client socket.

Explain the use of non-blocking sockets in this lab.
1. How are sockets made non-blocking?
Answer: The sockets are made non-blocking using the set_non_blocking() function. It gets the
current flag first by calling fcntl(fd, F_GETFL, 0). It then calls fcntl(fd, F_SETFL, flags |
O_NONBLOCK) to update the flags and set O_NONBLOCK which makes a socker non-blocking.

2. What sockets are made non-blocking?
Answer: The server's listening socket sfd is made non-blocking in the acceptor thread. Each
connected client's socket cfd is made non-blocking in their own thread before reading messages.

3. Why are these sockets made non-blocking? What purpose does it serve?
Answer: The sockets are made non-blocking to terminate threads with the 'run' flag. Accept and
read are blocking calls. If a thread calls a blcoking accept or read then it has to wait until a
new client is accepted or a new message is read. This blocks the threads from verifying if their
run flag has been changed. By making sockets non-blocking the thread does not wait on accept and
read. If no new info is available for a non-blocking socket to process, the thread moves to the
next line of code for execution. The non-blocking sockets help threads verify their 'run' flag and
if the flag modifies to false, it acts as an indicator for the threads to exit their loops. Thus,
non-blocking sockets help thread terminate appropriately at the right moment and let the calling
threads call join on the respective threads.
*/

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#define BUF_SIZE 1024
#define PORT 8001
#define LISTEN_BACKLOG 32
#define MAX_CLIENTS 4
#define NUM_MSG_PER_CLIENT 5

#define handle_error(msg)                                                                          \
  do {                                                                                             \
    perror(msg);                                                                                   \
    exit(EXIT_FAILURE);                                                                            \
  } while (0)

struct list_node {
  struct list_node *next;
  void *data;
};

struct list_handle {
  struct list_node *last;
  volatile uint32_t count;
};

struct client_args {
  atomic_bool run;

  int cfd;
  struct list_handle *list_handle;
  pthread_mutex_t *list_lock;
};

struct acceptor_args {
  atomic_bool run;

  struct list_handle *list_handle;
  pthread_mutex_t *list_lock;
};

int init_server_socket() {
  struct sockaddr_in addr;

  int sfd = socket(AF_INET, SOCK_STREAM, 0);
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

  return sfd;
}

// Set a file descriptor to non-blocking mode
void set_non_blocking(int fd) {
  int flags = fcntl(fd, F_GETFL, 0);
  if (flags == -1) {
    perror("fcntl F_GETFL");
    exit(EXIT_FAILURE);
  }
  if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
    perror("fcntl F_SETFL");
    exit(EXIT_FAILURE);
  }
}

void add_to_list(struct list_handle *list_handle, struct list_node *new_node) {
  struct list_node *last_node = list_handle->last;
  last_node->next = new_node;
  list_handle->last = last_node->next;
  list_handle->count++;
}

int collect_all(struct list_node head) {
  struct list_node *node = head.next; // get first node after head
  uint32_t total = 0;

  while (node != NULL) {
    printf("Collected: %s\n", (char *)node->data);
    total++;

    // Free node and advance to next item
    struct list_node *next = node->next;
    free(node->data);
    free(node);
    node = next;
  }

  return total;
}

static void *run_client(void *args) {
  struct client_args *cargs = (struct client_args *)args;
  int cfd = cargs->cfd;
  set_non_blocking(cfd);

  char msg_buf[BUF_SIZE];

  while (cargs->run) {
    ssize_t bytes_read = read(cfd, &msg_buf, BUF_SIZE);
    if (bytes_read == -1) {
      if (!(errno == EAGAIN || errno == EWOULDBLOCK)) {
        perror("Problem reading from socket!\n");
        break;
      }
    } else if (bytes_read > 0) {
      // Create node with data
      struct list_node *new_node = malloc(sizeof(struct list_node));
      new_node->next = NULL;
      new_node->data = malloc(BUF_SIZE);
      memcpy(new_node->data, msg_buf, BUF_SIZE);

      struct list_handle *list_handle = cargs->list_handle;
      // TODO: Safely use add_to_list to add new_node to the list
      pthread_mutex_lock(cargs->list_lock);
      add_to_list(list_handle, new_node);
      pthread_mutex_unlock(cargs->list_lock);
    }
  }

  if (close(cfd) == -1) {
    perror("client thread close");
  }
  return NULL;
}

static void *run_acceptor(void *args) {
  int sfd = init_server_socket();
  set_non_blocking(sfd);

  struct acceptor_args *aargs = (struct acceptor_args *)args;
  pthread_t threads[MAX_CLIENTS];
  struct client_args client_args[MAX_CLIENTS];

  printf("Accepting clients...\n");

  uint16_t num_clients = 0;
  while (aargs->run) {
    if (num_clients < MAX_CLIENTS) {
      int cfd = accept(sfd, NULL, NULL);
      if (cfd == -1) {
        if (!(errno == EAGAIN || errno == EWOULDBLOCK)) {
          handle_error("accept");
        }
      } else {
        client_args[num_clients].cfd = cfd;
        client_args[num_clients].run = true;
        client_args[num_clients].list_handle = aargs->list_handle;
        client_args[num_clients].list_lock = aargs->list_lock;
        num_clients++;

        int index = num_clients - 1;

        // TODO: Create a new thread to handle the client
        if (pthread_create(&threads[index], NULL, run_client, &client_args[index]) != 0) {
          printf("Unable to create a new thread using pthread_create!\n");
          exit(EXIT_FAILURE);
        }

        printf("Client connected!\n");
      }
    }
  }

  printf("Not accepting any more clients!\n");

  // Shutdown and cleanup
  for (int i = 0; i < num_clients; i++) {
    // TODO: Set flag to stop the client thread
    // TODO: Wait for the client thread and close its socket
    client_args[i].run = false;
    pthread_join(threads[i], NULL);
    close(client_args[i].cfd);
  }

  if (close(sfd) == -1) {
    perror("closing server socket");
  }
  return NULL;
}

int main() {
  pthread_mutex_t list_mutex;
  pthread_mutex_init(&list_mutex, NULL);

  // List to store received messages
  // - Do not free list head (not dynamically allocated)
  struct list_node head = {NULL, NULL};
  struct list_node *last = &head;
  struct list_handle list_handle = {
      .last = &head,
      .count = 0,
  };

  pthread_t acceptor_thread;
  struct acceptor_args aargs = {
      .run = true,
      .list_handle = &list_handle,
      .list_lock = &list_mutex,
  };
  pthread_create(&acceptor_thread, NULL, run_acceptor, &aargs);

  // TODO: Wait until enough messages are received

  bool msg_flag = false;

  while (!msg_flag) {
    pthread_mutex_lock(&list_mutex);
    uint32_t msg_count = list_handle.count;
    pthread_mutex_unlock(&list_mutex);

    if (msg_count >= MAX_CLIENTS * NUM_MSG_PER_CLIENT) {
      msg_flag = true;
    }
  }

  aargs.run = false;
  pthread_join(acceptor_thread, NULL);

  if (list_handle.count != MAX_CLIENTS * NUM_MSG_PER_CLIENT) {
    printf("Not enough messages were received!\n");
    return 1;
  }

  int collected = collect_all(head);
  printf("Collected: %d\n", collected);
  if (collected != list_handle.count) {
    printf("Not all messages were collected!\n");
    return 1;
  } else {
    printf("All messages were collected!\n");
  }

  pthread_mutex_destroy(&list_mutex);

  return 0;
}
