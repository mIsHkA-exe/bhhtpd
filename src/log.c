#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <time.h>

#include "bhttpd.h"
static pthread_mutex_t logMutex = PTHREAD_MUTEX_INITIALIZER;
void logRequest(const char* logFile, const char* requestLine, int code,
                size_t size) {
  if (logFile == NULL || logFile[0] == '\0') {
    return;
  }

  time_t now = time(NULL);
  struct tm tmNow;
  char date[32];
  if (localtime_r(&now, &tmNow) == NULL ||
      strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S", &tmNow) == 0) {
    return;
  }

  pthread_mutex_lock(&logMutex);
  FILE* log = fopen(logFile, "a");
  if (log == NULL) {
    perror("bhttpd: log");
  } else {
    fprintf(log, "%s \"%s\" %d %zu\n", date, requestLine, code, size);
    fclose(log);
  }
  pthread_mutex_unlock(&logMutex);
}
