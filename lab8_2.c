#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

typedef struct {
    int id;
    const char *message;
} ThreadData;

void* worker_thread(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    for (int i = 1; i <= 3; i++) {
        printf("Потік %d: %s (рядок %d)\n", data->id, data->message, i);
        usleep(300000); // Затримка 0.3 сек для наочності чергування
    }
    pthread_exit(NULL);
}

void* endless_thread(void *arg) {
    (void)arg;
    // Дозволяємо миттєве або відкладене скасування (sleep є точкою скасування)
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
    pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, NULL);

    while (1) {
        int delay = (rand() % 2) + 1; // Випадкова затримка 1-2 сек
        printf("Потік 4 працює і робить затримку (%d сек)...\n", delay);
        sleep(delay); // Точка скасування (cancellation point)
    }
    return NULL;
}

int main() {
    srand(time(NULL));
    pthread_t workers[3];
    pthread_t thread4;

    ThreadData data[3] = {
        {1, "Перше текстове повідомлення"},
        {2, "Друге текстове повідомлення"},
        {3, "Третє текстове повідомлення"}
    };

    // Створення 3 робочих потоків
    for (int i = 0; i < 3; i++) {
        if (pthread_create(&workers[i], NULL, worker_thread, &data[i]) != 0) {
            perror("pthread_create worker");
            exit(EXIT_FAILURE);
        }
    }

    // Створення 4-го нескінченного потоку
    if (pthread_create(&thread4, NULL, endless_thread, NULL) != 0) {
        perror("pthread_create thread4");
        exit(EXIT_FAILURE);
    }

    // Пауза в головному потоці 2 секунди
    sleep(2);
    printf("[Головний потік]: Минуло 2 секунди. Примусове скасування 4-го потоку (pthread_cancel)...\n");
    pthread_cancel(thread4);

    // Очікування завершення перших 3-х потоків
    for (int i = 0; i < 3; i++) {
        pthread_join(workers[i], NULL);
    }

    // Очікування та перевірка статусу 4-го потоку
    void *res;
    pthread_join(thread4, &res);

    printf("Результат перевірки статусу 4-го потоку:\n");
    if (res == PTHREAD_CANCELED) {
        printf("[УСПІХ]: Статус 4-го потоку дорівнює PTHREAD_CANCELED.\n");
    } else {
        printf("[ПОМИЛКА]: Статус 4-го потоку не дорівнює PTHREAD_CANCELED.\n");
    }

    return 0;
}
