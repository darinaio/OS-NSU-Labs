#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define SERVER_PORT 12346
#define BUF_SIZE 1024

int main() {
    int sockfd;
    struct sockaddr_in server_addr;
    char buffer_send[BUF_SIZE];
    char buffer_response[BUF_SIZE];

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);

    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) <= 0) {
        perror("inet_pton failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Подключено к серверу. Введите:\n");
    printf("  'exit' - для выхода\n");
    printf("  или любое другое сообщение для эхо-теста\n");

    while (1) {
        printf("> ");
        ssize_t bytes_read_input = read(STDIN_FILENO, buffer_send, BUF_SIZE - 1);
        if (bytes_read_input <= 0) {
            perror("Ошибка при чтении сообщения");
            break;
        }

        if (buffer_send[bytes_read_input-1] == '\n') {
            buffer_send[bytes_read_input-1] = '\0';
        }

        if (strcmp(buffer_send, "exit") == 0) {
            printf("Завершаем работу клиента...\n");
            break;
        }
        ssize_t bytes_sent = 0;
        while(bytes_sent < bytes_read_input) {
            ssize_t sent_now = send(sockfd, buffer_send + bytes_sent, bytes_read_input - bytes_sent, 0);
            if (sent_now < 0) {
                perror("send failed");
                close(sockfd);
                exit(EXIT_FAILURE);
            }
            bytes_sent += sent_now;
        }

        ssize_t bytes_received = 0;
        while(bytes_received < bytes_read_input) { 
            ssize_t received_now = recv(sockfd, buffer_response + bytes_received, BUF_SIZE - 1 - bytes_received, 0);
            if (received_now < 0) {
                perror("recv failed");
                close(sockfd);
                exit(EXIT_FAILURE);
            } else if (received_now == 0) {
                printf("Сервер закрыл соединение.\n");
                close(sockfd);
                exit(0);
            }
            bytes_received += received_now;
            if(bytes_received > 0 && buffer_response[bytes_received-1] == '\n') {
                 bytes_received--;
                 break;
            }
        }

        buffer_response[bytes_received] = '\0'; 
        printf("Ответ от сервера: %s\n", buffer_response);
    }

    close(sockfd);
    return 0;
}