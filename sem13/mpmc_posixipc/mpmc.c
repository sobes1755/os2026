#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <time.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>

#define SHM_NAME        "/mpmc_posix_shm"
#define SEM_MUTEX_NAME  "/mpmc_posix_mutex"
#define SEM_EMPTY_NAME  "/mpmc_posix_empty"
#define SEM_HEAVY_NAME  "/mpmc_posix_heavy"

#define BUFFER_SIZE     8

struct shm_item {
    int prod_id;
    unsigned int prod_seq;
    int cons_id;
    unsigned int cons_seq;
    int value;
};

struct shm_buffer {
    int head;
    int tail;
    struct shm_item buffer[BUFFER_SIZE];
};

volatile sig_atomic_t keep_running = 1;

void handle_sig(int sig) {
    (void)sig;
    keep_running = 0;
}

int main(int argc, char *argv[]) {
    enum {
        ROLE_CREATOR  = 0,
        ROLE_REMOVER  = 1,
        ROLE_STATUS   = 2,
        ROLE_PRODUCER = 3,
        ROLE_CONSUMER = 4,
    } role;

    if ((argc == 2) && (strcmp(argv[1], "create") == 0)) {
        role = ROLE_CREATOR;
    } else if ((argc == 2) && (strcmp(argv[1], "remove") == 0)) {
        role = ROLE_REMOVER;
    } else if ((argc == 2) && (strcmp(argv[1], "status") == 0)) {
        role = ROLE_STATUS;
    } else if ((argc == 4) && (strcmp(argv[1], "produce") == 0)) {
        role = ROLE_PRODUCER;
    } else if ((argc == 4) && (strcmp(argv[1], "consume") == 0)) {
        role = ROLE_CONSUMER;
    } else {
        printf("Usage: mpmc create | remove | status | produce <id> <sec> | consume <id> <sec>\n");
        return EXIT_FAILURE;
    }

    if (role == ROLE_CREATOR) {
        int shm_fd = shm_open(SHM_NAME, O_CREAT | O_EXCL | O_RDWR, 0666);
        if (shm_fd == -1) {
            perror("MPMC shm_open");
            return EXIT_FAILURE;
        }
        if (ftruncate(shm_fd, sizeof(struct shm_buffer)) == -1) {
            perror("MPMC ftruncate");
            close(shm_fd);
            return EXIT_FAILURE;
        }

        struct shm_buffer *shm = mmap(nullptr, sizeof(struct shm_buffer), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
        close(shm_fd);
        if (shm == MAP_FAILED) {
            perror("MPMC mmap");
            return EXIT_FAILURE;
        }
        memset(shm, 0, sizeof(*shm));
        munmap(shm, sizeof(*shm));

        sem_t *m = sem_open(SEM_MUTEX_NAME, O_CREAT | O_EXCL, 0666, 1);
        sem_t *e = sem_open(SEM_EMPTY_NAME, O_CREAT | O_EXCL, 0666, BUFFER_SIZE);
        sem_t *h = sem_open(SEM_HEAVY_NAME, O_CREAT | O_EXCL, 0666, 0);
        if (m == SEM_FAILED || e == SEM_FAILED || h == SEM_FAILED) {
            perror("MPMC sem_open");
            return EXIT_FAILURE;
        }
        sem_close(m);
        sem_close(e);
        sem_close(h);

        printf("POSIX IPC objects created in /dev/shm.\n");
        return EXIT_SUCCESS;

    } else if (role == ROLE_REMOVER) {
        shm_unlink(SHM_NAME);
        sem_unlink(SEM_MUTEX_NAME);
        sem_unlink(SEM_EMPTY_NAME);
        sem_unlink(SEM_HEAVY_NAME);

        printf("POSIX IPC objects removed from /dev/shm.\n");
        return EXIT_SUCCESS;

    } else if (role == ROLE_STATUS) {
        int shm_fd = shm_open(SHM_NAME, O_RDWR, 0666);
        if (shm_fd == -1) {
            perror("MPMC shm_open");
            return EXIT_FAILURE;
        }
        struct shm_buffer *shm = mmap(nullptr, sizeof(struct shm_buffer), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
        close(shm_fd);
        if (shm == MAP_FAILED) {
            perror("MPMC mmap");
            return EXIT_FAILURE;
        }

        sem_t *mutex       = sem_open(SEM_MUTEX_NAME, 0);
        sem_t *empty_boxes = sem_open(SEM_EMPTY_NAME, 0);
        sem_t *heavy_boxes = sem_open(SEM_HEAVY_NAME, 0);
        if (mutex == SEM_FAILED || empty_boxes == SEM_FAILED || heavy_boxes == SEM_FAILED) {
            perror("MPMC sem_open");
            return EXIT_FAILURE;
        }

        if (sem_wait(mutex) == -1) {
            perror("MPMC sem_wait");
            return EXIT_FAILURE;
        }

        struct shm_buffer snap = *shm;

        int val_mutex = 0, val_empty = 0, val_heavy = 0;
        sem_getvalue(mutex, &val_mutex);
        sem_getvalue(empty_boxes, &val_empty);
        sem_getvalue(heavy_boxes, &val_heavy);

        sem_post(mutex);

        sem_close(mutex);
        sem_close(empty_boxes);
        sem_close(heavy_boxes);

        munmap(shm, sizeof(*shm));

        printf("POSIX IPC Status (/dev/shm)\n\n");
        printf("SEM_MUTEX       = %d\n", val_mutex);
        printf("SEM_EMPTY_BOXES = %d\n", val_empty);
        printf("SEM_HEAVY_BOXES = %d\n\n", val_heavy);

        printf("head = %d\n", snap.head);
        printf("tail = %d\n\n", snap.tail);

        for (int i = 0; i < BUFFER_SIZE; ++i) {

            int offset = (i - snap.tail + BUFFER_SIZE) % BUFFER_SIZE;
            int is_heavy = (offset < val_heavy);

            const char *ptrs[] = {"       ", "head ->", "tail ->", "both ->"};

            printf("%s BOX %d (%s) = (%d, %u, %d, %u, %d)\n",
                   ptrs[(i == snap.head) | ((i == snap.tail) << 1)],
                   i,
                   is_heavy ? "HEAVY" : "EMPTY",
                   snap.buffer[i].prod_id,
                   snap.buffer[i].prod_seq,
                   snap.buffer[i].cons_id,
                   snap.buffer[i].cons_seq,
                   snap.buffer[i].value);
        }

        return EXIT_SUCCESS;
    }

    // <id>
    char *endptr = nullptr;
    errno = 0;
    long l = strtol(argv[2], &endptr, 10);
    if (endptr == argv[2] || *endptr != '\0' || errno == ERANGE || l < 0 || l > INT_MAX) {
        fprintf(stderr, "Error: <id> is out of range (%s)!\n", argv[2]);
        return EXIT_FAILURE;
    }
    int id = (int)l;

    // <sec>
    endptr = nullptr;
    errno = 0;
    double d = strtod(argv[3], &endptr);
    if (endptr == argv[3] || *endptr != '\0' || errno == ERANGE || d < 0.0 || !isfinite(d)) {
        fprintf(stderr, "Error: <sec> is out of range (%s)!\n", argv[3]);
        return EXIT_FAILURE;
    }
    struct timespec delay_ts = {
        .tv_sec  = (time_t)d,
        .tv_nsec = (long)((d - (time_t)d) * 1e9)
    };

    int shm_fd = shm_open(SHM_NAME, O_RDWR, 0666);
    if (shm_fd == -1) {
        fprintf(stderr, "Error: POSIX IPC objects not found.\n");
        return EXIT_FAILURE;
    }
    struct shm_buffer *shm = mmap(nullptr, sizeof(struct shm_buffer), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    close(shm_fd);
    if (shm == MAP_FAILED) {
        perror("mmap");
        return EXIT_FAILURE;
    }

    sem_t *mutex       = sem_open(SEM_MUTEX_NAME, 0);
    sem_t *empty_boxes = sem_open(SEM_EMPTY_NAME, 0);
    sem_t *heavy_boxes = sem_open(SEM_HEAVY_NAME, 0);

    if (mutex == SEM_FAILED || empty_boxes == SEM_FAILED || heavy_boxes == SEM_FAILED) {
        fprintf(stderr, "Error: POSIX semaphores not found.\n");
        munmap(shm, sizeof(*shm));
        return EXIT_FAILURE;
    }

    struct sigaction sa = {0};
    sa.sa_handler = handle_sig;
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);

    unsigned int seq = 0;

    if (role == ROLE_PRODUCER) {

        srand((unsigned int)time(nullptr) ^ (unsigned int)getpid());

        while (keep_running) {

            struct shm_item it = {id, ++seq, 0, 0, rand() % 256};

            if (sem_wait(empty_boxes) == -1) break;

            if (sem_wait(mutex) == -1) {
                sem_post(empty_boxes);
                break;
            }

            int pos = shm->head;
            shm->buffer[pos] = it;
            shm->head = (shm->head + 1) % BUFFER_SIZE;

            sem_post(mutex);
            sem_post(heavy_boxes);

            printf("MPMC P %d (%d) pushed (%d, %u, %d, %u, %d) to box %d\n",
                   id, getpid(),
                   it.prod_id, it.prod_seq, it.cons_id, it.cons_seq, it.value,
                   pos);

            nanosleep(&delay_ts, nullptr);

        }

    } else {

        while (keep_running) {

            if (sem_wait(heavy_boxes) == -1) break;

            if (sem_wait(mutex) == -1) {
                sem_post(heavy_boxes);
                break;
            }

            int pos = shm->tail;
            shm->buffer[pos].cons_id = id;
            shm->buffer[pos].cons_seq = ++seq;
            struct shm_item it = shm->buffer[pos];
            shm->tail = (shm->tail + 1) % BUFFER_SIZE;

            sem_post(mutex);
            sem_post(empty_boxes);

            printf("MPMC C %d (%d) pulled (%d, %u, %d, %u, %d) from box %d\n",
                   id, getpid(),
                   it.prod_id, it.prod_seq, it.cons_id, it.cons_seq, it.value,
                   pos);

            nanosleep(&delay_ts, nullptr);
        }
    }

    sem_close(mutex);
    sem_close(empty_boxes);
    sem_close(heavy_boxes);

    munmap(shm, sizeof(*shm));

    printf("\n%s %d (pid = %d) processed %u items.\n",
           role == ROLE_PRODUCER ? "Producer" : "Consumer",
           id, getpid(), seq);

    return EXIT_SUCCESS;

}
