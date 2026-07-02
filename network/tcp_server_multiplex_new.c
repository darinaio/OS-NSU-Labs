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
#include <time.h>
#include <stdarg.h>
#include <fcntl.h>

#define PORT 12346
#define BUF_SIZE 1024 * 180
#define BACKLOG 10

void get_current_time(char* time_buf, size_t buf_size) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(time_buf, buf_size, "%Y-%m-%d %H:%M:%S", tm_info);
}

void log_message(const char* level, const char* fmt, ...) {
    char time_buf[20];
    get_current_time(time_buf, sizeof(time_buf));

    va_list args;
    va_start(args, fmt);

    fprintf(stderr, "[%s] [%s] ", time_buf, level);
    vfprintf(stderr, fmt, args);
    fprintf(stderr, "\n");

    va_end(args);
}

typedef struct {
    int fd;                  // Дескриптор сокета
    char* buffer;            // Буфер для отложенной отправки
    size_t data_len;         // Общий размер данных
    size_t sent_len;         // Сколько уже отправлено
    int pending_write;       // Флаг: нужно ли мониторить POLLOUT
} ClientData;

int handle_client(int client_fd, ClientData* client_node) {
    char buffer[BUF_SIZE];
    ssize_t bytes_read;

    bytes_read = recv(client_fd, buffer, BUF_SIZE - 1, 0);
    if (bytes_read == -1) {
        log_message("ERROR", "Ошибка при получении сообщения от клиента fd=%d: %s", client_fd, strerror(errno));
        return -1;
    }

    if (bytes_read == 0) {
        log_message("INFO", "Клиент fd=%d отключился", client_fd);
        return -1;
    }

    buffer[bytes_read] = '\0';
    log_message("INFO", "Получено от клиента fd=%d (%zd байт): %s\n", client_fd, bytes_read, buffer);

    ssize_t bytes_send = send(client_fd, buffer, bytes_read, MSG_DONTWAIT);
    log_message("DEBUG", "Попытка отправки %zd байт, результат: %zd", bytes_read, bytes_send);

    if (bytes_send == 0) {
        log_message("INFO", "Клиент fd=%d отключился во время отправки", client_fd);
        return -1;
    }

    if (bytes_send < 0) {
        if (errno == EAGAIN) {
            log_message("DEBUG", "Буфер отправки заполнен для fd=%d (EAGAIN)", client_fd);
        } else {
            log_message("ERROR", "Ошибка отправки клиенту fd=%d: %s", client_fd, strerror(errno));
            return -1;
        }
    }

    if (bytes_send < bytes_read) {
        if (client_node->buffer == NULL) {
            client_node->buffer = (char*)malloc(BUF_SIZE);
            log_message("DEBUG", "Выделен буфер для отложенной отправки fd=%d", client_fd);
        }

        memcpy(client_node->buffer, buffer, bytes_read);
        client_node->data_len = bytes_read;
        client_node->sent_len = bytes_send > 0 ? bytes_send : 0;
        client_node->pending_write = 1;

        log_message("DEBUG", "Данные для fd=%d помещены в буфер (%zu/%zu байт)",
                   client_fd, client_node->sent_len, client_node->data_len);
        return 2;
    }

    log_message("INFO", "Успешно отправлено клиенту fd=%d (%zd байт)", client_fd, bytes_send);
    return 0;
}


void close_connections(struct pollfd *fds, int num_fds, ClientData* clients) {
    log_message("INFO", "Начало закрытия всех соединений");
    for (int i = 1; i < num_fds; i++) {
        log_message("INFO", "Закрытие fd=%d", fds[i].fd);
        if (close(fds[i].fd) == -1) {
            log_message("ERROR", "Ошибка закрытия fd=%d: %s", fds[i].fd, strerror(errno));
        }
        if (clients[i].buffer != NULL) {
            free(clients[i].buffer);
            log_message("DEBUG", "Освобожден буфер для fd=%d", fds[i].fd);
        }
    }
    free(clients);
    log_message("INFO", "Все соединения закрыты");
}

int handle_first_connection(int server_fd, struct sockaddr_in* server_addr,
                          struct sockaddr_in* client_addr, socklen_t* addr_len,
                          int* num_fds, struct pollfd* fds, ClientData* clients) {
    int client_fd = accept(server_fd, (struct sockaddr*)client_addr, addr_len);
    if (client_fd < 0) {
        log_message("ERROR", "Ошибка accept: %s", strerror(errno));
        return 0;
    }

    // Устанавливаем маленький буфер отправки
   // int sndbuf_size = 1024 * 64;
    //setsockopt(client_fd, SOL_SOCKET, SO_SNDBUF, &sndbuf_size, sizeof(sndbuf_size));
    
    // Делаем сокет неблокирующим
    //fcntl(client_fd, F_SETFL, O_NONBLOCK);

    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(client_addr->sin_addr), client_ip, INET_ADDRSTRLEN);

    if (*num_fds >= BACKLOG + 2) {
        log_message("WARN", "Достигнут лимит подключений. Отклонено соединение от %s", client_ip);
        close(client_fd);
        return 0;
    }

    fds[*num_fds].fd = client_fd;
    fds[*num_fds].events = POLLIN;
    (*num_fds)++;

    ClientData new_client = {
        .fd = client_fd,
        .pending_write = 0,
        .data_len = 0,
        .sent_len = 0,
        .buffer = NULL
    };
    clients[*num_fds - 1] = new_client;

    log_message("INFO", "Принято новое соединение %s (fd=%d)", client_ip, client_fd);
    return 0;
}

int handle_pending_write(ClientData* client, struct pollfd* poll_item) {
    if (!client || !client->pending_write || !client->buffer) {
        return 0;
    }

    size_t remaining = client->data_len - client->sent_len;
    ssize_t bytes_sent = send(client->fd, client->buffer + client->sent_len, remaining, MSG_DONTWAIT);

    if (bytes_sent < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            log_message("DEBUG", "Буфер отправки заполнен для fd=%d, продолжаем попытки", client->fd);
            return 1;
        } else {
            log_message("ERROR", "Ошибка отправки отложенных данных fd=%d: %s", client->fd, strerror(errno));
            return -1;
        }
    }

    client->sent_len += bytes_sent;
    log_message("DEBUG", "Отправлено отложенных данных fd=%d (%zd байт, осталось %zu)",
                client->fd, bytes_sent, client->data_len - client->sent_len);

    if (client->sent_len >= client->data_len) {
        free(client->buffer);
        client->buffer = NULL;
        client->pending_write = 0;
        client->data_len = 0;
        client->sent_len = 0;
        poll_item->events = POLLIN;
        log_message("DEBUG", "Все отложенные данные отправлены для fd=%d", client->fd);
        return 0;
    }

    return 1;
}

void close_fd(struct pollfd* fds, int* i, int* num_fds, ClientData* clients) {
    log_message("INFO", "Закрытие соединения fd=%d", fds[*i].fd);
    if (close(fds[*i].fd) == -1) {
        log_message("ERROR", "Ошибка закрытия fd=%d: %s", fds[*i].fd, strerror(errno));
    }

    if (clients[*i].buffer != NULL) {
        free(clients[*i].buffer);
        log_message("DEBUG", "Освобожден буфер для fd=%d", fds[*i].fd);
    }

    fds[*i] = fds[*num_fds - 1];
    clients[*i] = clients[*num_fds - 1];
    (*num_fds)--;
    (*i)--;
}

int main() {
    int server_fd;
    int num_fds = 0;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);

    log_message("INFO", "Запуск сервера на порту %d", PORT);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        log_message("ERROR", "Ошибка создания сокета: %s", strerror(errno));
        exit(1);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        log_message("ERROR", "Ошибка bind: %s", strerror(errno));
        close(server_fd);
        exit(1);
    }

    if (listen(server_fd, BACKLOG) < 0) {
        log_message("ERROR", "Ошибка listen: %s", strerror(errno));
        close(server_fd);
        exit(1);
    }

    ClientData* clients = (ClientData*)malloc((BACKLOG + 2) * sizeof(ClientData));
    struct pollfd fds[BACKLOG + 2];

    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;
    num_fds++;

    fds[1].fd = server_fd;
    fds[1].events = POLLIN;
    num_fds++;

    log_message("INFO", "Сервер готов к работе. Для завершения введите 'exit'");

    while (1) {
        for (int i = 2; i < num_fds; i++) {
            if (clients[i].pending_write) {
                fds[i].events = POLLIN | POLLOUT;
                log_message("DEBUG", "Установлен POLLOUT для fd=%d (отложенные данные)", fds[i].fd);
            } else {
                fds[i].events = POLLIN;
            }
        }

        log_message("DEBUG", "Ожидание событий (%d дескрипторов)...", num_fds);
        int ret = poll(fds, num_fds, -1);

        if (ret < 0) {
            log_message("ERROR", "Ошибка poll: %s", strerror(errno));
            break;
        }

        if (fds[0].revents & POLLIN) {
            char input[100];
            if (fgets(input, sizeof(input), stdin)) {
                if (strncmp(input, "exit", 4) == 0) {
                    log_message("INFO", "Получена команда завершения работы");
                    break;
                }
            }
        }

        if (fds[1].revents & POLLIN) {
            log_message("INFO", "Поступил запрос на новое соединение");
            handle_first_connection(server_fd, &server_addr, &client_addr,
                                   &addr_len, &num_fds, fds, clients);
        }

        for (int i = 2; i < num_fds; i++) {
            if (fds[i].revents & (POLLERR | POLLHUP | POLLNVAL)) {
                log_message("INFO", "Ошибка соединения fd=%d (revents=%d)", fds[i].fd, fds[i].revents);
                close_fd(fds, &i, &num_fds, clients);
                continue;
            }

            if (fds[i].revents & POLLOUT) {
                log_message("DEBUG", "Сокет fd=%d готов к записи", fds[i].fd);
                int result = handle_pending_write(&clients[i], &fds[i]);
                if (result == -1) {
                    close_fd(fds, &i, &num_fds, clients);
                }
            }

            if (fds[i].revents & POLLIN) {
                log_message("DEBUG", "Сокет fd=%d готов к чтению", fds[i].fd);
                int result = handle_client(fds[i].fd, &clients[i]);
                if (result == -1) {
                    close_fd(fds, &i, &num_fds, clients);
                }
            }
        }
    }

    close_connections(fds, num_fds, clients);
    close(server_fd);
    log_message("INFO", "Сервер завершил работу");
    return 0;
}