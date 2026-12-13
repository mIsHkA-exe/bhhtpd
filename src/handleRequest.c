#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include "bhttpd.h"

static const char* contentType(const char* path) {
  const char* dot = strrchr(path, '.');
  if (dot == NULL) return "application/octet-stream";
  if (strcmp(dot, ".html") == 0) return "text/html; charset=utf-8";
  if (strcmp(dot, ".css") == 0) return "text/css";
  if (strcmp(dot, ".js") == 0) return "text/javascript";
  if (strcmp(dot, ".png") == 0) return "image/png";
  if (strcmp(dot, ".jpg") == 0 || strcmp(dot, ".jpeg") == 0)
    return "image/jpeg";
  return "application/octet-stream";
}

int handleRequest(int clientFd, char* serveFile, const char* logFile) {
  char request[1024];
  char requestLine[1024] = "";
  char path[1024];
  char method[8];
  char finalPath[1024];
  char header[256];
  const char* suffix;
  char* buffer = NULL;
  int fd = -1;
  int code = 500;
  size_t size = 0;
  size_t fileSize = 0;
  size_t total = 0;
  int n;
  int headerLen;
  struct stat st;

  ssize_t requestSize = recv(clientFd, request, sizeof(request) - 1, 0);
  if (requestSize == 0) {
    return 1;
  }
  if (requestSize == -1) {
    goto end;
  }
  request[requestSize] = '\0';
  snprintf(requestLine, sizeof requestLine, "%.*s",
           (int)strcspn(request, "\r\n"), request);
  printf("Request : %s\n", requestLine);

  if (isValid(request, path, sizeof path, method, sizeof method, clientFd) ==
          -1 ||
      strstr(path, "..") != NULL) {
    code = 400;
    goto end;
  }

  suffix = (path[strlen(path) - 1] == '/') ? "index.html" : "";
  n = snprintf(finalPath, sizeof finalPath, "%s%s%s", serveFile, path, suffix);
  if (n < 0 || (size_t)n >= sizeof finalPath) {
    goto end;
  }

  fd = open(finalPath, O_RDONLY);
  if (fd == -1) {
    code = errno == ENOENT ? 404 : errno == EACCES ? 403 : 500;
    goto end;
  }
  if (fstat(fd, &st) == -1) {
    goto end;
  }
  if (!S_ISREG(st.st_mode)) {
    code = 404;
    goto end;
  }

  fileSize = (size_t)st.st_size;
  buffer = malloc(fileSize > 0 ? fileSize : 1);
  if (buffer == NULL) {
    goto end;
  }
  while (total < fileSize) {
    ssize_t r = read(fd, buffer + total, fileSize - total);
    if (r == -1) {
      if (errno == EINTR) continue;
      goto end;
    }
    if (r == 0) break;
    total += (size_t)r;
  }

  headerLen = snprintf(header, sizeof header,
                       "HTTP/1.1 200 OK\r\n"
                       "Content-Type: %s\r\n"
                       "Content-Length: %zu\r\n"
                       "Connection: close\r\n"
                       "\r\n",
                       contentType(finalPath), total);
  if (headerLen < 0 || (size_t)headerLen >= sizeof header) {
    goto end;
  }

  code = 200;
  if (sendAll(clientFd, header, (size_t)headerLen) == -1) {
    goto end;
  }
  if (strcmp(method, "HEAD") != 0) {
    if (sendAll(clientFd, buffer, total) == -1) {
      goto end;
    }
    size = total;
  }

end:
  if (code != 200) {
    int sent = status(code, clientFd);
    size = sent > 0 ? (size_t)sent : 0;
  }
  free(buffer);
  if (fd != -1) {
    close(fd);
  }
  logRequest(logFile, requestLine, code, size);
  return code == 200 ? 0 : -1;
}
