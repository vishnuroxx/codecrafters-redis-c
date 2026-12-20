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
#include "global.h"

#define BUFFER_SIZE 100000
const int MAX_SERVERS = 130;

int initialiseServer();
int initialiseEventLoop(bool *flag, struct pollfd *servers, int server_fd, struct sockaddr *client_addr, socklen_t *client_addr_len);
int findNextAvailableServer(struct pollfd *servers, int size);
Response getBatchedReponse(DynamicArray_Response *responses);
int main()
{
	socklen_t client_addr_len;
	struct sockaddr_in client_addr;
	int server_fd = initialiseServer();
	if (server_fd == -1)
	{
		return 1;
	}

	struct pollfd servers[MAX_SERVERS];
	// Set up Listening server
	servers[0].fd = server_fd;
	servers[0].events = POLLIN;
	for (int i = 1; i < MAX_SERVERS; i++)
	{
		servers[i].fd = -1; // empty servers
	}

	client_addr_len = sizeof(client_addr);
	bool event_flag = true;
	initialiseEventLoop(&event_flag, servers, server_fd, (struct sockaddr *)&client_addr, &client_addr_len);

	return 0;
}

/**
 * Manages incoming requests from clients. Blocks events if no request is available.
 */
int initialiseEventLoop(bool *flag, struct pollfd *servers, int server_fd, struct sockaddr *client_addr, socklen_t *client_addr_len)
{
	int client_fd;
	char buffer[BUFFER_SIZE];
	int status;

	while (*flag)
	{
		int inputs = poll(servers, MAX_SERVERS, -1); // Blocking event: Checks if any connection has received a request
		if (inputs < 0)
		{
			printf("Event Loop Failed: %s...\n", strerror(errno));
			return 1;
		}

		if (servers[0].revents & POLLIN) // Server has received a new connection request from a new client
		{
			int idx = findNextAvailableServer(servers, MAX_SERVERS);
			if (idx != -1)
			{
				client_fd = accept(server_fd, client_addr, client_addr_len);
				servers[idx].fd = client_fd;
				servers[idx].events = POLLIN;
			}
		}

		for (int i = 1; i < MAX_SERVERS; i++)
		{
			if (servers[i].revents & POLLIN) // Processes existing connections with new requests
			{
				client_fd = servers[i].fd;
				status = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
				if (status <= 0)
				{
					// disconnect
					close(servers[i].fd);
					servers[i].fd = -1;
					continue;
				}
				buffer[status] = '\0';

				DynamicArray_Response *responses = getResponse(buffer);
				Response response = getBatchedReponse(responses);
				send(client_fd, response, strlen(response), 0);
				free(response);
				deleteArray_Response(responses);
			}
		}
	}
	return 0;
}

/**
 * Creates a batched response from array of Responses
 */
Response getBatchedReponse(DynamicArray_Response *responses)
{
	if (responses->size == 1)
	{
		return responses->mem[0];
	}
	int len = 0;
	for (int i = 0; i < responses->size; i++)
	{
		len += strlen(responses->mem[i]);
	}
	Response response = calloc(len + 1, sizeof(char));
	for (int i = 0; i < responses->size; i++)
	{
		strcat(response, responses->mem[i]);
		free(responses->mem[i]);
	}
	response[len] = '\0';
	return response;
}

/**
 * Finds next free server in array of servers.
 * Returns the index of that free server. Returns -1 if full.
 */
int findNextAvailableServer(struct pollfd *servers, int size)
{
	for (int i = 0; i < size; i++)
	{
		if (servers[i].fd == -1)
		{
			return i;
		}
	}
	return -1;
}

/**
 * Initialises an available socket to be used as listening port
 * returns a file descriptor that refers to that end-point if successful
 * return -1 if fail
 */
int initialiseServer()
{
	// Disable output buffering
	setbuf(stdout, NULL);
	setbuf(stderr, NULL);

	// You can use print statements as follows for debugging, they'll be visible when running tests.
	printf("Logs from your program will appear here!\n");

	// Uncomment the code below to pass the first stage

	int server_fd;

	server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd == -1)
	{
		printf("Socket creation failed: %s...\n", strerror(errno));
		return -1;
	}

	// Since the tester restarts your program quite often, setting SO_REUSEADDR
	// ensures that we don't run into 'Address already in use' errors
	int reuse = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
	{
		printf("SO_REUSEADDR failed: %s \n", strerror(errno));
		return -1;
	}

	struct sockaddr_in serv_addr = {
		.sin_family = AF_INET,
		.sin_port = htons(6379),
		.sin_addr = {htonl(INADDR_ANY)},
	};

	if (bind(server_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) != 0)
	{
		printf("Bind failed: %s \n", strerror(errno));
		return -1;
	}

	int connection_backlog = 5;
	if (listen(server_fd, connection_backlog) != 0)
	{
		printf("Listen failed: %s \n", strerror(errno));
		return -1;
	}
	return server_fd;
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
