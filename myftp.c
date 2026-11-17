#include "myftp.h"


int connect_to_server(const char *address) {

    int socketfd = -1;
    struct addrinfo hints, *actualdata;
    memset(&hints, 0, sizeof(hints));
    int err;

    hints.ai_socktype = SOCK_STREAM;
    hints.ai_family = AF_INET;

    err = getaddrinfo(address, "21212", &hints, &actualdata);
    if (err != 0) {
        fprintf(stderr, "Error: %s\n", gai_strerror(err));
        return -1;
    }

    socketfd = socket(actualdata -> ai_family, actualdata -> ai_socktype, 0);
    if (socketfd < 0) {
        perror("Error");
        freeaddrinfo(actualdata);
        return -1;
    }

    // Should I handle a blocking case for if they put in a fake address...
    err = connect(socketfd, actualdata -> ai_addr, actualdata -> ai_addrlen);
    if (err < 0) {
        perror("Error");
        close(socketfd);
        freeaddrinfo(actualdata);
        return -1;
    }

    freeaddrinfo(actualdata);

    return socketfd;
}





void client(const char* address, int debug) {

    int socketfd = connect_to_server(address);
    if (socketfd == -1) {
        exit(1);
    }

    if (debug) { printf("Connected to server.\n"); }

    // Client stuff here

    printf("Will deal with client commands in issue 5\n");



    close(socketfd);
}


int main(int argc, char const *argv[]){

    if (argc < 2) {
        fprintf(stderr, "Error: The amount of arguements given was less then 2.");
        return 1;
    }

    if (strcmp(argv[1], "-d") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: Missing server address after -d flag.\n");
            fprintf(stderr, "Usage: ./myftp.c -d <server_address>\n");
            return 1;
        }
        client(argv[2], 1);
    }
    else {
        client(argv[1], 0);
    }

    return 0;
}
