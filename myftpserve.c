#include "myftp.h"


void handle_client(int connectfd, struct sockaddr_in *clientAddr, int debug) {

    // start while loop here future issue
    char hostName[NI_MAXHOST];
    int hostEntry;
    hostEntry = getnameinfo( (struct sockaddr*)clientAddr, sizeof(*clientAddr), hostName, sizeof(hostName), NULL, 0, NI_NUMERICSERV);
    if (hostEntry != 0) {
        print_error("getnameinfo has failed for getting hostname", hostEntry, 1);
        strcpy(hostName, inet_ntoa(clientAddr->sin_addr));
    }

    if (debug) {
        printf("Debug, user is: %s\n", hostName);
        fflush(stdout);
    }

    // Now do my commands in here


    printf("This is the control connection established, user: %s\n", hostName);
    fflush(stdout);

    sleep(5);
    printf("Going away now bye bye...\n");
    fflush(stdout);
    exit(0);

}


int server_init(int debug) {

    int listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0) {
        print_error("socket initialization has failed for the server", errno, 0);
        return -1;
    }

    if (debug) {
        printf("Parent: socket created with file descriptor %i\n", listenfd);
        fflush(stdout);
    }

    int error;
    error = setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int));
    if (error < 0) {
        print_error("setsockopt has failed for the server initialization", errno, 0);
        close(listenfd);
        return -1;
    }

    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(PORT);
    servAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    if ( bind( listenfd, (struct sockaddr *) &servAddr, sizeof(servAddr)) < 0) {
        print_error("Server binding has failed", errno, 0);
        close(listenfd);
        return -1;
    }

    if (debug) {
        printf("Parent: socket bound to port %i\n", PORT);
        fflush(stdout);
    }

    error = listen( listenfd, QUEUE); 
    if (error < 0) {
        print_error("socketfd has failed to listen", errno, 0);
        close(listenfd);
        return -1;
    }

    if (debug) {
        printf("Parent: listening with connection queue of %i\n", QUEUE);
        fflush(stdout);
    }


    return listenfd;
}

void server(int debug) {

    int listenfd = server_init(debug);
    if (listenfd == -1) { exit(1); }

    if (debug) { 
        printf("Parent: Server initilized successfully.\n"); 
        fflush(stdout);
    }

    while(1) {

        socklen_t length = sizeof(struct sockaddr_in);
        struct sockaddr_in clientAddr;

        int connectfd = accept(listenfd, (struct sockaddr *) &clientAddr, &length);
        if (connectfd < 0) {
            int error = errno;
            if (error == EINTR) { continue; }
            print_error("server has failed to accept connection to client", error, 0);
            continue;
        }

        if (debug) {
            printf("Parent: accepted client connection with file descriptor %i\n", connectfd);
            fflush(stdout);
        }

        int pid = fork();
        if (pid == -1) {
            print_error("fork has failed, dropping client", errno, 0);
            close(connectfd);
            continue;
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
                print_error("closing the connectfd has failed", errno, 0);
            }

            int cond;
            while ( (cond = waitpid(-1, NULL, WNOHANG)) > 0 ) { 

                if (debug) {
                    printf("Parent: Child %i has been grabbed.\n", pid);
                    fflush(stdout);
                }

                continue; 
            }

            if (cond < 0 && errno != ECHILD) {
                print_error("waitpid has failed to properly work", errno, 0);
                exit(1);
            }
        }

    }
}


int main(int argc, char const *argv[]){

    signal(SIGPIPE, SIG_IGN);

    printf("I am the server!\n");

    int debug = 0;

    if (argc == 2 && strcmp("-d", argv[1]) == 0) {
        debug = 1;
    } else if (argc != 1) {
        fprintf(stderr, "Usage: %s [-d]\n", argv[0]);
        return 1;
    }

    server(debug);


    return 0;
}
