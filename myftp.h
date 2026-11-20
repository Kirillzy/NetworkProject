#ifndef MYFTP_H
#define MYFTP_H

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <string.h>
#include <errno.h>

#include <fcntl.h>
#include <sys/stat.h>
#include <ctype.h>

#define QUEUE 4
#define PORT 21212
//#define PORT_STR "21212"
#define MAX_LINE 4200   // (4096) + command prefix + '\n' + '\0'
#define DATA_BUF 4096

static inline void print_error(char* msg, int error, int is_gai) {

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


static inline int write_all(int fd, const char *buf, int len) {
    int total = 0;

    while (total < len) {
        int amount_written = write(fd, buf + total, len - total);
        if (amount_written <= 0) {
            int error = errno;
            if (amount_written < 0 && error == EINTR) {
                continue;
            }
            // client wise, fully close 
            // server wise only close clients connection
            print_error("write has failed", error, 0);
            return -1;
        }
        total += amount_written;
    }

    return 0;
}

static inline int read_line(int fd, char* buf) {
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



#endif
