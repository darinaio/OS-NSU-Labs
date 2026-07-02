#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/poll.h>
#include <string.h>
#include <arpa/inet.h>
#include <errno.h>
#include "clients_container.h"

#define LOCAL_HOST "127.0.0.1"
#define PORT 12345
#define MAX_MESSAGE_LENGTH 512
#define SUCCESS_CODE 0
#define ERROR_CODE 1
#define BACKLOG 5
#define MAX_EVENTS_COUNT 64
#define DEFAULT_PROTOCOL 0
#define DEFAULT_FLAGS 0
#define DATA_NOT_AVAILABLE 2

int send_message(int socket, const char* message, const struct sockaddr_in* sockaddr) {
    return send(socket, message, strlen(message), 0) == -1 ? ERROR_CODE : SUCCESS_CODE;
}

void print_event(const char* event, const struct sockaddr_in* sockaddr, const char* content) {
    printf("%-25s%s:%d", event, inet_ntoa(sockaddr->sin_addr), ntohs(sockaddr->sin_port));
    if (content != NULL) {
        printf(". Content: %s", content);
    }
    printf("\n");
}

int recv_flags(int socket, size_t message_len, char* message, int flags) {
    memset(message, 0, message_len);
    ssize_t recv_count = recv(socket, message, message_len - 1, flags);
    if (recv_count == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return DATA_NOT_AVAILABLE;
        }
        perror("recv() failed");
        return ERROR_CODE;
    }
    if (recv_count == 0) {
        return ERROR_CODE;
    }
    message[recv_count] = '\0';
    return SUCCESS_CODE;
}

int create_server_socket(int* server_socket) {
    *server_socket = socket(AF_INET, SOCK_STREAM, DEFAULT_PROTOCOL);
    if (*server_socket == -1) {
        perror("Socket creation failed");
        return ERROR_CODE;
    }

    const struct sockaddr_in server_sockaddr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = htonl(INADDR_ANY),
        .sin_port = htons(PORT)
    };

    if (bind(*server_socket, (const struct sockaddr *) &server_sockaddr, sizeof(server_sockaddr)) == -1) {
        perror("bind() failed");
        close(*server_socket);
        return ERROR_CODE;
    }

    if (listen(*server_socket, BACKLOG) == -1) {
        perror("listen() failed");
        close(*server_socket);
        return ERROR_CODE;
    }

    return SUCCESS_CODE;
}

int handle_connection(int server_socket, struct client_t* client) {
    socklen_t client_sockaddr_len = sizeof(client->sockaddr);
    client->socket_fd = accept(server_socket, (struct sockaddr*) &client->sockaddr, &client_sockaddr_len);
    if (client->socket_fd == -1) {
        perror("accept() failed");
        return ERROR_CODE;
    }

    print_event("New client", &client->sockaddr, NULL);
    return SUCCESS_CODE;
}

int handle_client(const struct client_t* client) {
    char message[MAX_MESSAGE_LENGTH] = {'\0'};

    while (true) {
        int code = recv_flags(client->socket_fd, MAX_MESSAGE_LENGTH, message, DEFAULT_FLAGS);
        if (code == ERROR_CODE) {
            print_event("Connection is lost with", &client->sockaddr, NULL);
            return ERROR_CODE;
        }
        if (code == DATA_NOT_AVAILABLE) {
            return SUCCESS_CODE;
        }

        print_event("Recv from", &client->sockaddr, message);

        if (send_message(client->socket_fd, message, NULL) != SUCCESS_CODE) {
            break;
        }

        print_event("Send to", &client->sockaddr, message);
    }
    return SUCCESS_CODE;
}


void add_fd_to_poll_for_read(int fd, struct pollfd* fds, int* nfds) {
    fds[*nfds].fd = fd;
    fds[*nfds].events = POLLIN;
    (*nfds)++;
}

int handle_ready_sockets(int server_socket, struct pollfd* poll_fds, int* nfds, struct clients_container_t* clients_container) {
    for (int i = 0; i < *nfds; i++) {
        if (poll_fds[i].revents & POLLIN) {
            int fd = poll_fds[i].fd;
            if (fd == server_socket) {
                struct client_t client;
                if (handle_connection(server_socket, &client) == SUCCESS_CODE) {
                    add_client(clients_container, client);
                    add_fd_to_poll_for_read(client.socket_fd, poll_fds, nfds);
                }
            } else {
                struct client_t* client = get_client(clients_container, fd);
                if (client && handle_client(client) != SUCCESS_CODE) {
                    close(fd);
                }
            }
        }
    }
    return SUCCESS_CODE;
}


int main() {
    struct clients_container_t* clients_container = create_clients_container();
    if (clients_container == NULL) {
        perror("creation of clients_container failed()");
        return ERROR_CODE;
    }

    int server_socket;
    struct pollfd *poll_fds;

    if (create_server_socket(&server_socket) != SUCCESS_CODE) {
        destroy_clients_container(clients_container);
        return ERROR_CODE;
    }

    poll_fds = calloc(MAX_EVENTS_COUNT + 1, sizeof(*poll_fds));
    if (!poll_fds) {
        perror("poll_fds creation failed");
        destroy_clients_container(clients_container);
        close(server_socket);
        return ERROR_CODE;
    }

    poll_fds[0].fd = server_socket;
    poll_fds[0].events = POLLIN;
    int nfds = 1;

    printf("TCP echo-сервер запущен на порту %d\n", PORT);

    while (true) {
        int count_of_ready_fd = poll(poll_fds, nfds, -1);
        if (count_of_ready_fd == -1) {
            perror("poll() failed");
            break;
        }

        if (handle_ready_sockets(server_socket, poll_fds, &nfds, clients_container) != SUCCESS_CODE) {
            break;
        }
    }

    destroy_clients_container(clients_container);
    free(poll_fds);
    close(server_socket);

    return SUCCESS_CODE;
}
