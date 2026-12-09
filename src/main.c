#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <stdbool.h>
#include <poll.h>
#include "respParser.h"
#include "respEncoder.h"
#include "time.h"

int main()
{

	// Disable output buffering
	setbuf(stdout, NULL);
	setbuf(stderr, NULL);

	// You can use print statements as follows for debugging, they'll be visible when running tests.
	printf("Logs from your program will appear here!\n");

	// Uncomment the code below to pass the first stage

	int server_fd, client_addr_len;
	struct sockaddr_in client_addr;

	server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd == -1)
	{
		printf("Socket creation failed: %s...\n", strerror(errno));
		return 1;
	}

	// Since the tester restarts your program quite often, setting SO_REUSEADDR
	// ensures that we don't run into 'Address already in use' errors
	int reuse = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
	{
		printf("SO_REUSEADDR failed: %s \n", strerror(errno));
		return 1;
	}

	struct sockaddr_in serv_addr = {
		.sin_family = AF_INET,
		.sin_port = htons(6379),
		.sin_addr = {htonl(INADDR_ANY)},
	};

	if (bind(server_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) != 0)
	{
		printf("Bind failed: %s \n", strerror(errno));
		return 1;
	}

	int connection_backlog = 5;
	if (listen(server_fd, connection_backlog) != 0)
	{
		printf("Listen failed: %s \n", strerror(errno));
		return 1;
	}

	printf("Waiting for a client to connect...\n");

	/*
	 * My code
	 */

#define MAX_SERVERS 3
	struct pollfd servers[MAX_SERVERS];
	int count = 1;

	// Set up Listening server
	servers[0].fd = server_fd;
	servers[0].events = POLLIN;

	client_addr_len = sizeof(client_addr);
	bool EVENT_RUN_FLAG = true;
	int client_fd;
	char buffer[256];

	/** Event Loop
	 *
	 */
	while (true)
	{
		int inputs = poll(servers, 3, -1); // blocking event
		if (inputs < 0)
		{
			printf("Event Loop Failed: %s...\n", strerror(errno));
			return 1;
		}

		if (servers[0].revents & POLLIN)
		{
			printf("IM HERE 1\n");
			client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_addr_len);
			recv(client_fd, buffer, 256, 0);
			char *response = encode_string(getResponse(buffer));
			send(client_fd, response, strlen(response), 0);
			servers[count].fd = client_fd;
			servers[count++].events = POLLIN;
		}

		for (int i = 1; i < MAX_SERVERS; i++)
		{
			printf("IM HERE 2\n");
			if (servers[i].revents & POLLIN)
			{
				client_fd = servers[i].fd;
				recv(client_fd, buffer, 256, 0);
				printf("%s\n", buffer);
				char *response = encode_string(getResponse(buffer));
				send(client_fd, response, strlen(response), 0);
			}
		}
	}

	close(server_fd);

	return 0;
}

/*
#include <stdio.h>
#include <errno.h>
#include <time.h>
#include "respParser.h"
#include "respEncoder.h"

int sleep_101ms(void);

int main()
{
	char *test = "*5\r\n$3\r\nSET\r\n$9\r\nraspberry\r\n$6\r\nbanana\r\n$2\r\nPX\r\n$3\r\n100\r\n";
	char *test_2 = "*2\r\n$3\r\nGET\r\n$9\r\nraspberry\r\n";
	char *test_3 = "*2\r\n$3\r\nGET\r\n$9\r\nraspberry\r\n";

	printf("%s\n", encode_string(getResponse(test)));
	printf("%s\n", encode_string(getResponse(test_2)));
	printf("SUCCESS/FAILURE FOR SLEEP: %d\n", sleep_101ms());
	printf("%s\n", encode_string(getResponse(test_3)));

	return 0;
}

int sleep_101ms(void)
{
	struct timespec req = {
		.tv_sec = 0,
		.tv_nsec = 101000000L // 101 ms * 1,000,000 ns/ms
	};
	struct timespec rem;

	while (nanosleep(&req, &rem) == -1)
	{
		if (errno == EINTR)
		{
			req = rem;
		}
		else
		{
			return -1; // Actual error (e.g., EINVAL)
		}
	}
	return 0;
}
*/
