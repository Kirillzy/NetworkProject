#include "myftp.h"


void handle_client(int connectfd, struct sockaddr_in *clientAddr, int debug) {

    // start while loop here future issue
    char hostName[NI_MAXHOST];
    int hostEntry;
    hostEntry = getnameinfo( (struct sockaddr*)&clientAddr, sizeof(*clientAddr), hostName, sizeof(hostName), NULL, 0, NI_NUMERICSERV);
    if (hostEntry != 0) {
        fprintf(stderr, "Error on hostname: %s\n", gai_strerror(hostEntry));

        int ipError = getnameinfo((struct sockaddr*)clientAddr, sizeof(*clientAddr), hostName, sizeof(hostName), NULL, 0, NI_NUMERICHOST);
        if (ipError != 0) {
            fprintf(stderr, "Error on hostname again: %s\n", gai_strerror(ipError));
            strcpy(hostName, "Unknown IP");
        }
    }

    if (debug) {
        printf("Debug, user is: %s\n", hostName);
        fflush(stdout);
    }

    // Now do my commands in here
    printf("This is the control connection established, user: %s\n", hostName);

}


int server_init(void) {

    int listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0) {
        perror("Error on socket");
        return -1;
    }

    int error;
    error = setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int));
    if (error < 0) {
        perror("Error on setsockopt");
        close(listenfd);
        return -1;
    }

    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(21212);
    servAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    if ( bind( listenfd, (struct sockaddr *) &servAddr, sizeof(servAddr)) < 0) {
        perror("Error on bind");
        close(listenfd);
        return -1;
    }

    error = listen( listenfd, 4); 
    if (error < 0) {
        perror("Error on listen");
        close(listenfd);
        return -1;
    }

    return listenfd;
}

void server(int debug) {

    int listenfd = server_init();
    if (listenfd == -1) { exit(1); }

    if (debug) { 
        printf("Server initilized successfully.\n"); 
        fflush(stdout);
    }

    while(1) {

        int length = sizeof(struct sockaddr_in);
        struct sockaddr_in clientAddr;

        int connectfd = accept(listenfd, (struct sockaddr *) &clientAddr, &length);
        if (connectfd < 0) {
            perror("Error on accept");
            continue;
        }

        int pid = fork();
        if (pid == -1) {
            perror("Error on fork");
            exit(1);

        }
        else if (pid == 0) {

            close(listenfd);

            handle_client(connectfd, &clientAddr, debug);

            close(connectfd);
            exit(0);
        }
        else {

            int error = close(connectfd); 
            if (error < 0) {
                perror("Error");
            }

            int cond;
            while ( (cond = waitpid(-1, NULL, WNOHANG)) > 0 ) { continue; }

            if (cond < 0 && errno != ECHILD) {
                perror("Error on waitpid");
                exit(1);
            }
        }

    }
}


int main(int argc, char const *argv[]){

    printf("I am the server!\n");

    int debug = 0;

    if (argc >= 2 && strcmp("-d", argv[1]) == 0) {
        debug = 1;
    }

    server(debug);


    return 0;
}
