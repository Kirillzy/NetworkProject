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

void print_error(char* msg, int error, int is_gai);

int read_line(int fd, char* buf);


#endif
