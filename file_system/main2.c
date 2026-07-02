#include <stdio.h>
#include <errno.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

#define BUFFER_SIZE 1024

void create_dir(char* dir_name, unsigned int mode){
    if (mkdir(dir_name, mode) != 0)
    {
        if (errno != EEXIST)
        {
            printf("Cannot create directory\n");
        }
    }
}

void print_dir(char* dir_name){
    DIR *dir = opendir(dir_name);
    if (dir == NULL) {
        printf("Cannot open directory\n");
        return;
    }

    printf("print_dir:%s\n", dir_name);
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        printf("%s\n", entry->d_name);
    }

    if(closedir(dir) != 0){
        printf("Cannot close directory %s\n", dir_name);
    }
}

void delete_dir(char* dir_name){
    DIR *dir = opendir(dir_name);
    if (dir == NULL) {
        printf("Cannot open directory\n");
        return;
    }
    struct dirent *entry;
    char full_path[BUFFER_SIZE];

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0){
            continue;
        }
        int result = snprintf(full_path, sizeof(full_path), "%s/%s", dir_name, entry->d_name);
        if (result < 0){
            printf("File path %s processing using snprintf failed with an error\n", entry->d_name);
            return;
        }

        if ((size_t)result >= sizeof(full_path)) {
            printf("Path too long: %s/%s\n", full_path, entry->d_name);
            continue;
        }

        struct stat st;
        if (lstat(full_path, &st) == -1){
            perror("lstat");
            continue;
        }

        if (S_ISDIR(st.st_mode)){
            delete_dir(full_path); // рекурсивно удаляем подкаталог
        }
        else {
            if (unlink(full_path) == -1){
                perror("unlink");
            }
        }
    }
    if (closedir(dir) == -1){
        perror("closedir error");
        printf("Cannot close directory %s\n", dir_name);
        return;
    }

    if (rmdir(dir_name) == -1){
        perror("rmdir");
    }
}

void create_file(const char* file_name, unsigned int mode){
    int fd = open(file_name, O_WRONLY | O_CREAT | O_TRUNC, mode);
    if(fd == -1){
        perror("open error");
        printf("Cannot create file %s\n", file_name);
        return;
    }
    if(close(fd) == -1){
        perror("close error");
        printf("Cannot close file %s\n", file_name);
        return;
    }
}

void delete_file(const char* file_name){
if (unlink(file_name) != 0){
        perror("unlink error");
        printf("Failed to delete file: %s\n", file_name);
    }
}

void print_file(char* file_name){
    int fd = open(file_name, O_RDONLY);
    if(fd == -1){
        perror("open error");
        return;
    }

    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    while((bytes_read = read(fd, buffer, BUFFER_SIZE -1)) > 0){
        buffer[bytes_read] = '\0';
        int result = printf("%s", buffer);
        if(result < 0){
            perror("printf error");
            break;
        }
    }
    printf("\n");
    if(bytes_read == -1){
        perror("read error");
    }
    if(close(fd) == -1){
        perror("close error");
    }
}

void create_symbolic_link(const char* target, const char* linkpath) {
    if (symlink(target, linkpath) != 0) {
        perror("symlink error");
        printf("Failed to create symbolic link: %s -> %s\n", target, linkpath);
    }
}

void read_symbolic_link(char* path) {
    char buffer[BUFFER_SIZE];
    ssize_t read_bytes;

    if ((read_bytes = readlink(path, buffer, BUFFER_SIZE)) > 0) {
        buffer[read_bytes] = '\0';
        printf("%s\n", buffer);
  }

  if (read_bytes < 0) {
    fprintf (stderr, "Cannot read symbolic link\n");
  }
}

void create_hard_link(char* path, char* linkpath) {
    if (link(path, linkpath) != 0) {
        printf("Cannot create hard link\n");
    }
}

void print_file_info(char* path) {
    struct stat file;
    if (stat(path, &file) == -1) {
        fprintf(stderr, "Cannot get file status for %s\n", path);
        exit(1);
    }

    printf("Number of hard links: %ld\n", file.st_nlink);

    printf("Owner: ");
    printf(file.st_mode & S_IRUSR ? "r" : "-"); // владелец: право на чтение
    printf(file.st_mode & S_IWUSR ? "w" : "-"); // владелец: право на запись
    printf(file.st_mode & S_IXUSR ? "x" : "-"); // владелец: право на исполнение
    printf("\nGroup: ");
    printf(file.st_mode & S_IRGRP ? "r" : "-"); // группа: право на чтение
    printf(file.st_mode & S_IWGRP ? "w" : "-"); // группа: право на запись
    printf(file.st_mode & S_IXGRP ? "x" : "-"); // группа: право на исполнение
    printf("\nOthers: ");
    printf(file.st_mode & S_IROTH ? "r" : "-"); // другие: право на чтение
    printf(file.st_mode & S_IWOTH ? "w" : "-"); // другие: право на запись
    printf(file.st_mode & S_IXOTH ? "x" : "-"); // другие: право на исполнение
    printf("\n");
}

void change_mode(char* path, unsigned int mode) {
    if (chmod(path, mode) != 0) {
        fprintf(stderr, "Cannot change mode for %s\n", path);
        exit(1);
    }
}

int main(int argc, char ** argv) {
    char *command = strrchr(argv[0], '/'); // имя, под которым был вызван файл
    command++;
    if (strcmp(command,"create_dir") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./create_dir <directory> <mode>\n");
            return 0;
        }

        char *endptr;
        unsigned int mode = strtoul(argv[2], &endptr, 8); // преобразуем строку в восьмеричное число
        if (*endptr != '\0') { // endptr хранит адрес символа после последнего найденного числа
            fprintf(stderr, "Invalid mode: %s\n", argv[2]);
            return 0;
        }

        create_dir(argv[1], mode);
    }
    else if (strcmp(command,"print_dir") == 0) {
        if (argc < 2) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./print_dir <directory>\n");
            return 0;
        }

        print_dir(argv[1]);
    }
    else if (strcmp(command,"delete_dir") == 0) {
        if (argc < 2) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./del_directory <directory>\n");
            return 0;
        }
        
        delete_dir(argv[1]);
    }
    else if (strcmp(command,"create_file") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./create_file <file> <mode>\n");
            return 0;
        }

        char *endptr;
        unsigned int mode = strtoul(argv[2], &endptr, 8); // преобразуем строку в восьмеричное число
        if (*endptr != '\0') {
            fprintf(stderr, "Invalid mode: %s\n", argv[2]);
            return 0;
        }

        create_file(argv[1], mode);
    }
    else if (strcmp(command,"print_file") == 0) {
        if (argc < 2) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./print_file <file>\n");
            return 0;
        }
        
       print_file(argv[1]);
    }
    else if (strcmp(command,"delete_file") == 0) {
        if (argc < 2) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./delete_file <file>\n");
            return 0;
        }
       delete_file(argv[1]);
    }
    else if (strcmp(command,"create_symbolic_link") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./create_symbolic_link <file> <linkpath>\n");
            return 0;
        }
        
        create_symbolic_link(argv[1], argv[2]);
    }
    else if (strcmp(command,"read_symbolic_link") == 0) {
        if (argc < 2) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./read_symbolic_link <link>\n");
            return 0;
        }
        
       read_symbolic_link(argv[1]);
    }
    else if (strcmp(command,"print_symbolic_link") == 0) {
        if (argc < 2) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./print_symbolic_link <link>\n");
            return 0;
        }
        
       print_file(argv[1]);
    }
    else if (strcmp(command,"delete_symbolic_link") == 0) {
        if (argc < 2) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./delete_symbolic_link <link>\n");
            return 0;
        }
        
        delete_file(argv[1]);
    }
    else if (strcmp(command,"create_hard_link") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./create_hard_link <file> <linkpath>\n");
            return 0;
        }
        
       create_hard_link(argv[1], argv[2]);
    }
    else if (strcmp(command,"delete_hard_link") == 0) {
        if (argc < 2) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./delete_hard_link <link>\n");
            return 0;
        }
        
       delete_file(argv[1]);
    }

    else if (strcmp(command,"print_file_info") == 0) {
        if (argc < 2) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./print_file_info <file>\n");
            return 0;
        }
        
      print_file_info(argv[1]);
    }
    else if (strcmp(command,"change_mode") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Too few arguments.\n");
            fprintf(stderr, "Usage: ./change_mode <file> <mode>\n");
            return 0;
        }
        
        char *endptr;
        unsigned int mode = strtoul(argv[2], &endptr, 8); // преобразуем строку в восьмеричное число
        if (*endptr != '\0') {
            fprintf(stderr, "Invalid mode: %s\n", argv[2]);
            return 0;
        }

      change_mode(argv[1], mode);
    }
    else printf("i'm not doing anything...\n");
    return 0;
}