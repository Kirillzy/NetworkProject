#include "myftp.h"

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


int read_server_reply(int socketfd, char* reply, int debug) {
    int success = read_line(socketfd, reply);
    if (success <= 0) {
        print_error("Lost connection to server", 0, 0);
        close(socketfd);
        exit(1);
    }

    if (debug) {
        printf("Server reply: %s\n", reply);
        fflush(stdout);
    }

    if (reply[0] == 'E') {
        fprintf(stderr, "Error from server: %s\n", reply + 1);
        return -1;
    }
    else if (reply[0] != 'A') {
        fprintf(stderr, "Unexpected response from server: %s\n", reply);

        if (debug) {
            printf("Exiting due to unexpected reply...\n");
            fflush(stdout);
        }

        close(socketfd);
        exit(1);
    }

    return 0;
}

void exit_cmd(int socketfd, int debug) {

    int success = write_all(socketfd, "Q\n", 2);
    if (success == -1) {
        print_error("Failed to send Q command to server", errno, 0);
        close(socketfd);
        exit(1);
    }

    char buf[DATA_BUF];
    success = read_line(socketfd, buf);
    if (success <= 0) {
        print_error("Lost connection to server during exit", 0, 0);

        if (debug) {
            printf("read_line has failed in exit_cmd, exiting...\n");
            fflush(stdout);
        }

        close(socketfd);
        exit(1);
    }

    if (buf[0] == 'E') {
        fprintf(stderr, "Error from server: %s\n", buf + 1);
        close(socketfd);
        exit(1);
    }
    else if (buf[0] != 'A') {
        fprintf(stderr, "Unexpected server response: %s\n", buf);
        close(socketfd);
        exit(1);
    }

    if (debug) {
        printf("Server has acknowledged quit.\n");
        fflush(stdout);
    }

    close(socketfd);

    printf("Exiting out...\n");
    fflush(stdout);

    exit(0);
}


int setup_data_connection(int socketfd, const char* address, int debug) {

    int error = write_all(socketfd, "D\n", 2); 
    if (error == -1) {
        print_error("Failed to send D command to server", errno, 0);
        close(socketfd);
        exit(1);
    }

    char reply[MAX_LINE];

    error = read_server_reply(socketfd, reply, debug);
    if (error == -1) {
        return -1;
    }

    char* port_string = reply + 1;
    if (port_string[0] == '\0') {
        print_error("Server sent empty port for data connection", 0, 0);
        return -1;
    }

    int datafd = connect_to_server(port_string, address, debug);
    if (datafd < 0) {
        fprintf(stderr, "Failed to establish data connection on port %s\n", port_string);
        return -1;
    }

    if (debug) {
        printf("Have successfully passed in the D command and have connected to the port %s\n", port_string);
        fflush(stdout);
    }

    return datafd;
}

int send_server(int socketfd, const char* pathname, char protocol) {

    char send[MAX_LINE];

    int amount_wrote = snprintf(send, sizeof(send), "%c%s\n", protocol, pathname);
    if (amount_wrote < 0) {
        print_error("snprintf has failed in send_server", errno, 0);
        return -1;
    }
    else if (amount_wrote >= (int)sizeof(send)) {
        print_error("Command exceeds buffer size in send_server", 0, 0);
        return -1;
    }

    int success = write_all(socketfd, send, amount_wrote);
    if (success == -1) {
        print_error("Failed to send protocol command to server", errno, 0);
        close(socketfd);
        exit(1);
    }

    return 0;
}

void remote_cd(int socketfd, char* pathname, int debug) {

    int error = send_server(socketfd, pathname, 'C');
    if (error == -1) { return; }

    char reply[DATA_BUF];

    int success = read_server_reply(socketfd, reply, debug);
    if (success == -1) {
        return;
    }
}

void show(int socketfd, const char* address, const char* pathname, int debug) {

    int datafd = setup_data_connection(socketfd, address, debug);
    if (datafd < 0) {
        return;
    }

    int error = send_server(socketfd, pathname, 'G');
    if (error == -1) {
        close(datafd);
        return;
    }

    char reply[MAX_LINE];
    error = read_server_reply(socketfd, reply, debug);
    if (error == -1) {
        close(datafd);
        return;
    }

    int pid = fork();
    if (pid < 0) {
        print_error("fork failed in show command", errno, 0);
        close(datafd);
        return;
    }
    else if (pid == 0) {
        error = dup2(datafd, 0);
        if (error < 0) {
            print_error("dup2 failed in show command child", errno, 0);
            exit(1);
        }
        close(datafd);
        close(socketfd);

        execlp("more", "more", "-20", (char*)NULL);
        print_error("execlp more failed in show command child", errno, 0);
        exit(1);
    }
    else {
        close(datafd);

        while (waitpid(pid, NULL, 0) < 0) {
            if (errno == EINTR) { continue; }
            print_error("waitpid failed in show command", errno, 0);
            break;
        }
    }
}

void put(int socketfd, const char* address, const char* pathname, int debug) {

    struct stat statbuf;

    int error = lstat(pathname, &statbuf);
    if (error == -1) {
        print_error("lstat has failed in the put command", errno, 0);
        return;
    } 

    if ( !S_ISREG(statbuf.st_mode) )  {
        print_error("file given is not regular in put command", 0, 0);

        if (debug) {
            printf("This file is NOT a regular file.\n");
            fflush(stdout);
        }
        return;
    }

    if (debug) {
        printf("This file is a regular file.\n");
        fflush(stdout);
    }

    int filefd = open(pathname, O_RDONLY);
    if (filefd < 0) {
        print_error("open has failed in the put command for filefd", errno, 0);
        return;
    }

    int datafd = setup_data_connection(socketfd, address, debug);
    if (datafd < 0) {
        close(filefd);
        return;
    }

    error = send_server(socketfd, pathname, 'P');
    if (error == -1) {
        close(datafd);
        close(filefd);
        return;
    }

    char reply[MAX_LINE];
    error = read_server_reply(socketfd, reply, debug);
    if (error == -1) {
        close(datafd);
        close(filefd);
        return;
    }


    char file_buf[DATA_BUF];
    int amount_read;
    while (( amount_read = read(filefd, file_buf, sizeof(file_buf) )) > 0) {

        int success = write_all(datafd, file_buf, amount_read);
        if ( success < 0 ) {
            print_error("write_all failed on datafd during put command", errno, 0);
            break;
        }
    }

    if (amount_read < 0) {
        print_error("read failed on local file during put command", errno, 0);
    }

    if (debug) {
        printf("Finished transferring %s\n", pathname);
        fflush(stdout);
    }


    close(filefd);
    close(datafd);
}

void get(int socketfd, const char* address, const char* pathname, int debug) {

    int datafd = setup_data_connection(socketfd, address, debug);
    if (datafd < 0) {
        return;
    }

    int error = send_server(socketfd, pathname, 'G');
    if (error == -1) {
        close(datafd);
        return;
    }

    char reply[MAX_LINE];
    error = read_server_reply(socketfd, reply, debug);
    if (error == -1) {
        close(datafd);
        return;
    }

    char path_copy[MAX_LINE];
    snprintf(path_copy, sizeof(path_copy), "%s", pathname);

    char* local_filename = NULL;
    char* token = strtok(path_copy, "/");
    while (token != NULL) {
        local_filename = token;
        token = strtok(NULL, "/");
    }

    if (local_filename == NULL) {
        print_error("Invalid pathname in get", 0, 0);
        close(datafd);
        return;
    }

    int filefd = open(local_filename, O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (filefd < 0) {
        print_error("open has failed when using the get command", errno, 0);
        close(datafd);
        return;
    }

    char file_buf[DATA_BUF];
    int amount_read;
    while (( amount_read = read(datafd, file_buf, sizeof(file_buf) )) > 0) {

        int success = write_all(filefd, file_buf, amount_read);
        if ( success < 0 ) {
            print_error("write_all failed on filefd during the get command", errno, 0);
            break;
        }
    }

    if (amount_read < 0) {
        print_error("read failed on local file during the get command", errno, 0);
    }

    if (debug) {
        printf("Finished transferring %s\n", local_filename);
        fflush(stdout);
    }

    close(filefd);
    close(datafd);

}

void local_cd(char* pathname) {

    int success = chdir(pathname);
    if (success == -1) {
        print_error("chdir has failed for the local_cd", errno, 0);
    }
}

void remote_ls(int socketfd, const char* address, int debug) {

    int datafd = setup_data_connection(socketfd, address, debug);
    if (datafd < 0) {
        return;
    }

    int error = write_all(socketfd, "L\n", 2);
    if (error == -1) {
        print_error("Failed to send L command to server", errno, 0);
        close(datafd);
        close(socketfd);
        exit(1);
    }

    char reply[MAX_LINE];
    error = read_server_reply(socketfd, reply, debug);
    if (error == -1) {
        close(datafd);
        return;
    }

    int pid = fork();
    if (pid < 0) {
        print_error("fork failed in remote_ls", errno, 0);
        close(datafd);
        return;
    }
    else if (pid == 0) {
        error = dup2(datafd, 0);
        if (error < 0) {
            print_error("dup2 failed in remote_ls child", errno, 0);
            exit(1);
        }
        close(datafd);
        close(socketfd);

        execlp("more", "more", "-20", (char*)NULL);
        print_error("execlp more failed in remote_ls child", errno, 0);
        exit(1);
    }
    else {
        close(datafd);

        while (waitpid(pid, NULL, 0) < 0) {
            if (errno == EINTR) { continue; }
            print_error("waitpid failed in remote_ls", errno, 0);
            break;
        }
    }

}


void local_ls(void) {

    int pipefd[2];
    if (pipe(pipefd) == -1) {
        print_error("pipe has failed in local_ls", errno, 0);
        return;
    }

    int pid_ls = fork();

    if (pid_ls == -1) {
        print_error("fork has failed in local_ls, meaning execlp for ls not possible", errno, 0);
        close(pipefd[0]);
        close(pipefd[1]);
        return; 
    }

    else if (pid_ls == 0) {

        close(pipefd[0]);

        if (dup2(pipefd[1], 1) == -1) {
            print_error("dup2 failed in local_ls for ls portion", errno, 0);
            exit(1);
        }

        close(pipefd[1]);

        execlp("ls", "ls", "-l", (char*)NULL);
        print_error("execlp has failed for local_ls on running ls", errno, 0);
        exit(1);
    }

    int pid_mr = fork();

    if (pid_mr == -1) {
        print_error("fork has failed in local_ls, meaning execlp for more not possible", errno, 0);
        close(pipefd[0]);
        close(pipefd[1]);
        waitpid(pid_ls, NULL, 0);
        return;
    }

    else if (pid_mr == 0) {

        close(pipefd[1]);

        if (dup2(pipefd[0], 0) == -1) {
            print_error("dup2 failed in local_ls for more portion", errno, 0);
            exit(1);
        }
        close(pipefd[0]);

        execlp("more", "more", "-20", (char*)NULL);
        print_error("execlp has failed for local_ls on running more", errno, 0);
        exit(1);
    }

    close(pipefd[0]);
    close(pipefd[1]);

    while (waitpid(pid_ls, NULL, 0) < 0) {
        if (errno == EINTR) { continue; }
        print_error("waitpid failed for ls in local_ls", errno, 0);
        break;
    }
    while (waitpid(pid_mr, NULL, 0) < 0) {
        if (errno == EINTR) { continue; }
        print_error("waitpid failed for more in local_ls",errno, 0);
        break;
    }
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


    while (1) {
        printf("myftp> "); 
        fflush(stdout);

        int status = read_line(0, input);
        if (status == -3) {
            if (debug) {
                printf("\nEOF reached on stdin, exiting...\n");
                fflush(stdout);
            }
            print_error("Input reached EOF on stdin when newline was expected", 0, 0);
            exit_cmd(socketfd, debug);
        } 
        else if (status == -2) {
            print_error("Input exceeded maximum line length", 0, 0);
            continue; 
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



        if (strcmp(cmd, "exit") == 0) {
            if (arg1 != NULL) {
                print_error("exit takes in no arguments", 0, 0);
                continue;
            }

            exit_cmd(socketfd, debug);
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

            if (debug) {
                printf("Running the local cd command...\n");
                fflush(stdout);
            }

            local_cd(arg1);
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

            remote_cd(socketfd, arg1, debug);
        }

        else if (strcmp(cmd, "ls") == 0) {
            if (arg1 != NULL) {
                print_error("Expected no args, but args were given to ls", 0, 0);
                continue;
            }

            if (debug) {
                printf("Running the local ls command...\n");
                fflush(stdout);
            }

            local_ls();
        }

        else if (strcmp(cmd, "rls") == 0) {
            if (arg1 != NULL) {
                print_error("Expected no args, but args were given to rls", 0, 0);
                continue;
            }
            remote_ls(socketfd, address, debug);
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

            get(socketfd, address, arg1, debug);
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
            show(socketfd, address, arg1, debug);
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
            put(socketfd, address, arg1, debug);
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
