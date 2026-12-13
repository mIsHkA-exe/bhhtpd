#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bhttpd.h"

int readConfig(const char* path, struct config* cfg) {
  FILE* fd = fopen(path, "r");
  if (fd == NULL) {
    fprintf(stderr, "bhttpd: %s: %s\n", path, strerror(errno));
    return -1;
  }

  char line[1024];
  int lineNo = 0;
  int ret = 0;
  while (ret == 0 && fgets(line, (int)sizeof line, fd) != NULL) {
    lineNo++;
    if (strchr(line, '\n') == NULL && !feof(fd)) {
      fprintf(stderr, "bhttpd: %s:%d: line too long\n", path, lineNo);
      ret = -1;
      continue;
    }
    line[strcspn(line, "\r\n")] = '\0';

    size_t first = strspn(line, " ");
    if (line[first] == '\0' || line[first] == '#') {
      continue;
    }

    char* sep = strchr(line, '=');
    if (sep == NULL) {
      fprintf(stderr, "bhttpd: %s:%d: missing '='\n", path, lineNo);
      ret = -1;
      continue;
    }
    *sep = '\0';
    char* key = line;
    char* value = sep + 1;

    while (*key == ' ') {
      key++;
    }
    int index = (int)strlen(key) - 1;
    while (index >= 0 && key[index] == ' ') {
      key[index] = '\0';
      index--;
    }
    while (*value == ' ') {
      value++;
    }
    index = (int)strlen(value) - 1;
    while (index >= 0 && value[index] == ' ') {
      value[index] = '\0';
      index--;
    }

    if (*key == '\0' || *value == '\0') {
      fprintf(stderr, "bhttpd: %s:%d: empty key or value\n", path, lineNo);
      ret = -1;
      continue;
    }

    if (strcmp(key, "debug") == 0) {
      if (cfg->debugSet) continue;
      if (strcmp(value, "on") == 0) {
        cfg->debug = 1;
      } else if (strcmp(value, "off") == 0) {
        cfg->debug = 0;
      } else {
        fprintf(stderr, "bhttpd: %s:%d: debug expects on or off\n", path, lineNo);
        ret = -1;
        continue;
      }
      cfg->debugSet = true;
    } else if (strcmp(key, "port") == 0) {
      if (cfg->portSet) continue;
      char* end;
      errno = 0;
      long p = strtol(value, &end, 10);
      if (errno != 0 || *end != '\0' || p < 1 || p > 65535) {
        fprintf(stderr, "bhttpd: %s:%d: Invalid argument\n", path, lineNo);
        ret = -1;
        continue;
      }
      cfg->port = (int)p;
      cfg->portSet = true;
    } else if (strcmp(key, "rootdir") == 0) {
      if (cfg->rootdirSet) continue;
      if (checkPathArg('r', value, cfg->rootdir, sizeof cfg->rootdir) == -1) {
        ret = -1;
        continue;
      }
      cfg->rootdirSet = true;
    } else if (strcmp(key, "logfile") == 0) {
      if (cfg->logfileSet) continue;
      if (checkPathArg('l', value, cfg->logfile, sizeof cfg->logfile) == -1) {
        ret = -1;
        continue;
      }
      cfg->logfileSet = true;
    } else if (strcmp(key, "unixsock") == 0) {
      if (cfg->unixsockSet) continue;
      if (checkPathArg('s', value, cfg->unixsock, sizeof cfg->unixsock) == -1) {
        ret = -1;
        continue;
      }
      cfg->unixsockSet = true;
    } else {
      fprintf(stderr, "bhttpd: %s:%d: unknown key %s\n", path, lineNo, key);
      ret = -1;
    }
  }

  if (ret == 0 && ferror(fd)) {
    fprintf(stderr, "bhttpd: %s: read error\n", path);
    ret = -1;
  }
  fclose(fd);
  return ret;
}
