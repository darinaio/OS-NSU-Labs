#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <libgen.h>  

#define MAX_PATH_LEN 1000

void reverse_buffer(char *buff, ssize_t size){
    for (ssize_t i = 0; i < size / 2; ++i)
    {
        char tmp = buff[i];
        buff[i] = buff[size - i - 1];
        buff[size - i - 1] = tmp;
    }
}

void copy_file_reverse(const char *source_path, const char *dest_path){
    int src_fd = open(source_path, O_RDONLY);
    if (src_fd == -1){
        printf("copy_file_reverse:Error opening source file %s\n", source_path);
        return;
    }

    struct stat src_stat;
    if (stat(source_path, &src_stat) != 0) {
        printf("copy_file_reverse:Error getting source file %s stat\n", source_path);
        close(src_fd);
        return;
    }

    int dest_fd = open(dest_path, O_WRONLY | O_CREAT | O_TRUNC, src_stat.st_mode);
    if (dest_fd == -1){
        printf("copy_file_reverse:Error creating destination file %s\n", dest_path);
        close(src_fd);
        return;
    }

    off_t file_size = lseek(src_fd, 0, SEEK_END);
    const size_t bufsize = 1024;
    char buffer[bufsize];

    while (file_size > 0){
        size_t to_read = bufsize;
        if (file_size < bufsize) {
            to_read = file_size;
        }
        file_size -= to_read;
        lseek(src_fd, file_size, SEEK_SET);
        ssize_t bytes_read = read(src_fd, buffer, to_read);
        if (bytes_read <= 0) {
            printf("copy_file_reverse:Error when reading from a file %s\n", source_path);
            break;
        }
        reverse_buffer(buffer, bytes_read);
        size_t bytes_written = 0;
        while (bytes_written < bytes_read) {
            ssize_t result = write(dest_fd, buffer + bytes_written, bytes_read - bytes_written);
            if (result == -1){
                printf("copy_file_reverse:Error when writing to a file %s\n", dest_path);
                break;
            }
            bytes_written += result;
        }
    }

    if(close(src_fd) == -1){
        perror("close error");
        exit(1);
    }
    if(close(dest_fd) == -1){
        perror("close error");
        exit(1);
    }
}

void process_directory(char *src_dir, char *dest_dir){
    DIR *dir = opendir(src_dir);
    if (!dir){
        perror("process_directory:Error opening source directory");
        return;
    }

    struct dirent *entry;
    char src_path[MAX_PATH_LEN];
    while ((entry = readdir(dir)) != NULL){
        int result = snprintf(src_path, sizeof(src_path), "%s/%s", src_dir, entry->d_name);

        if (result < 0){
            printf("process_directory:file path %s processing using snprintf failed with an error\n", entry->d_name);
            exit(1);
        }

        if ((size_t)result >= sizeof(src_path)) {
            printf("process_directory:Path too long: %s/%s\n", src_dir, entry->d_name);
            continue;
        }
        struct stat statbuf;
        if (stat(src_path, &statbuf) != 0){
            perror("process_directory:Error stat");
            continue;
        }

        if (!S_ISREG(statbuf.st_mode)){
            continue;
        }
        char* reversed_name = (char*)malloc(sizeof(char) * (strlen(entry->d_name) + 1));
        stpcpy(reversed_name, entry->d_name);
        reverse_buffer(reversed_name, strlen(reversed_name));

        char dest_path[MAX_PATH_LEN];
        char *p = stpcpy(dest_path, dest_dir);
        p = stpcpy(p, "/");
        p = stpcpy(p, reversed_name);

        copy_file_reverse(src_path, dest_path);
        free(reversed_name);
    }

    if(closedir(dir) == -1){
        perror("close error");
        exit(1);
    }

}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        printf("Usage: %s <directory_path>\n", argv[0]);
        exit(1);
    }

    char *src_dir = argv[1];

    char* src_copy = (char*)malloc(sizeof(char) * (strlen(src_dir) + 1));
    stpcpy(src_copy, src_dir);
    char *base = basename(src_copy);
    reverse_buffer(base, strlen(base));

    char reversed_path[MAX_PATH_LEN];
    if (snprintf(reversed_path, sizeof(reversed_path), "./%s", base) >= sizeof(reversed_path)) {
        printf("main:Path too long for destination: ./%s\n", base);
        exit(1);
    }

    if (mkdir(reversed_path, 0755) != 0)
    {
        if (errno != EEXIST)
        {
            perror("main:Error creating destination directory");
            exit(1);
        }
    }

    struct stat statbuf;
    if (stat(src_dir, &statbuf) != 0)
    {
        printf("main:Error getting source directory stats\n");
        exit(1);
    }

    if (chmod(reversed_path, statbuf.st_mode) != 0)
    {
        perror("Error setting permissions for destination directory");
        exit(1);
    }

    process_directory(src_dir, reversed_path);

    free(src_copy);

    return 0;
}
