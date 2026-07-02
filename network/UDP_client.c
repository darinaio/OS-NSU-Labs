#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>             
#include <arpa/inet.h>          
#include <sys/socket.h>         
#include <netinet/in.h>         

#define SERVER_PORT 12345
#define BUF_SIZE 1024

int main() {
    int sockfd;
    struct sockaddr_in server_addr;
    char buffer[BUF_SIZE];
    socklen_t addr_len = sizeof(server_addr);

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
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
        exit(1);
    }

    while(1){
        printf("Введите сообщение (или 'exit' для завершения):\n");
        memset(buffer, 0, BUF_SIZE);
        ssize_t n = read(0, buffer, BUF_SIZE - 1);
        if (n < 0) {
            perror("Ошибка при чтении сообщения");
            close(sockfd);
            exit(1);
        }

        buffer[n-1] = '\0'; 

        if (strcmp(buffer, "exit") == 0) {
            printf("Завершаем программу...\n");
            break;  
        }

        if (sendto(sockfd, buffer, strlen(buffer), 0,(struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
            perror("sendto failed");
            close(sockfd);
            exit(1);
        }

        ssize_t recv_len = recvfrom(sockfd, buffer, BUF_SIZE, 0,
                                    (struct sockaddr*)&server_addr, &addr_len);
        if (recv_len < 0) {
            perror("recvfrom failed");        
        } else {
            buffer[recv_len] = '\0';
            printf("Ответ от сервера: %s\n", buffer);
        }
    }

    close(sockfd);
    return 0;
}
