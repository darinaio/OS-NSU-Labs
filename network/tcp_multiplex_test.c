#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

#define SERVER_PORT 12346
#define NUM_CLIENTS 30        // Увеличили количество клиентов
#define TEST_DURATION 20       // Увеличили время теста
#define PACKET_SIZE 1024*64 // Увеличили размер пакета до 1MB
#define INITIAL_DELAY 300000   // 300ms задержка перед чтением первых пакетов

struct client_args {
    int id;
    int sockfd;
};

void* client_thread(void* arg) {
    struct client_args* args = (struct client_args*)arg;
    int client_id = args->id;
    int sockfd = args->sockfd;
    
    char buffer[PACKET_SIZE];
    memset(buffer, 'A' + (client_id % 26), PACKET_SIZE - 1);
    buffer[PACKET_SIZE - 1] = '\0';
    
    time_t start = time(NULL);
    int packet_count = 0;
    
    printf("Client %d: started\n", client_id);
    
    while (time(NULL) - start < TEST_DURATION) {
        ssize_t bytes_sent = send(sockfd, buffer, PACKET_SIZE, 0);
        if (bytes_sent < 0) {
            perror("send failed");
            close(sockfd);
            return NULL;
        }
        
        printf("Client %d: sent %zd/%d bytes (packet %d)\n", 
               client_id, bytes_sent, PACKET_SIZE, packet_count);
        
        // Первые 5 пакетов не читаем, создаем нагрузку
        if (packet_count < 5) {
            usleep(INITIAL_DELAY);
        } else {
            char response[PACKET_SIZE];
            ssize_t bytes_received = recv(sockfd, response, PACKET_SIZE, 0);
            if (bytes_received <= 0) {
                perror("recv failed");
                break;
            }
            printf("Client %d: received %zd bytes\n", client_id, bytes_received);
        }
        
        packet_count++;
        usleep(1000); // Небольшая задержка между пакетами
    }
    
    printf("Client %d: finished, sent %d packets\n", client_id, packet_count);
    close(sockfd);
    return NULL;
}

int main() {
    pthread_t threads[NUM_CLIENTS];
    struct client_args args[NUM_CLIENTS];
    
    printf("Starting stress test with %d clients for %d seconds...\n", 
           NUM_CLIENTS, TEST_DURATION);
    
    for (int i = 0; i < NUM_CLIENTS; i++) {
        struct sockaddr_in server_addr;
        
        args[i].id = i;
        args[i].sockfd = socket(AF_INET, SOCK_STREAM, 0);
        if (args[i].sockfd < 0) {
            perror("socket failed");
            exit(EXIT_FAILURE);
        }
        
        // Уменьшаем буфер отправки на клиенте
        int buf_size = 64 * 1024; // 4KB
        setsockopt(args[i].sockfd, SOL_SOCKET, SO_SNDBUF, &buf_size, sizeof(buf_size));
        
        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(SERVER_PORT);
        
        if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) <= 0) {
            perror("inet_pton failed");
            close(args[i].sockfd);
            exit(EXIT_FAILURE);
        }
        
        if (connect(args[i].sockfd, (struct sockaddr*)&server_addr, 
                   sizeof(server_addr)) < 0) {
            perror("connect failed");
            close(args[i].sockfd);
            exit(EXIT_FAILURE);
        }
        
        pthread_create(&threads[i], NULL, client_thread, &args[i]);
        usleep(50000); // Задержка 50ms между подключениями
    }
    
    for (int i = 0; i < NUM_CLIENTS; i++) {
        pthread_join(threads[i], NULL);
    }
    
    printf("Stress test completed\n");
    return 0;
}