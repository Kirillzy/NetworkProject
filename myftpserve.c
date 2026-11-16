#include "myftp.h"


/*
    Make a socket using socket()
    Bind the socket to a port number using bind() to give it an “address” on the net
    Call listen() to establish our process as a server.
        -However, listen() does not actually listen
    Wait for a completed connection to be established with accept()
    When a connection is accepted, use fork() to create a child process
    The parent closes child’s socket and loops back to accept() another connection
    The child process services the client connection and eventually exits.
    At some point the parent should use waitpid() to prevent “zombie” processes from accumulating
*/

void server(void) {

    // Make a socket
    int listenfd;
    listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0) {
        perror("Error");
        exit(1);
    }
    int error;
 
    // This allows the socket to get reused instantly.
    error = setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int));
    if (error < 0) {
        perror("Error");
        close(listenfd);
        exit(1);
    }

    // Bind the socket to a port
    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr)); // garbage mem taken away
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(49999);
    servAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    if ( bind( listenfd, (struct sockaddr *) &servAddr, sizeof(servAddr)) < 0) {
        perror("Error");
        close(listenfd);
        exit(1);
    }

    // Listen and Accept connections
    error = listen( listenfd, 1); // now properly in open door mode analogy
    if (error < 0) {
        perror("Error");
        close(listenfd);
        exit(1);
    }
    int connectfd;
    int length = sizeof(struct sockaddr_in);
    struct sockaddr_in clientAddr;

    int counter = 1;

    while(1) {
        connectfd = accept(listenfd, (struct sockaddr *) &clientAddr, &length);
        if (connectfd < 0) {
            perror("Error");
            close(listenfd);
            exit(1);
        }

        char hostName[NI_MAXHOST];
        int hostEntry;
        hostEntry = getnameinfo( (struct sockaddr*)&clientAddr, sizeof(clientAddr), hostName, sizeof(hostName), NULL, 0, NI_NUMERICSERV);
        if (hostEntry != 0) {
            fprintf(stderr, "Error: %s\n", gai_strerror(hostEntry));
            exit(1);
        }

        printf("%s %i\n", hostName, counter);
        fflush(stdout);

        counter++;

        int pid = fork();
        if (pid == -1) {
            perror("Error");
            exit(1);

        }
        else if (pid == 0) { // Child process

            // Now service the client
            close(listenfd);

            // Now try to make the server do stuff.

            time_t curTime;
            time(&curTime);

            char date[20]; // date + \n + null terminator (\0)

            snprintf(date, sizeof(date), "%.18s\n", ctime(&curTime));
            int n = write(connectfd, date, 19);
            fflush(stdout);

            if (n < 0) {
                perror("Error");
                exit(1);
            }

            close(connectfd);
            exit(0);
        }
        else {
            // closing connection to get a new one since child has it
            error = close(connectfd); 
            if (error < 0) {
                perror("Error");
            }

            // Cleaning up children every chance we got.
            int cond;
            while ( (cond = waitpid(-1, NULL, WNOHANG)) > 0 ) { continue; }

            if (cond < 0) {
                perror("Error");
                exit(1);
            }
        }

    }
}


int main(int argc, char const *argv[]){

    printf("I am the server!");

    /*
    if (argc < 2) {
        fprintf(stderr, "Error: The amount of arguements given was less then 2.");
        return 1;
    }

    if (strcmp("server", argv[1]) == 0) {
        server();
    }
    else {
        fprintf(stderr, "Error: Arguements given are incorrect. Needed 'client <address>' or 'server'");
        return 1;
    }
    */


    return 0;
}
