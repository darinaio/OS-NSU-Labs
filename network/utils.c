#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "utils.h"

void print_event(const char* event, const struct sockaddr_in* sockaddr, const char* content) {
    printf("%-25s%s:%d", event, inet_ntoa(sockaddr->sin_addr), ntohs(sockaddr->sin_port));

    if (content != NULL) {
        printf(". Content: %s", content);
    }

    printf("\n");
}

int recv_flags(int socket, size_t message_len, char* message, int flags) {
    const ssize_t recv_count = recv(socket, message, message_len, flags);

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

