#ifndef BHTTPD_H
#define BHTTPD_H

#include <stddef.h>
#include <stdbool.h>
struct config {
  int port;
  int debug;
  char rootdir[1024];
  char logfile[1024];
  char unixsock[1024];
  bool portSet;
  bool debugSet;
  bool rootdirSet;
  bool logfileSet;
  bool unixsockSet;
};
int checkPathArg(int opt, char* optarg, char* finalPath, size_t finalPath_len);
int createSocket(int port);
int status(int statusCode, int socketFd);
int isValid(char* request, char* path, size_t path_len, char* method, size_t method_len, int socketFd);
int sendResponse(int clientFd, char* msg);
int sendAll(int clientFd, const char *buf, size_t len);
int readConfig(const char* path, struct config* cfg);
int handleRequest(int clientFd, char* serveFile, const char* logFile);
void logRequest(const char* logFile, const char* requestLine, int code,
                size_t size);
#endif
