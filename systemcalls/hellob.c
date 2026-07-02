//#include <stdio.h>

int main() {
    const char* message = "Hello World!\n";
    int len = 13;
    int result = 0;

    asm volatile (
        "movl $1, %%eax\n"          // системный вызов write (номер 1) в eax
        "movl $1, %%edi\n"          // дескриптор файла (stdout - 1) в edi
        "movq %[msg], %%rsi\n"      // указатель на сообщение в rsi (64-битный указатель)
        "movl %[len], %%edx\n"      // длина сообщения в edx (32-битный регистр)
        "syscall\n"                 // системный вызов
        "movl %%eax, %0\n"          // результат вызова syscall в переменную result
        : "=m" (result)             // выходной операнд для сохранения результата
        : [msg] "r" (message), [len] "r" (len)  // входные операнды
        : "eax", "edi", "rsi", "rdx", "cc", "memory"  // изменяемые регистры
    );

    return 0;
}
