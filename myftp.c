#include "myftp.h"


void client(const char* address) {

    int socketfd;
    struct addrinfo hints, *actualdata;
    memset(&hints, 0, sizeof(hints)); // takes away garbage memory
    int err;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_family = AF_INET;
    
    err = getaddrinfo(address, "49999", &hints, &actualdata);
    if (err != 0) {
        fprintf(stderr, "Error: %s\n", gai_strerror(err));
        exit(1);
    }
 
    socketfd = socket(actualdata -> ai_family, actualdata -> ai_socktype, 0);
    if (socketfd < 0) {
        perror("Error");
        freeaddrinfo(actualdata);
        exit(1);
    }

    err = connect(socketfd, actualdata -> ai_addr, actualdata -> ai_addrlen);
    if (err < 0) {
        perror("Error");
        close(socketfd);
        freeaddrinfo(actualdata);
        exit(1);
    }

    // After connection done we print out the date we've gotten?

    char date[20]; // 18 from server + \n + null terminator (\0)
    memset(date, 0, sizeof(date)); // cleaning up since seems like its hella important here

    int amountRead;
    while ((amountRead = read(socketfd, date, sizeof(date))) != 0) {
        if (amountRead < 0) {
            perror("Error");
            exit(1);
        }
        else {
            write(1, date, amountRead);
        }
    }

    close(socketfd);
    freeaddrinfo(actualdata);
}


int main(int argc, char const *argv[]){

    printf("I work on client");
    /*
    if (argc < 2) {
        fprintf(stderr, "Error: The amount of arguements given was less then 2.");
        return 1;
    }

    if (strcmp("client", argv[1]) == 0 && argc == 3) {
        client(argv[2]);
    }
    else {
        fprintf(stderr, "Error: Arguements given are incorrect. Needed 'client <address>'");
        return 1;
    }
    */


    return 0;
}
