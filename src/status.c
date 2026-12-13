#include <stdio.h>
#include <string.h>
#include "bhttpd.h"
int status(int statusCode, int socketFd) {
  if (!statusCode || statusCode < 0) {
    fprintf(stderr, "bhttpd: wrong statusCode argument\n");
    return -1;
  }
  char* msg;
  switch (statusCode) {
    case 400:
        msg = "HTTP/1.1 400 Bad Request\r\n"
              "Content-Type: text/plain; charset=utf-8\r\n"
              "Content-Length: 12\r\n"
              "Connection: close\r\n"
              "\r\n"
              "Bad Request\n";
        break;
    case 403:
        msg = "HTTP/1.1 403 Forbidden\r\n"
              "Content-Type: text/plain; charset=utf-8\r\n"
              "Content-Length: 10\r\n"
              "Connection: close\r\n"
              "\r\n"
              "Forbidden\n";
        break;
    case 404:
        msg = "HTTP/1.1 404 Not Found\r\n"
              "Content-Type: text/plain; charset=utf-8\r\n"
              "Content-Length: 10\r\n"
              "Connection: close\r\n"
              "\r\n"
              "Not Found\n";
        break;
    case 500:
        msg = "HTTP/1.1 500 Internal Server Error\r\n"
              "Content-Type: text/plain; charset=utf-8\r\n"
              "Content-Length: 22\r\n"
              "Connection: close\r\n"
              "\r\n"
              "Internal Server Error\n";
        break;
    default:
        return -1;
}
  if (sendResponse(socketFd, msg) == -1) {
        return -1;
      };
    return (int)strlen(strstr(msg, "\r\n\r\n") + 4);
}
