#include <regex.h>
#include <stdio.h>
#include <string.h>
#include "bhttpd.h"

int isValid(char* request, char* path, size_t path_len, char* method, size_t method_len, int socketFd){
  char* eol = strstr(request, "\r\n");
  if (eol == NULL) {
    return -1;
  }
  *eol = '\0';

  const char* regex = "^(GET|HEAD) (/[^ ]*) HTTP/1\\.[01]$";
  regex_t re;
  int rc = regcomp(&re, regex, REG_EXTENDED);

  if (rc != 0) {
    char msg[128];
    regerror(rc, &re, msg, sizeof msg);
    fprintf(stderr, "bhttpd:Regex: regcomp: %s\n", msg);
    return -1;
  }

  regmatch_t m[3];

  if (regexec(&re, request, 3, m, 0) == 0) {
    snprintf(method, method_len, "%.*s", (int)(m[1].rm_eo - m[1].rm_so),
             request + m[1].rm_so);
    snprintf(path, path_len, "%.*s", (int)(m[2].rm_eo - m[2].rm_so),
             request + m[2].rm_so);
    regfree(&re);
    return 1;
  } else {
    regfree(&re);
    return -1 ;
  }

}
