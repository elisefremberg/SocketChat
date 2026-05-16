//computing id: kae6ja
//sources: https://www.geeksforgeeks.org/c/input-output-system-calls-c-create-open-close-read-write/ <- for help with standard file descriptors
//https://pubs.opengroup.org/onlinepubs/009604599/functions/read.html <- for help with the read function
// https://www.ibm.com/docs/en/zos/2.5.0?topic=calls-gethostname <- help with gethostname (so i could test)

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <poll.h>
#include <unistd.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

//function that will handle infinite chatting
//connection_socket is the socket that is connected to the other person
void chat_loop (int connection_socket){
	//make a char array that will temp store messages so they can read/write to each other
	//max message will be 4069
	char buffer [4096];

	//make array of 2 pollfd structs (explained in man) so we can watch standard and socket inputs
	struct pollfd fds[2];

	//the first element in the array will watch the standard input
	//stdin is file descriptor 0
	fds[0].fd = 0;

	//we are interested when there is input/data to read
	fds[0].events = POLLIN;

	//the second element in the fds array will watch the socket
	fds[1].fd = connection_socket;

	//we are interested when socket has data read to sread
	fds[1].events = POLLIN;

	//infinite loop
	while (true){
		//wait until either have an input (checking 2 things)
		//one minute timeout for poll (60,000 milliseconds)
		int result = poll(fds, 2, 60000);

		//if result >. 0, there is something ready to read
		if (result > 0){
			//check if standard has input ready
			if (fds[0].revents & POLLIN){
				//read from standard input int obuffer (what is gonna temp store the chats)
				int r = read(0, buffer, 4096);

				//if we sucessfully read,
				if (r > 0){
					//write what we read to the socket
					write(connection_socket, buffer, r);
				}
			}

			//check if the socket has input ready
			if (fds[1].revents & POLLIN){
				//read from socket into buffer
				int r = read (connection_socket, buffer, 4096);

				//if we successfully read
				if (r > 0){
					//write what we read to standard output
					write(1, buffer, r);
				}
			}
		}
	}
}

//function that runs the program as a server
//waits for another person to connect
void server_mode(int port){
	//LIKE CODE FROM LAB
	//nake a struct that stores the server's ip address and port
	struct sockaddr_in ipOfServer;
	//clear out the struct so it starts with all zero values
	memset(&ipOfServer, 0, sizeof(struct sockaddr_in));
	//we are using IPv4 addresses
	ipOfServer.sin_family = AF_INET;
	//accept connections from anywhere
	ipOfServer.sin_addr.s_addr = htonl(INADDR_ANY);
	//store the port number
	ipOfServer.sin_port = htons(port);

	//create a socket
	int listener = socket (AF_INET, SOCK_STREAM, 0);
	//attach the socekt to the ip address and port
	bind(listener,(struct sockaddr*)&ipOfServer, sizeof(ipOfServer));
	//wait for connections, if too many at once suggest hte OS to queue up 20
	listen(listener, 20);

	//display server ip address
	char hostname[256];
	gethostname(hostname, sizeof(hostname));
	printf("Server running on %s\n", hostname);

	//display listening port
	printf("The server is listening on port %d\n", port);

	//wait for client to connect
	int connection = accept(listener, NULL, NULL);
	//close the listening socket because we only need the connected socket
	close(listener);

	//start the chat using the connected socket
	chat_loop (connection);
	
	//close the connection after chat_loop ends
	close(connection);
}

//function that runs the program as a client
//connects to a server using an ip address and port
void client_mode(char *ip, int port){
	//make a struct that stores the server's IP address and port
	struct sockaddr_in ipOfServer;
	//clear out the struct so it starts with all zero values
	memset(&ipOfServer, 0, sizeof(struct sockaddr_in));
	//we are using IPv4
	ipOfServer.sin_family = AF_INET;
	//store port number
	ipOfServer.sin_port = htons(port);
	//convert the ip address string into the format the socket needs
	ipOfServer.sin_addr.s_addr = inet_addr(ip);

	//create a socket for the client
	int sockfd = socket(AF_INET, SOCK_STREAM, 0);

	//connect this socket to the server's ip address and port
	connect(sockfd, (struct sockaddr *)&ipOfServer, sizeof(ipOfServer));

	//start the chat using this connected socket
	chat_loop(sockfd);

	//close the socket when chat_loop ends
	close(sockfd);

}

//where program starts
int main (int argc, char *argv[]){
	//if no given arguments -> run in server mode and pick random ephermeral-range port
	//just ./a.out
	if (argc == 1){
		//like in lab: get a random port from the ephemeral port range
		srandom(getpid()); //random seed based on this process's OS-assigned ID
		int port = 0xc000 | (random()&0x3fff); //random element of 49152 - 65535

		//then run as a server using that randomly generated port
		server_mode(port);
	}

	//if given one argument -> run in server mode and use port number given
	else if (argc == 2){
		//convert the argument from a string into an int
		int port = atoi(argv[1]);

		//run as a server using that port
		server_mode(port);

	}

	//if given two arguments -> run in client mode connection to that server with the given ip address and port number
	else if (argc == 3){
		//the first argument is the server ip address
		char *ip = argv[1];

		//second argument is the port number
		int port = atoi(argv[2]);

		//run as a client connecting to that IP and port
		client_mode(ip,port);
	}
	else{
		//show the program ended with an error
		return 1;
	}

	return 0;
}


