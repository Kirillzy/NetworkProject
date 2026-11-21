#include "myftp.h"
#define MAX_LINE 4200   // (4096) + command prefix + '\n' + '\0'
#define DATA_BUF 4096   // 

void exit_cmd(int socketfd) {

    printf("We are closing fd %i and in the future communicate to server. TEMPLATE FOR NOW!!\n");
    fflush(stdout);

}



int connect_to_server(const char *port, const char* address, int debug) {

    int socketfd = -1;
    struct addrinfo hints, *actualdata;
    memset(&hints, 0, sizeof(hints));
    int err;

    hints.ai_socktype = SOCK_STREAM;
    hints.ai_family = AF_INET;

    err = getaddrinfo(address, port, &hints, &actualdata);
    if (err != 0) {
        print_error("getaddrinfo has failed on Client side", err, 1);
        return -1;
    }

    if (debug) {
        printf("getaddrinfo has properly been set up.\n");
        fflush(stdout);
    } 

    int tries = 5;
    while (tries > 0) {
        socketfd = socket(actualdata -> ai_family, actualdata -> ai_socktype, 0);
        if (socketfd < 0) {
            print_error("Client couldn't connect to the socket", errno, 0);
            freeaddrinfo(actualdata);
            return -1;
        }

        if (debug) {
            printf("Socket created to file descriptor %i\n", socketfd);
            fflush(stdout);
        }

        if (connect(socketfd, actualdata -> ai_addr, actualdata -> ai_addrlen) == 0) {
            
            if (debug) {
                printf("Connect has succeeded.\n");
                fflush(stdout);
            }

            break;
        }

        print_error("Client couldn't connect to server", errno, 0);
        close(socketfd);
        socketfd = -1;
        tries--;

        if (debug) {
            printf("Connect has failed, retrying...\n");
            fflush(stdout);
        }

        if (tries > 0) {
            sleep(1);
        }
    }

    freeaddrinfo(actualdata);

    return socketfd;
}





void client(const char* port, const char* address, int debug) {

    if (debug) {
        printf("Debug output has been enabled\n");
        fflush(stdout);
    }

    char input[MAX_LINE];

    int socketfd = connect_to_server(port, address, debug);
    if (socketfd == -1) {
        exit(1);
    }

    if (debug) { 
        printf("Client has connected to server.\n"); 
        fflush(stdout);
    }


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
            printf("Input from user has gotten read properly.\n");
            fflush(stdout);
        }
        break; // remove when we add stuff more bottom

        char* cmd = strtok(input, " \t\r\n\v\f");
        if (cmd == NULL) {
            if (debug) {
                printf("Only spaces were provided, reprompting user...\n");
                fflush(stdout);
            }
            continue;
        }

        char *arg1 = strtok(NULL, " \t\r\n\v\f");
        char *arg2 = strtok(NULL, " \t\r\n\v\f");

        // handling the commands here

        if (strcmp(cmd, "exit") == 0) {
            if (arg1 != NULL) {
                print_error("exit takes in no arguments", 0, 0);
                continue;
            }

            exit_cmd(socketfd);
            close(socketfd);
            exit(0);
        }

        else if (strcmp(cmd, "cd") == 0) {
            if (arg1 == NULL) {
                print_error("Pathname was not given to cd", 0, 0);
                continue;
            }
            else if (arg2 != NULL) {
                print_error("Too many arguments were given to cd, needs 1 arg", 0, 0);
                continue;
            }
            printf("TEMPLATE, WILL PUT IN COMMAND LATER, PROPERLY REACHED CD <PATHNAME>.\n");
            fflush(stdout);
        }

        else if (strcmp(cmd, "rcd") == 0) {
            if (arg1 == NULL) {
                print_error("Pathname was not given to rcd", 0, 0);
                continue;
            }
            else if (arg2 != NULL) {
                print_error("Too many arguments were given to rcd, needs 1 arg", 0, 0);
                continue;
            }
            printf("TEMPLATE, WILL PUT IN COMMAND LATER, PROPERLY REACHED RCD <PATHNAME>.\n");
            fflush(stdout);
        }

        else if (strcmp(cmd, "ls") == 0) {
            if (arg1 != NULL) {
                print_error("Expected no args, but args were given to ls", 0, 0);
                continue;
            }
            printf("TEMPLATE, WILL PUT IN COMMAND LATER, PROPERLY REACHED LS.\n");
            fflush(stdout);
        }

        else if (strcmp(cmd, "rls") == 0) {
            if (arg1 != NULL) {
                print_error("Expected no args, but args were given to rls", 0, 0);
                continue;
            }
            printf("TEMPLATE, WILL PUT IN COMMAND LATER, PROPERLY REACHED RLS.\n");
            fflush(stdout);
        }

        else if (strcmp(cmd, "get") == 0) {
            if (arg1 == NULL) {
                print_error("Pathname was not given to get", 0, 0);
                continue;
            }
            else if (arg2 != NULL) {
                print_error("Too many arguments were given to get, needs 1 arg", 0, 0);
                continue;
            }
            printf("TEMPLATE, WILL PUT IN COMMAND LATER, PROPERLY REACHED GET <PATHNAME>.\n");
            fflush(stdout);

        }

        else if (strcmp(cmd, "show") == 0) {
            if (arg1 == NULL) {
                print_error("Pathname was not given to show", 0, 0);
                continue;
            }
            else if (arg2 != NULL) {
                print_error("Too many arguments were given to show, needs 1 arg", 0, 0);
                continue;
            }
            printf("TEMPLATE, WILL PUT IN COMMAND LATER, PROPERLY REACHED SHOW <PATHNAME>.\n");
            fflush(stdout);

        }

        else if (strcmp(cmd, "put") == 0) {
            if (arg1 == NULL) {
                print_error("Pathname was not given to put", 0, 0);
                continue;
            }
            else if (arg2 != NULL) {
                print_error("Too many arguments were given to put, needs 1 arg", 0, 0);
                continue;
            }
            printf("TEMPLATE, WILL PUT IN COMMAND LATER, PROPERLY REACHED PUT <PATHNAME>.\n");
            fflush(stdout);

        }

        else {
            print_error("No valid commands given", 0, 0);
        }
    }
 
    close(socketfd);
}


int main(int argc, char const *argv[]){
    
    signal(SIGPIPE, SIG_IGN);

    if (argc < 3) { 
        fprintf(stderr, "Usage: ./myftp [-d] <port> <hostname | IP address>\n");
        fflush(stdout);
        return 1;
    }

    if (argc == 4 && strcmp(argv[1], "-d") == 0) {
        client(argv[2], argv[3], 1);
    }
    else if (argc == 3 && strcmp(argv[1], "-d") != 0) {
        client(argv[1], argv[2], 0);
    }
    else {
        print_error("Too many arguments given", 0, 0);
        fprintf(stderr, "Usage: ./myftp [-d] <port> <hostname | IP address>\n");
        fflush(stdout);
        return 1;
    }

    return 0;
}
