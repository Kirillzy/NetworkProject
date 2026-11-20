all: server client

server: myftpserve.o myftp.o
	cc -g -o myftpserve -Wall -Wextra -pedantic myftpserve.o

client: myftp.o
	cc -g -o myftp -Wall -Wextra -pedantic myftp.o

myftpserve.o: myftpserve.c myftp.h
	cc -c -Wall -Wextra -pedantic myftpserve.c

myftp.o: myftp.c myftp.h
	cc -c -Wall -Wextra -pedantic myftp.c

myclient: client
	./myftp 

myserver: server
	./myftpserve

clean:
	rm -f *.o myftpserve myftp
