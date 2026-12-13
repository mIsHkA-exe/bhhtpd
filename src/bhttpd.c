#define _POSIX_C_SOURCE 200809L
#include "bhttpd.h"

#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <pwd.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

enum workMode { MODE_FORK, MODE_THREAD, MODE_POLL };

struct clientArgs {
  int clientFd;
  char* rootdir;
  const char* logfile;
};

static void* clientThread(void* arg) {
  struct clientArgs* args = arg;
  handleRequest(args->clientFd, args->rootdir, args->logfile);
  close(args->clientFd);
  free(args);
  return NULL;
}

int main(int argc, char** argv) {
  int opt = 0;
  struct config cfg = {0};
  cfg.port = 26216;
  char configFilePath[1024];
  bool isConfigDefined = false;
  int listenModeUnix = 0;
  enum workMode mode = MODE_FORK;

  while ((opt = getopt(argc, argv, "l:t:dhc:Sp:s:r:w:")) != -1) {
    switch (opt) {
      case 'd':
        cfg.debug = 1;
        cfg.debugSet = true;
        break;
      case 'p': {
        char* end;
        errno = 0;
        long p = strtol(optarg, &end, 10);
        if (errno != 0 || *end != '\0' || p < 1 || p > 65535) {
          fprintf(stderr, "Invalid argument\n");
          exit(1);
        }
        cfg.port = (int)p;
        cfg.portSet = true;
        break;
      }
      case 't':
      case 'l':
        if (checkPathArg('l', optarg, cfg.logfile, sizeof cfg.logfile) == -1) {
          exit(1);
        }
        cfg.logfileSet = true;
        break;
      case 'h':
        printf(
            "bhttpd: Available command : \n -l : log file \n -p : input port "
            "\n -d : "
            "debug mode \n -h : help command \n -c : config file\n");
        exit(0);
      case 'c':
        if (checkPathArg(opt, optarg, configFilePath, sizeof configFilePath) ==
            -1) {
          exit(1);
        }
        isConfigDefined = true;
        break;
      case 'S':
        listenModeUnix = 1;
        break;
      case 's':
        if (checkPathArg(opt, optarg, cfg.unixsock, sizeof cfg.unixsock) ==
            -1) {
          exit(1);
        }
        cfg.unixsockSet = true;
        listenModeUnix = 1;
        break;
      case 'w':
        if (strcmp(optarg, "fork") == 0) {
          mode = MODE_FORK;
        } else if (strcmp(optarg, "thread") == 0) {
          mode = MODE_THREAD;
        } else if (strcmp(optarg, "poll") == 0) {
          mode = MODE_POLL;
        } else {
          fprintf(stderr, "bhttpd: Invalid working mode %s\n", optarg);
          exit(1);
        }
        break;
      case 'r':
        if (checkPathArg(opt, optarg, cfg.rootdir, sizeof cfg.rootdir) == -1) {
          exit(1);
        }
        cfg.rootdirSet = true;
        break;
      default:
        fprintf(stderr,
                " bhttpd: Invalid command - please check available commands "
                "with -h "
                "options\n");
        exit(0);
    }
  }

  if (isConfigDefined && readConfig(configFilePath, &cfg) == -1) {
    exit(1);
  }

  if (!cfg.rootdirSet && checkPathArg('r', "~/opt/bhttpd/srv", cfg.rootdir,
                                      sizeof cfg.rootdir) == -1) {
    exit(1);
  }

  if (mode == MODE_POLL) {
    fprintf(stderr, "bhttpd: poll mode not implemented yet\n");
    exit(1);
  }
  if (mode == MODE_FORK) {
    signal(SIGCHLD, SIG_IGN);
  }

  int mainSocketFd = createSocket(cfg.port);
  if (mainSocketFd == -1) {
    exit(1);
  }

  int listenState = listen(mainSocketFd, 10);
  if (listenState == -1) {
    printf("Unable to switch the socket to listen mode\n");
    exit(1);
  }
  printf("Server is listening !\n");

  struct sockaddr_in clientaddr;
  socklen_t clientaddr_size;
  int clientFd;
  while (1) {
    clientaddr_size = sizeof(clientaddr);
    clientFd =
        accept(mainSocketFd, (struct sockaddr*)&clientaddr, &clientaddr_size);
    if (clientFd == -1) {
      printf("Failed to initiate the communication with the client !\n");
      continue;
    }
    printf("Connection established !\n");  // test connection with client

    if (mode == MODE_THREAD) {
      struct clientArgs* args = malloc(sizeof *args);
      if (args == NULL) {
        close(clientFd);
        continue;
      }
      args->clientFd = clientFd;
      args->rootdir = cfg.rootdir;
      args->logfile = cfg.logfile;

      pthread_t tid;
      int rc = pthread_create(&tid, NULL, clientThread, args);
      if (rc != 0) {
        fprintf(stderr, "bhttpd: pthread_create: %s\n", strerror(rc));
        free(args);
        close(clientFd);
        continue;
      }
      pthread_detach(tid);
      continue;
    }

    fflush(stdout);
    pid_t pid = fork();
    if (pid == -1) {
      perror("bhttpd: fork");
      close(clientFd);
      continue;
    }
    if (pid == 0) {
      close(mainSocketFd);
      handleRequest(clientFd, cfg.rootdir, cfg.logfile);
      close(clientFd);
      fflush(stdout);
      _exit(0);
    }
    close(clientFd);
  }
}
