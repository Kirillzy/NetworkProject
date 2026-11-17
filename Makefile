all: server client

server: myftpserve.o
	cc -g -o myftpserve -Wall -Wextra -pedantic myftpserve.o

client: myftp.o
	cc -o myftp -Wall -Wextra -pedantic myftp.o

server.o: myftpserve.c myftp.h
	cc -c -Wall -Wextra -pedantic myftpserve.c

client.o: myftp.c myftp.h
	cc -c -Wall -Wextra -pedantic myftp.c

myclient: client
	./myftp 

myserver: server
	./myftpserve

clean:
	rm *.o myftpserve myftp
