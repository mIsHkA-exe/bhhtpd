#include "bhttpd.h"

#include <netinet/in.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char** argv) {
  int opt = 0;
  char logFile[1024];
  int port = 26216;  // default port
  int debugMode = 0;
  char configFilePath[1024];
  char serveFile[1024];
  int listenModeUnix = 0;
  char* concurrenceMode = NULL;
  char UnixSocketFilePath[1024];

  while ((opt = getopt(argc, argv, "l:dhc:Sp:s:r:w:")) != -1) {
    switch (opt) {
      case 'd':
        debugMode = 1;
        break;
      case 'p':
        port = strtol(optarg, NULL, 10);  // Secure conversion
        break;
      case 'l':
        if ((checkPathArg(opt, optarg, logFile) == -1)) {
          exit(1);
        }
        break;
      case 'h':
        printf(
            "bhttpd: Available command : \n -l : log file \n -p : input port "
            "\n -d : "
            "debug mode \n -h : help command \n -c : config file\n");
        exit(0);
      case 'c':
        if ((checkPathArg(opt, optarg, configFilePath) == -1)) {
          exit(1);
        }
        break;
      case 'S':
        listenModeUnix = 1;
        break;
      case 's':
        if ((checkPathArg(opt, optarg, UnixSocketFilePath) == -1)) {
          exit(1);
        }
        listenModeUnix = 1;
        break;
      case 'w':
        concurrenceMode = optarg;
        break;
      case 'r':
        if ((checkPathArg(opt, optarg, serveFile) == -1)) {
          exit(1);
        }
        break;
      default:
        fprintf(stderr,
                " bhttpd: Invalid command - please check available commands with -h "
                "options\n");
        exit(0);
    }
  }

  int mainSocketFd = createSocket(port);
  if (mainSocketFd == -1){
    exit(1);
  }

  int listenState = listen(mainSocketFd, 10);
  if (listenState == -1) {
    printf("Unable to switch the socket to listen mode\n");
    exit(1);
  }
  printf("Server is listening !\n");

  struct sockaddr_in clientaddr;
  int clientFd;
  socklen_t clientaddr_size = sizeof(clientaddr);
  while (1) {
    clientFd =
        accept(mainSocketFd, (struct sockaddr*)&clientaddr, &clientaddr_size);
    if (clientFd == -1) {
      printf("Failed to initiate the communication with the client !\n");
      continue;
    }
    printf("Connection established !\n");  // test connection with client

    char request[1024];  // request to store the client  request
    int requestByte = recv(clientFd, request, sizeof(request) - 1, 0);
    if (requestByte == -1) {
      printf("Unable to receive the client request !\n");
      continue;
    }
    request[requestByte] = '\0';
    printf("Request : %s\n Request-size : %d\n", request, requestByte);
    int valid = strncmp(request, "GET ", 4);
    if (valid == 0) {
      char* response = "HTTP/1.1 200 OK\r\nHello from my C server!\n";
      int responseByte = send(clientFd, response, strlen(response), 0);
      if (responseByte == -1) {
        printf("response failed !\n");
        continue;
      }
      printf("Response : %s\n Size : %d\n", response, responseByte);
      close(clientFd);
    } else {
      printf("Invalid requests\n");
      close(clientFd);
    }
  }
}
