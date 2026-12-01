#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <time.h>
#include <errno.h>

#define NUM_PHILOSOPHERS 5
#define PORTIONS 3              // Кількість порцій лапші на кожного філософа
#define THINK_MIN_MS 200        // Мін. час роздумів (мс)
#define THINK_MAX_MS 600        // Макс. час роздумів (мс)
#define EAT_MIN_MS 200          // Мін. час їжі (мс)
#define EAT_MAX_MS 500          // Макс. час їжі (мс)
#define STARVE_TIMEOUT_SEC 3    // Таймаут очікування виделки (сек), після якого філософ засинає

pthread_mutex_t forks[NUM_PHILOSOPHERS];
pthread_mutex_t print_mutex = PTHREAD_MUTEX_INITIALIZER;
char fork_state[NUM_PHILOSOPHERS + 1] = "OOOOO"; // 'O' - вільна, 'X' - зайнята

// Потокобезпечний друк подій з міткою часу HH:MM:SS.mmm та станом виделок
void log_event(const char *msg, int update_fork_idx, char state_char) {
    pthread_mutex_lock(&print_mutex);

    if (update_fork_idx >= 0 && update_fork_idx < NUM_PHILOSOPHERS) {
        fork_state[update_fork_idx] = state_char;
    }

    struct timeval tv;
    gettimeofday(&tv, NULL);
    struct tm *tm_info = localtime(&tv.tv_sec);

    printf("%02d:%02d:%02d.%03ld %s\n",
           tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec,
           tv.tv_usec / 1000, msg);
    printf("Стан виделок %s\n", fork_state);
    fflush(stdout);

    pthread_mutex_unlock(&print_mutex);
}

int random_ms(int min_ms, int max_ms) {
    return min_ms + rand() % (max_ms - min_ms + 1);
}

// Спроба взяти виделку з таймаутом
int take_fork_timed(int fork_idx, int timeout_sec) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += timeout_sec;

    int res = pthread_mutex_timedlock(&forks[fork_idx], &ts);
    return (res == 0);
}

void* philosopher(void *arg) {
    int id = *(int *)arg;           // 1..5
    int left_fork = id - 1;         // Індекс лівої виделки (0..4)
    int right_fork = id % NUM_PHILOSOPHERS; // Індекс правої виделки (0..4)
    char buf[128];

    int portions_left = PORTIONS;

    while (portions_left > 0) {
        // 1. Філософ думає
        snprintf(buf, sizeof(buf), "Філософ %d почав думати.", id);
        log_event(buf, -1, 0);
        usleep(random_ms(THINK_MIN_MS, THINK_MAX_MS) * 1000);

        // 2. Намагається взяти ліву виделку
        if (!take_fork_timed(left_fork, STARVE_TIMEOUT_SEC)) {
            snprintf(buf, sizeof(buf), "Філософ %d не зміг узяти виделку %d (ліву) і заснув від голоду.", id, left_fork + 1);
            log_event(buf, -1, 0);
            return NULL;
        }
        snprintf(buf, sizeof(buf), "Філософ %d узяв виделку %d (ліву).", id, left_fork + 1);
        log_event(buf, left_fork, 'X');

        // Невелика штучна затримка може спровокувати deadlock, якщо всі візьмуть ліву одночасно:
        // usleep(50000);

        // 3. Намагається взяти праву виделку
        if (!take_fork_timed(right_fork, STARVE_TIMEOUT_SEC)) {
            snprintf(buf, sizeof(buf), "Філософ %d не зміг узяти виделку %d (праву), поклав ліву і заснув.", id, right_fork + 1);
            pthread_mutex_unlock(&forks[left_fork]);
            log_event(buf, left_fork, 'O');
            return NULL;
        }
        snprintf(buf, sizeof(buf), "Філософ %d узяв виделку %d (праву).", id, right_fork + 1);
        log_event(buf, right_fork, 'X');

        // 4. Філософ їсть
        snprintf(buf, sizeof(buf), "Філософ %d почав їсти (залишилось порцій: %d).", id, portions_left - 1);
        log_event(buf, -1, 0);
        usleep(random_ms(EAT_MIN_MS, EAT_MAX_MS) * 1000);
        portions_left--;

        // 5. Звільняє обидві виделки
        pthread_mutex_unlock(&forks[left_fork]);
        snprintf(buf, sizeof(buf), "Філософ %d поклав виделку %d (ліву).", id, left_fork + 1);
        log_event(buf, left_fork, 'O');

        pthread_mutex_unlock(&forks[right_fork]);
        snprintf(buf, sizeof(buf), "Філософ %d закінчив їсти і поклав виделку %d (праву).", id, right_fork + 1);
        log_event(buf, right_fork, 'O');
    }

    snprintf(buf, sizeof(buf), "Філософ %d з'їв усю свою лапшу і вийшов з-за столу.", id);
    log_event(buf, -1, 0);
    return NULL;
}

int main() {
    srand(time(NULL));
    pthread_t threads[NUM_PHILOSOPHERS];
    int ids[NUM_PHILOSOPHERS];

    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        pthread_mutex_init(&forks[i], NULL);
    }

    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        ids[i] = i + 1;
        if (pthread_create(&threads[i], NULL, philosopher, &ids[i]) != 0) {
            perror("pthread_create");
            exit(EXIT_FAILURE);
        }
    }

    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        pthread_join(threads[i], NULL);
    }

    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        pthread_mutex_destroy(&forks[i]);
    }
    pthread_mutex_destroy(&print_mutex);

    printf("Симуляцію завершено.\n");
    return 0;
}
