#include "EchoAssignment.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <arpa/inet.h>

// !IMPORTANT: allowed system calls.
// !DO NOT USE OTHER NETWORK SYSCALLS (send, recv, select, poll, epoll, fork
// etc.)
//  * socket
//  * bind
//  * listen
//  * accept
//  * read
//  * write
//  * close
//  * getsockname
//  * getpeername
// See below for their usage.
// https://github.com/ANLAB-KAIST/KENSv3/wiki/Misc:-External-Resources#linux-manuals

int EchoAssignment::serverMain(const char *bind_ip, int port,
                               const char *server_hello) {
  // Your server code
  // !IMPORTANT: do not use global variables and do not define/use functions
  // !IMPORTANT: for all system calls, when an error happens, your program must
  // return. e.g., if an read() call return -1, return -1 for serverMain.

  int listen_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (listen_fd < 0) {
    return -1;
  }

  struct sockaddr_in server_addr;
  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons(port);
  server_addr.sin_addr.s_addr = inet_addr(bind_ip);

  if (bind(listen_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
    close(listen_fd);
    return -1;
  }

  if (listen(listen_fd, 10) < 0) {
    close(listen_fd);
    return -1;
  }

  while (true) {
    struct sockaddr_in client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    int client_fd = accept(listen_fd, (struct sockaddr *)&client_addr, &client_addr_len);
    if (client_fd < 0) {
      break;
    }

    char buffer[512];
    int bytes_read = read(client_fd, buffer, sizeof(buffer));
    if (bytes_read <= 0) {
      close(client_fd);
      // close(listen_fd);
      // return -1;
      continue;
    }
    buffer[bytes_read] = '\0';

    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));

    char* newline = strchr(buffer, '\n');
    if (newline) {
      *newline = '\0';
    }

    submitAnswer(client_ip, buffer);

    if (newline) {
      *newline = '\n';
    }

    char response[512];

    // char server_ip[INET_ADDRSTRLEN];
    // inet_ntop(AF_INET, &server_addr.sin_addr, server_ip, sizeof(server_ip));

    if (strcmp(buffer, "hello\n") == 0) {
      snprintf(response, sizeof(response), "%s\n", server_hello);
      write(client_fd, response, strlen(response));
    }
    else if (strcmp(buffer, "whoami\n") == 0) {
      snprintf(response, sizeof(response), "%s\n", client_ip);
      write(client_fd, response, strlen(response));
    } else if (strcmp(buffer, "whoru\n") == 0) {
      struct sockaddr_in server_sockaddr;
      socklen_t server_sockaddr_len = sizeof(server_sockaddr);
      getsockname(client_fd, (struct sockaddr *)&server_sockaddr, &server_sockaddr_len);
      char server_ip[INET_ADDRSTRLEN];
      inet_ntop(AF_INET, &server_sockaddr.sin_addr, server_ip, sizeof(server_ip));

      snprintf(response, sizeof(response), "%s\n", server_ip);
      write(client_fd, response, strlen(response));
    } else {
      write(client_fd, buffer, bytes_read);
    }
    
    close(client_fd);
  }

  close(listen_fd);
  return 0;
}

int EchoAssignment::clientMain(const char *server_ip, int port,
                               const char *command) {
  // Your client code
  // !IMPORTANT: do not use global variables and do not define/use functions
  // !IMPORTANT: for all system calls, when an error happens, your program must
  // return. e.g., if an read() call return -1, return -1 for clientMain.

  int socket_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (socket_fd < 0) {
    return -1;
  }

  struct sockaddr_in server_addr;
  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons(port);
  server_addr.sin_addr.s_addr = inet_addr(server_ip);

  if (connect(socket_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
    close(socket_fd);
    return -1;
  }

  char request[512];
  snprintf(request, sizeof(request), "%s\n", command);

  if (write(socket_fd, request, strlen(request)) < 0) {
    close(socket_fd);
    return -1;
  }

  char response[512];
  int bytes_read = read(socket_fd, response, sizeof(response));
  if (bytes_read < 0) {
    close(socket_fd);
    return -1;
  }

  response[bytes_read] = '\0';

  char* newline = strchr(response, '\n');
  if (newline) {
    *newline = '\0';
  }

  submitAnswer(server_ip, response);

  close(socket_fd);

  return 0;
}

static void print_usage(const char *program) {
  printf("Usage: %s <mode> <ip-address> <port-number> <command/server-hello>\n"
         "Modes:\n  c: client\n  s: server\n"
         "Client commands:\n"
         "  hello : server returns <server-hello>\n"
         "  whoami: server returns <client-ip>\n"
         "  whoru : server returns <server-ip>\n"
         "  others: server echos\n"
         "Note: each command is terminated by newline character (\\n)\n"
         "Examples:\n"
         "  server: %s s 0.0.0.0 9000 hello-client\n"
         "  client: %s c 127.0.0.1 9000 whoami\n",
         program, program, program);
}

int EchoAssignment::Main(int argc, char *argv[]) {

  if (argc == 0)
    return 1;

  if (argc != 5) {
    print_usage(argv[0]);
    return 1;
  }

  int port = atoi(argv[3]);
  if (port == 0) {
    printf("Wrong port number\n");
    print_usage(argv[0]);
  }

  switch (*argv[1]) {
  case 'c':
    return clientMain(argv[2], port, argv[4]);
  case 's':
    return serverMain(argv[2], port, argv[4]);
  default:
    print_usage(argv[0]);
    return 1;
  }
}
