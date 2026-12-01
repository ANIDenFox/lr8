#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main() {
    int pipefd[2];
    pid_t pid1, pid2;

    if (pipe(pipefd) == -1) {
        perror("pipe");
        exit(EXIT_FAILURE);
    }

    // Перший дочірній процес: виконує "ls -l" і пише в канал
    pid1 = fork();
    if (pid1 < 0) {
        perror("fork 1");
        exit(EXIT_FAILURE);
    }

    if (pid1 == 0) {
        close(pipefd[0]); // Закриваємо кінець для читання
        if (dup2(pipefd[1], STDOUT_FILENO) == -1) {
            perror("dup2 stdout");
            exit(EXIT_FAILURE);
        }
        close(pipefd[1]); // Закриваємо оригінальний дескриптор запису

        execlp("ls", "ls", "-l", NULL);
        perror("execlp ls");
        exit(EXIT_FAILURE);
    }

    // Другий дочірній процес: читає з каналу і виконує "grep .c"
    pid2 = fork();
    if (pid2 < 0) {
        perror("fork 2");
        exit(EXIT_FAILURE);
    }

    if (pid2 == 0) {
        close(pipefd[1]); // Закриваємо кінець для запису
        if (dup2(pipefd[0], STDIN_FILENO) == -1) {
            perror("dup2 stdin");
            exit(EXIT_FAILURE);
        }
        close(pipefd[0]); // Закриваємо оригінальний дескриптор читання

        execlp("grep", "grep", "\\.c$", NULL);
        perror("execlp grep");
        exit(EXIT_FAILURE);
    }

    // Батьківський процес: обов'язково закриваємо обидва кінці каналу
    close(pipefd[0]);
    close(pipefd[1]);

    // Чекаємо завершення обох дочірніх процесів
    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);

    printf("[Батьківський процес]: Конвеєр (PID %d | PID %d) успішно виконано.\n", pid1, pid2);

    return 0;
}
