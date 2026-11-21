#include <errno.h>
#include <pwd.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
int checkPathArg(int opt, char* optarg, char* finalPath) {
  char tmpPath[1024];
  if (optarg[0] == '~' && optarg[1] == '/') {
    struct passwd* pw = getpwuid(getuid());
    strcpy(tmpPath, pw->pw_dir);
    strcat(tmpPath, optarg + 1);
  } else if (optarg[0] == '~' && optarg[1] != '/') {
    fprintf(stderr, "bhttpd: Cannot resolve path: %s\n", optarg);
    return -1;
  } else {
    strcpy(tmpPath, optarg);
  }
  struct stat tmpPathStat;
  if (stat(tmpPath, &tmpPathStat) == -1) {
    strerror(errno);
    fprintf(stderr, "bhttpd: no such file or directory: %s\n", tmpPath);
    return -1;
  }

  const bool isReg = opt != 'r';
  const char* ext;
  char *message;
  mode_t mask;
  size_t pathlen = strlen(tmpPath);
  bool type;
  if (isReg) {
    switch (opt) {
      case 'c':
        ext = ".conf";
        mask = S_IRUSR;
        type = S_ISREG(tmpPathStat.st_mode);
        message = "socket configuration";
        break;
      case 's':
        ext = ".sock";
        mask = S_IWUSR;
        type = S_ISSOCK(tmpPathStat.st_mode);
        message = "unix socket configuration";
        break;
      case 'l':
        ext = ".txt";
        mask = S_IWUSR;
        type = S_ISREG(tmpPathStat.st_mode);
        message = "logging server actions";
        break;
      default:
        return -1;
    }
    if (type) {
      size_t extlen = strlen(ext);
      if (pathlen <= extlen || strcmp(tmpPath + pathlen - extlen, ext) != 0) {
        fprintf(stderr,
                "bhttpd: Wrong extension or path too short, expecting %s "
                "extension\n",
                ext);
        return -1;
      }

      if ((tmpPathStat.st_mode & mask) == 0) {
        fprintf(stderr, "bhttpd: no permission grants\n");
        return -1;
      }
      printf("bhttpd: using %s for %s\n", tmpPath, message);
      strcat(finalPath, tmpPath);
      return 1;
    }
    fprintf(stderr, "bhttpd: Wrong extension , expecting %s file\n", ext);
    return -1;
  }
  if (S_ISDIR(tmpPathStat.st_mode)) {
    if ((tmpPathStat.st_mode & S_IXUSR) == 0) {
      fprintf(stderr, "bhttpd: no permission grants: %s\n", tmpPath);
      return -1;
    }
    printf("bhttpd: using %s for incoming request\n", tmpPath);
    strcat(finalPath, tmpPath);
    return 1;
  }
  fprintf(stderr, "bhttpd: unable to resolve path, expecting a dir: %s\n", tmpPath);
  return -1;
}
