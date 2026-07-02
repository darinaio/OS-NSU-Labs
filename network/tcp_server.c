#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <sys/prctl.h>

#define PORT 12346
#define BUFFER_SIZE 1024

pid_t *child_pids = NULL;
size_t child_count = 0;

void handle_client(int client_fd, struct sockaddr_in client_addr) {
    char buffer[BUFFER_SIZE];
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(client_addr.sin_addr), client_ip, INET_ADDRSTRLEN);

    printf("Подключился клиент %s:%d\n", client_ip, ntohs(client_addr.sin_port));

    while (1) {
        ssize_t bytes_read = recv(client_fd, buffer, BUFFER_SIZE, 0);
        if (bytes_read == 0) {
            break;
        } else if (bytes_read < 0) {
            perror("recv failed");
            break;
        }

        printf("Сообщение от клиента %s:%d: %.*s\n", client_ip, ntohs(client_addr.sin_port), (int)bytes_read, buffer);

        ssize_t total_sent = 0;
        while (total_sent < bytes_read) {
            ssize_t bytes_sent = send(client_fd, buffer + total_sent, bytes_read - total_sent, 0);
            if (bytes_sent < 0) {
                perror("send failed");
                break;
            }
            total_sent += bytes_sent;
        }

        if (total_sent < bytes_read) {
            printf("Не удалось отправить всё сообщение клиенту %s:%d\n", client_ip, ntohs(client_addr.sin_port));
            break;
            exit(1);
        }
    }

    printf("1");
    if (close(client_fd) < 0) {
        perror("close failed");
        exit(1);
    }

    printf("Клиент %s:%d отлючился\n", client_ip, ntohs(client_addr.sin_port));
    exit(0);
}

void handle_sigterm(int sig) {
    printf("[child %d] Получен SIGTERM — завершаюсь.\n", getpid());
    exit(0);
}

int main() {
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket failed");
        exit(1);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(server_fd);
        exit(1);
    }

    if (listen(server_fd, 5) < 0) {
        perror("listen failed");
        close(server_fd);
        exit(1);
    }

    struct pollfd fds[2];
   fds[0].fd = server_fd;    
    fds[0].events = POLLIN;

    /*fds[1].fd = STDIN_FILENO;  
    fds[1].events = POLLIN;*/

    printf("TCP echo-сервер запущен на порту %d\n", PORT);
    printf("Для завершения работы введите 'exit'\n");

    while (1) {
        int ret = poll(fds, 2, -1); 
    
        if (ret < 0) {
            perror("poll failed");
            break;
        }
    
       /* if (fds[1].revents & POLLIN) {
            char input[100];
            if (fgets(input, sizeof(input), stdin)) {
                if (strncmp(input, "exit", 4) == 0) {
                    printf("Завершение сервера по команде 'exit'.\n");
                    exit(0);
                }
            }
        }*/
    
        if (fds[0].revents & POLLIN) {
            client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &addr_len);
            if (client_fd < 0) {
                perror("accept failed");
                continue;
            }

            pid_t pid = fork();
            if (pid == 0) {

                int result = close(server_fd);
                if(result == -1){
                    perror("close failed");
                }
                 signal(SIGTERM, handle_sigterm);

                // Если родитель умрёт — получить SIGTERM
               /* if (prctl(PR_SET_PDEATHSIG, SIGTERM) == -1) {
                    perror("prctl(PR_SET_PDEATHSIG) failed");
                    exit(1);
                }*/
                handle_client(client_fd, client_addr);
            } else if (pid > 0) {
                int result = close(client_fd);
                if(result == -1){
                    perror("close failed");
                } 
            } else {
                perror("fork failed");
                int result = close(client_fd);
                if(result == -1){
                    perror("close failed");
                }
            }
        }
    }

    close(server_fd);

    return 0;
}
