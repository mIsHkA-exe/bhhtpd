#include <stdio.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <string.h>

#include "bhttpd.h"

int createSocket(int port){
    int mainFd = socket(AF_INET, SOCK_STREAM, 0);
    if (mainFd == -1){
        fprintf(stderr, "bhttpd: unable to create network socket\n");
        return -1 ;
    }

    struct sockaddr_in main_sockaddr;
    memset(&main_sockaddr, 0 , sizeof(main_sockaddr));
    main_sockaddr.sin_family = AF_INET ;
    main_sockaddr.sin_port = htons(port) ;
    main_sockaddr.sin_addr.s_addr = htonl(INADDR_ANY);

    int yes = 1 ;
    if (setsockopt(mainFd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1) {
    perror("setsockopt");
    return -1 ;
}
    int bindState = bind(mainFd , (struct sockaddr *)&main_sockaddr , sizeof(struct sockaddr_in));
    if (bindState == -1){
        fprintf(stderr, "bhttpd: unable to setup the socket , check port availability\n");
        return -1;
    }
    return mainFd;
}
