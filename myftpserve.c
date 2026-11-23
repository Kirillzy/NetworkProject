#include "myftp.h"

void run_get(int connectfd, int datafd, char* pathname, int childpid, int debug) {

    // FUTURE WISE I WANNA DO SOME FUNCTION WRAPPING FOR MY WRITING ERROS TO CLIENT AND DEBUG WAY
    int success = write_all(connectfd, "A\n", 2);
    if (success < 0) {
        print_error("Failed to send A acknowledgement for G", errno, 0);
        close(datafd);
        close(connectfd);
        exit(1);
    }

    char* current = pathname;
    char* previous = NULL;

    while (current != NULL) {
        previous = current;
        current = strtok(NULL, "/");
    }

    if (previous == NULL) {
        print_error("For some reason previous has turned NULL so G server protocol no work", 0, 0);
        write_all(connectfd, "EG server protocol has failed\n", 30);
        return;
    }
    char* regular_file = previous;

    if (access(regular_file, R_OK) == -1) {
        print_error("Our file given is not readable", errno, 0);
        write_all(connectfd, "EG server protocol has failed\n", 30);
        return;
    }

    struct stat statbuf;

    int error = lstat(regular_file, &statbuf);
    if (error == -1) {
        print_error("lstat has failed in the G server protocol", errno, 0);
        write_all(connectfd, "EG server protocol has failed\n", 30);
        return;
    } 

    if (S_ISREG(statbuf.st_mode)) {
        if (debug) {
            printf("Child %i: This file is a regular file.\n", childpid);
            fflush(stdout);
        }
    }
    else {
        print_error("file given is not regular in G protocol", 0, 0);
        write_all(connectfd, "EG server protocol has failed\n", 30);

        if (debug) {
            printf("Child %i: This file is NOT a regular file.\n", childpid);
            fflush(stdout);
        }
        return;
    }


    // Now server wise we can defo just do the reading writing loop.






}



void run_ls(int connectfd, int datafd, int childpid, int debug) {

    int success =  write_all(connectfd, "A\n", 2); 
    if (success < 0) {
        print_error("Failed to send A acknowledgement for L", errno, 0);
        close(datafd);
        close(connectfd);
        exit(1);
    }

    int pid = fork();
    if (pid == -1) {
        print_error("fork failed for ls -l", errno, 0);
        close(datafd);
        return;
    }
    else if (pid == 0) {
        if (dup2(datafd, 1) < 0) {
            print_error("dup2 failed in ls child", errno, 0);
            exit(1);
        }
        close(datafd);
        close(connectfd);

        execlp("ls", "ls", "-l", (char *)NULL);
        print_error("execlp ls failed", errno, 0);
        exit(1);
    }
    else {
        close(datafd);

        while (waitpid(pid, NULL, 0) < 0) {
            if (errno == EINTR) { continue; }
            print_error("waitpid failed for ls child", errno, 0);
            break;
        }

        if (debug) {
            printf("Child %i: completed ls -l transfer\n", childpid);
            fflush(stdout);
        }
    }
}



int data_connection (int controlfd, int childpid, int debug) {

    int listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0) {
        print_error("socket initialization has failed for the server", errno, 0);
        write_all(controlfd, "ESocket creation failed\n", 24);
        return -1;
    }

    if (debug) {
        printf("Child %i: socket created with file descriptor %i\n", childpid, listenfd);
        fflush(stdout);
    }

    int error;
    error = setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int));
    if (error < 0) {
        print_error("setsockopt has failed for the server initialization", errno, 0);
        close(listenfd);
        write_all(controlfd, "Esetsockopt failed\n", 19);
        return -1;
    }

    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(0);
    servAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    if ( bind( listenfd, (struct sockaddr *) &servAddr, sizeof(servAddr)) < 0) {
        print_error("data connection binding has failed", errno, 0);
        close(listenfd);
        write_all(controlfd, "EBind failed\n", 13);
        return -1;
    }

    error = listen( listenfd, 1); 
    if (error < 0) {
        print_error("socketfd has failed to listen", errno, 0);
        close(listenfd);
        write_all(controlfd, "EListen failed\n", 15);
        return -1;
    }

    struct sockaddr_in actual_addr;
    socklen_t addr_len = sizeof(actual_addr);
    error = getsockname(listenfd, (struct sockaddr *)&actual_addr, &addr_len);
    if (error < 0) {
        print_error("getsockname failed for data connection", errno, 0);
        close(listenfd);
        write_all(controlfd, "Egetsockname failed\n", 20);
        return -1;
    }

    int port = ntohs(actual_addr.sin_port);

    if (debug) {
        printf("Child %i: data socket listening on ephemeral port %i\n", childpid, port);
        fflush(stdout);
    }


    char port_message[64];
    int message_len = snprintf(port_message, sizeof(port_message), "A%d\n", port);
    if (write_all(controlfd, port_message, message_len) < 0) {
        print_error("Failed to send ephemeral port to client", errno, 0);
        close(listenfd);
        return -1;
    }

    socklen_t length = sizeof(struct sockaddr_in);
    struct sockaddr_in clientAddr;
    int datafd;

    while (1) {
        datafd = accept(listenfd, (struct sockaddr *)&clientAddr, &length);
        if (datafd < 0) {
            if (errno == EINTR) { continue; }
            print_error("Data socket failed to accept client connection", errno, 0);
            close(listenfd);
            return -1;
        }
        break;
    }

    close(listenfd);

    if (debug) {
        printf("Child %i: data connection established on fd %i\n", childpid, datafd);
        fflush(stdout);
    }

    return datafd;
}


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

    int childpid = getpid();

    printf("This is the control connection established, user: %s, child: %i\n", hostName, childpid);
    fflush(stdout);

    int datafd = -1;
    char buf[MAX_LINE];

    while(1) {
        
        int success = read_line(connectfd, buf);

        if (success == -3) {
            printf("Child %i: Client disconnected (EOF).\n", childpid);
            fflush(stdout);
            if (datafd != -1) { close(datafd); }
            close(connectfd);
            exit(0);
        }
        else if (success == -1) {
            print_error("read_line failed on client socket", errno, 0);
            if (datafd != -1) { close(datafd); }
            close(connectfd);
            exit(1);
        }
        else if (success == -2) {
            write_all(connectfd, "ECommand line too long\n", 23);
            continue;
        }
        else if (success == 0) {
            write_all(connectfd, "EEmpty command\n", 15);
            continue;
        }

        // Valid command line in buf: buf[0] ('Q', 'D', 'C', 'L', 'G', 'P')

        // Exit command
        if (buf[0] == 'Q') {
            if (buf[1] != '\0') {
                write_all(connectfd, "EInvalid Q format\n", 18);
                continue;
            }
            success = write_all(connectfd, "A\n", 2);
            if (success == -1) {
                if (debug) {
                    printf("write_all has failed when in Q section...\n");
                    fflush(stdout);
                }
                // I dont believe I would be able to send the error to client since write failed lol
            }
            if (datafd != -1) { close(datafd); }

            printf("Child %i: Quitting...\n", childpid);
            fflush(stdout);

            close(connectfd);
            exit(0);
        }

        else if (buf[0] == 'D') {
            if (buf[1] != '\0') {
                write_all(connectfd, "EInvalid D format\n", 18);
                continue;
            }
            if (datafd != -1) {
                close(datafd);
                datafd = -1;
            }
            datafd = data_connection(connectfd, childpid, debug);
        }

        else if (buf[0] == 'C') {
            if (buf[1] == '\0') {
                write_all(connectfd, "EInvalid C format\n", 18);
                continue;
            }

            int success = chdir(buf + 1);
            if (success == -1) {
                print_error("chdir has failed for the rcd server side", errno, 0);
                if (debug) {
                    printf("Child %i: chdir has failed for the rcd server side", childpid);
                    fflush(stdout);
                }
                char error_message[MAX_LINE];
                int amount_read = snprintf(error_message, sizeof(error_message), "E%s\n", strerror(errno));
                if (amount_read < 0 || amount_read >= (int)sizeof(error_message)) {
                    write_all(connectfd, "EChdir failed\n", 14);
                } else {
                    write_all(connectfd, error_message, amount_read);
                }
                continue;
            }


            if (debug) {
                printf("Child %i: changed directory to %s\n", childpid, buf + 1);
                fflush(stdout);
            }

            write_all(connectfd, "A\n", 2);


        }

        else if (buf[0] == 'L') {
            if (buf[1] != '\0') {
                write_all(connectfd, "EInvalid L format\n", 18);
                continue;
            }

            if (datafd == -1) {
                write_all(connectfd, "ENo data connection established\n", 32);
                continue;
            }

            run_ls(connectfd, datafd, childpid, debug);
            datafd = -1;
        }

        else if (buf[0] == 'G') {
            if (buf[1] == '\0') {
                write_all(connectfd, "EInvalid G format\n", 18);
                continue;
            }

            if (datafd == -1) {
                write_all(connectfd, "ENo data connection established\n", 32);
                continue;
            }

            run_get(connectfd, datafd, buf+1, childpid, debug);


            close(datafd);
            datafd = -1;

        }

        else if (buf[0] == 'P') {
            if (buf[1] == '\0') {
                write_all(connectfd, "EInvalid P format\n", 18);
                continue;
            }

            if (datafd == -1) {
                write_all(connectfd, "ENo data connection established\n", 32);
                continue;
            }


            printf("Reached where we needed for P, TEMPLATE\n");
            fflush(stdout);


            close(datafd);
            datafd = -1;

        }

        else {
            if (debug) {
                printf("Child %i: Unknown command '%c'\n", childpid, buf[0]);
                fflush(stdout);
            }
            write_all(connectfd, "EUnknown command\n", 17);
        }

    }
    close(connectfd);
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
                    printf("Parent: Child %i has been grabbed.\n", cond);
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
