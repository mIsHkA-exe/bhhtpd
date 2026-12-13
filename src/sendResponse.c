#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>

#include "bhttpd.h"

int sendAll(int clientFd, const char *buf, size_t len) {
  size_t sent = 0;
  while (sent < len) {
    ssize_t n = send(clientFd, buf + sent, len - sent, 0);
    if (n == -1) {
      if (errno == EINTR) continue;
      fprintf(stderr, "bhttpd: send: %s\n", strerror(errno));
      return -1;
    }
    sent += (size_t)n;
  }
  return 0;
}

int sendResponse(int clientFd , char* msg){
    if (sendAll(clientFd, msg, strlen(msg)) == -1) {
        fprintf(stderr, "bhttpd: Error occured while responding\n");
        return -1;
    }
    fprintf(stdout, "bhttpd: %s\n", msg);
    return 1 ;
}
