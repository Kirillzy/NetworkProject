#include "myftp.h"

void send_error(int connectfd, const char* msg, int errnum) {
    char buf[MAX_LINE];
    int len;

    if (errnum != 0) {
        len = snprintf(buf, sizeof(buf), "ECustom Error: %s. Real Error (%i): %s.\n", msg, errnum, strerror(errnum));
    } else {
        len = snprintf(buf, sizeof(buf), "ECustom Error: %s.\n", msg);
    }

    if (len < 0 || len >= (int)sizeof(buf)) {
        write_all(connectfd, "EServer error happened but buffer overflowed error message.\n", 60);
        return;
    }

    write_all(connectfd, buf, len);
}

void run_put(int connectfd, int datafd, char* pathname, int childpid) {


    char path_copy[MAX_LINE];
    snprintf(path_copy, sizeof(path_copy), "%s", pathname);

    char* local_filename = NULL;
    char* token = strtok(path_copy, "/");
    while (token != NULL) {
        local_filename = token;
        token = strtok(NULL, "/");
    }

    if (local_filename == NULL) {
        print_error("Invalid pathname in the P protocol", 0, 0);
        send_error(connectfd, "Invalid pathname occured in the P protocol", 0);
        return;
    }


    int filefd = open(local_filename, O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (filefd < 0) {
        int errnum = errno;
        print_error("open has failed for filefd when using the P protocol", errnum, 0);
        send_error(connectfd, "open has failed for filefd in P protocol", errnum);
        return;
    }

    printf("Child %i: Reading file %s from client.\n", childpid, local_filename);
    fflush(stdout);

    int success = write_all(connectfd, "A\n", 2);
    if (success < 0) {
        print_error("Failed to send A acknowledgement for P", errno, 0);
        close(filefd);
        close(datafd);
        close(connectfd);
        exit(1);
    }


    char file_buf[DATA_BUF];
    int amount_read;
    while (( amount_read = read(datafd, file_buf, sizeof(file_buf) )) > 0) {

        int success = write_all(filefd, file_buf, amount_read);
        if ( success < 0 ) {
            print_error("write_all failed on filefd during the P protocol", errno, 0);
            break;
        }
    }


    if (amount_read < 0) {
        print_error("read failed on local file during the P protocol", errno, 0);
    }


    printf("Child %i: Finished transferring %s from client.\n", childpid, local_filename);
    fflush(stdout);

    close(filefd);
}


void run_get(int connectfd, int datafd, char* pathname, int childpid, int debug) {

    struct stat statbuf;

    int error = lstat(pathname, &statbuf);
    if (error == -1) {
        int errnum = errno;
        print_error("lstat has failed in the G server protocol", errnum, 0);
        send_error(connectfd, "lstat has failed for requested file in G protocol", errnum);
        return;
    } 

    if ( !S_ISREG(statbuf.st_mode) )  {
        print_error("file given is not regular in G protocol", 0, 0);
        send_error(connectfd, "G server protocol has failed, requested path is not regular", 0);

        if (debug) {
            printf("Child %i: This file is NOT a regular file.\n", childpid);
            fflush(stdout);
        }
        return;
    }

    if (debug) {
        printf("Child %i: This file is a regular file.\n", childpid);
        fflush(stdout);
    }

    int filefd = open(pathname, O_RDONLY);
    if (filefd < 0) {
        int errnum = errno;
        print_error("open has failed in G protocol", errnum, 0);
        send_error(connectfd, "Failed to open requested file in G protocol", errnum);
        return;
    }

    printf("Child %i: Writing file %s to client.\n", childpid, pathname);
    fflush(stdout);

    int success = write_all(connectfd, "A\n", 2);
    if (success < 0) {
        print_error("Failed to send A acknowledgement for G", errno, 0);
        close(connectfd);
        exit(1);
    }

    char file_buf[DATA_BUF];
    int amount_read;
    while (( amount_read = read(filefd, file_buf, sizeof(file_buf) )) > 0) {

        int success = write_all(datafd, file_buf, amount_read);
        if ( success < 0 ) {
            print_error("write_all failed on datafd during G", errno, 0);
            break;
        }
    }

    if (amount_read < 0) {
        print_error("read failed on local file during G", errno, 0);
    }


    printf("Child %i: Finished transferring %s to client.\n", childpid, pathname);
    fflush(stdout);

    close(filefd);
}



void run_ls(int connectfd, int datafd, int childpid) {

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
        while (waitpid(pid, NULL, 0) < 0) {
            if (errno == EINTR) { continue; }
            print_error("waitpid failed for ls child", errno, 0);
            break;
        }

        printf("Child %i: completed ls -l transfer\n", childpid);
        fflush(stdout);
    }
}



int data_connection(int controlfd, int childpid, int debug) {

    int listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0) {
        int errnum = errno;
        print_error("socket initialization has failed for the server", errnum, 0);
        send_error(controlfd, "Socket creation failed in protocol D", errnum);
        return -1;
    }

    if (debug) {
        printf("Child %i: socket created with file descriptor %i\n", childpid, listenfd);
        fflush(stdout);
    }

    int error;
    error = setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int));
    if (error < 0) {
        int errnum = errno;
        print_error("setsockopt has failed for the server initialization", errnum, 0);
        close(listenfd);
        send_error(controlfd, "setsockopt failed in protocol D", errnum);
        return -1;
    }

    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(0);
    servAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    error = bind(listenfd, (struct sockaddr *) &servAddr, sizeof(servAddr));
    if ( error < 0) {
        int errnum = errno;
        print_error("data connection binding has failed", errnum, 0);
        close(listenfd);
        send_error(controlfd, "bind failed in protocol D", errnum);
        return -1;
    }

    error = listen(listenfd, 1); 
    if (error < 0) {
        int errnum = errno;
        print_error("socketfd has failed to listen", errnum, 0);
        close(listenfd);
        send_error(controlfd, "listen failed in protocol D", errnum);
        return -1;
    }

    struct sockaddr_in actual_addr;
    socklen_t addr_len = sizeof(actual_addr);
    error = getsockname(listenfd, (struct sockaddr *)&actual_addr, &addr_len);
    if (error < 0) {
        int errnum = errno;
        print_error("getsockname failed for data connection", errnum, 0);
        close(listenfd);
        send_error(controlfd, "getsockname failed in protocol D", errnum);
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
            int errnum = errno;
            if (errnum == EINTR) { continue; }
            print_error("Data socket failed to accept client connection", errnum, 0);
            close(listenfd);
            send_error(controlfd, "Data socket failed to accept client connection for D protocol", errnum);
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
            send_error(connectfd, "Command line too long, overflow", 0);
            continue;
        }
        else if (success == 0) {
            send_error(connectfd, "Empty command given", 0);
            continue;
        }

        if (buf[0] == 'Q') {
            if (buf[1] != '\0') {
                send_error(connectfd, "Invalid Q format", 0);
                continue;
            }
            success = write_all(connectfd, "A\n", 2);
            if (success == -1) {
                if (debug) {
                    printf("write_all has failed when in Q section...\n");
                    fflush(stdout);
                }

            }
            if (datafd != -1) { 
                send_error(connectfd, "Data connection shouldn't be established before using Q protocol", 0);
                close(datafd); 
                datafd = -1;
            }

            printf("Child %i: Quitting...\n", childpid);
            fflush(stdout);

            close(connectfd);
            exit(0);
        }

        else if (buf[0] == 'D') {
            if (buf[1] != '\0') {
                send_error(connectfd, "Invalid D format", 0);
                continue;
            }
            if (datafd != -1) {
                send_error(connectfd, "Data connection shouldn't be established before using D protocol", 0);
                close(datafd);
                datafd = -1;
            }
            datafd = data_connection(connectfd, childpid, debug);
        }

        else if (buf[0] == 'C') {
            if (buf[1] == '\0') {
                send_error(connectfd, "Invalid C format", 0);
                continue;
            }

            if (datafd != -1) {
                // error out
                send_error(connectfd, "Data connection shouldn't be established before using C protocol", 0);
                close(datafd);
                datafd = -1;
            }

            success = chdir(buf + 1);
            if (success == -1) {
                int error = errno;
                print_error("chdir has failed for the rcd server side", error, 0);
                if (debug) {
                    printf("Child %i: chdir has failed for the rcd server side", childpid);
                    fflush(stdout);
                }
                send_error(connectfd, "chdir has failed to word for the C/chdir protocol", error);

                continue;
            }

            printf("Child %i: changed directory to %s\n", childpid, buf + 1);
            fflush(stdout);

            write_all(connectfd, "A\n", 2);
        }

        else if (buf[0] == 'L') {
            if (buf[1] != '\0') {
                send_error(connectfd, "Invalid L format", 0);
                continue;
            }

            if (datafd == -1) {
                send_error(connectfd, "No data connection established before using protocol L", 0);
                continue;
            }

            run_ls(connectfd, datafd, childpid);

            close(datafd);
            datafd = -1;
        }

        else if (buf[0] == 'G') {
            if (buf[1] == '\0') {
                send_error(connectfd, "Invalid G format", 0);
                continue;
            }

            if (datafd == -1) {
                send_error(connectfd, "No data connection established before using protocol G", 0);
                continue;
            }

            run_get(connectfd, datafd, buf+1, childpid, debug);

            close(datafd);
            datafd = -1;

        }

        else if (buf[0] == 'P') {
            if (buf[1] == '\0') {
                send_error(connectfd, "Invalid P format", 0);
                continue;
            }

            if (datafd == -1) {
                send_error(connectfd, "No data connection established before using protocol P", 0);
                continue;
            }

            run_put(connectfd, datafd, buf+1, childpid);

            close(datafd);
            datafd = -1;

        }

        else {
            if (debug) {
                printf("Child %i: Unknown command '%c'\n", childpid, buf[0]);
                fflush(stdout);
            }
            send_error(connectfd, "Unknown command given in protocol letters section", 0);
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
        print_error("server binding has failed", errno, 0);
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
        printf("Parent: server initilized successfully.\n"); 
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
