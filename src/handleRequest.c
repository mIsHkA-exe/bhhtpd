#include <stdio.h>
#include <string.h>
#include <sys/socket.h>

int handleRequest(int clientFd){
    char request[1024];
    int requestSize = recv(clientFd, request , sizeof(request)-1, 0);
    if (requestSize == -1){
        fprintf(stderr, "bhttpd: unable to retrieve client message\n");
        return -1;
    }
    request[requestSize] = '\0';
    //AJoute le regex pour vérifier la validité des requêtes
}
