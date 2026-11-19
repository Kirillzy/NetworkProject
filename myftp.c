#include "myftp.h"
#define MAX_LINE 4200   // (4096) + command prefix + '\n' + '\0'
#define DATA_BUF 4096   // 

void print_error(char* msg, int error, int is_gai) {

    if (is_gai == 1) {
        fprintf(stderr, "Custom Error: %s. Real Error (%i): %s\n", msg, error, gai_strerror(error));
    }
    else if (error != 0){
        fprintf(stderr, "Custom Error: %s. Real Error (%i): %s\n", msg, error, strerror(error));
    }
    else {
        fprintf(stderr, "Custom Error: %s.\n", msg);
    }
    fflush(stderr);
}

int read_line(int fd, char* buf) {
    int total_amount_read = 0;
    char ch;

    int amount_read;
    while (total_amount_read < MAX_LINE - 1) {

        amount_read = read(fd, &ch, 1);

        if (amount_read == 0) {
            buf[total_amount_read] = '\0';

            if (total_amount_read == 0) {
                return -3; // Clean EOF
            }
            else {
                print_error("Stream closed midway before encountering newline", 0, 0);
                return -1; // Stream closed midway before '\n'
            }
        }
        else if( amount_read < 0 ) {
            int error = errno;
            if (error == EINTR) { continue; }
            print_error("Read failed", error, 0);
            buf[total_amount_read] = '\0';
            return -1; // real read error
        }

        if (ch == '\n') {
            buf[total_amount_read] = '\0';
            return total_amount_read;
        }

        buf[total_amount_read] = ch;
        total_amount_read++;
    }

    buf[total_amount_read] = '\0';

    while(1) {
        amount_read = read(fd, &ch, 1);
        if (amount_read == 0) { break; }

        if (amount_read < 0) {
            if (errno == EINTR) { continue; }
            break;
        }

        if (ch == '\n') { break; }
    }

    return -2; // Error for the fact we had to drain it.
}



int connect_to_server(const char *address) {

    int socketfd = -1;
    struct addrinfo hints, *actualdata;
    memset(&hints, 0, sizeof(hints));
    int err;

    hints.ai_socktype = SOCK_STREAM;
    hints.ai_family = AF_INET;

    err = getaddrinfo(address, PORT_STR, &hints, &actualdata);
    if (err != 0) {
        print_error("getaddrinfo has failed on Client side", err, 1);
        return -1;
    }

    int tries = 5;
    while (tries > 0) {
        socketfd = socket(actualdata -> ai_family, actualdata -> ai_socktype, 0);
        if (socketfd < 0) {
            print_error("Client couldn't connect to the socket", errno, 0);
            freeaddrinfo(actualdata);
            return -1;
        }

        if (connect(socketfd, actualdata -> ai_addr, actualdata -> ai_addrlen) == 0) {
            break;
        }

        print_error("Client couldn't connect to server", errno, 0);
        close(socketfd);
        socketfd = -1;
        tries--;

        if (tries > 0) {
            sleep(1);
        }
    }

    freeaddrinfo(actualdata);

    return socketfd;
}





void client(const char* address, int debug) {

    char input[MAX_LINE];

    int socketfd = connect_to_server(address);
    if (socketfd == -1) {
        exit(1);
    }

    if (debug) { 
        printf("Connected to server.\n"); 
        fflush(stdout);
    }

    // Client stuff here

    printf("Will deal with client commands in issue 5\n");
    fflush(stdout);

    while (1) {
        printf("myftp> "); 
        fflush(stdout);

        int status = read_line(0, input);
        if (status == -3) {
            // Ctrl+D (EOF): send "Q\n", wait for "A\n", close socket, exit(0)
            close(socketfd);
            exit(1);
        } 
        else if (status == -2) {
            print_error("Input exceeded maximum line length", 0, 0);
            continue; // Reprompt user
        } 
        else if (status < 0) {
            close(socketfd);
            exit(1);
        } 
        else if (status == 0) {
            continue;
        }

        if (debug) {
            printf("Line has gotten parsed properly here.\n");
            fflush(stdout);
        }
        break;
    }



    close(socketfd);
}


int main(int argc, char const *argv[]){
    
    signal(SIGPIPE, SIG_IGN);

    if (argc < 2) {
        print_error("The amount of arguements given was less then 2", 0, 0);
        return 1;
    }

    if (strcmp(argv[1], "-d") == 0) {
        if (argc != 3) {
            print_error("Invalid arguments with -d flag", 0, 0);
            print_error("Usage: ./myftp -d <server_address>", 0, 0);
            return 1;
        }

        client(argv[2], 1);
    }
    else {
        if (argc != 2) {
            print_error("Too many arguments given", 0, 0);
            print_error("Usage: ./myftp <server_address>", 0, 0);
            return 1;
        }

        client(argv[1], 0);
    }

    return 0;
}
