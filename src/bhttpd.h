#ifndef BHTTPD_H
#define BHTTPD_H
#endif

int checkPathArg(int opt, char* optarg, char* finalPath);
int createSocket(int port);
int handleRequest(int clientFd);
