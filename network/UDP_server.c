#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>             
#include <arpa/inet.h>        
#include <sys/socket.h>        
#include <netinet/in.h>       

#define PORT 12345
#define BUF_SIZE 1024

int main() {
    int sockfd;
    char buffer[BUF_SIZE];
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket failed");
        exit(1);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;         
    server_addr.sin_addr.s_addr = INADDR_ANY;  
    server_addr.sin_port = htons(PORT);        

    if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(sockfd);
        exit(1);
    }

    printf("UDP echo-сервер запущен на порту %d\n", PORT);

    while (1) {
        memset(buffer, 0, BUF_SIZE); 
        ssize_t recv_len = recvfrom(sockfd, buffer, BUF_SIZE, 0, 
                                     (struct sockaddr*)&client_addr, &client_len);
        if (recv_len < 0) {
            perror("recvfrom failed");
            continue;
        }

        printf("Получено от %s:%d — %s\n",
               inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port), buffer);


        if (sendto(sockfd, buffer, recv_len, 0, 
                   (struct sockaddr*)&client_addr, client_len) < 0) {
            perror("sendto failed");
        }
    }

    close(sockfd);
    return 0;
}
