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
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>

#define FTOK_PATH   "/tmp"
#define FTOK_ID     207
#define BUFFER_SIZE 8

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

enum {
    SEM_MUTEX       = 0,
    SEM_EMPTY_BOXES = 1,
    SEM_HEAVY_BOXES = 2
};

union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

/*

struct sembuf {
    unsigned short int sem_num;
    short int sem_op;
    short int sem_flg;
};

*/

volatile sig_atomic_t keep_running = 1;

void handle_sig(int sig) {
    (void)sig;
    keep_running = 0;
}

int semop207(int semid, int idx1, short op1, int idx2, short op2) {
    struct sembuf ops[2] = {
        {idx1, op1, (idx1 == SEM_MUTEX) ? SEM_UNDO : 0},
        {idx2, op2, (idx2 == SEM_MUTEX) ? SEM_UNDO : 0}
    };

    if (semop(semid, ops, 2) == -1) {

        if (errno == EINTR) return -1;

        perror("semop");

        if (errno == EIDRM || errno == EINVAL) return -1;

        exit(EXIT_FAILURE);

    }

    return 0;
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

    key_t key = ftok(FTOK_PATH, FTOK_ID);
    if (key == -1) {
        perror("ftok");
        return EXIT_FAILURE;
    }

    if (role == ROLE_CREATOR) {

        int shmid = shmget(key, sizeof(struct shm_buffer), IPC_CREAT | IPC_EXCL | 0666);
        if (shmid == -1) {
            perror("MPMC shmget");
            return EXIT_FAILURE;
        }
        int semid = semget(key, 3, IPC_CREAT | IPC_EXCL | 0666);
        if (semid == -1) {
            perror("MPMC semget");
            return EXIT_FAILURE;
        }

        struct shm_buffer *shm = shmat(shmid, nullptr, 0);
        if (shm == (void *)-1) {
            perror("MPMC shmat");
            return EXIT_FAILURE;
        }
        memset(shm, 0, sizeof(*shm));
        shmdt(shm);

        unsigned short init_vals[3] = {1, BUFFER_SIZE, 0};
        union semun arg = { .array = init_vals };
        semctl(semid, 0, SETALL, arg);

        printf("System V IPC objects created: shmid = %d, semid = %d.\n", shmid, semid);

        return EXIT_SUCCESS;

    } else if (role == ROLE_REMOVER) {

        int shmid = shmget(key, 0, 0);
        int semid = semget(key, 0, 0);

        if (shmid != -1) shmctl(shmid, IPC_RMID, nullptr);
        if (semid != -1) semctl(semid, 0, IPC_RMID);

        printf("System V IPC objects removed: shmid = %d, semid = %d.\n", shmid, semid);

        return EXIT_SUCCESS;

    } else if (role == ROLE_STATUS) {

        int shmid = shmget(key, sizeof(struct shm_buffer), 0666);
        if (shmid == -1) {
            perror("MPMC shmget");
            return EXIT_FAILURE;
        }
        int semid = semget(key, 3, 0666);
        if (semid == -1) {
            perror("MPMC semget");
            return EXIT_FAILURE;
        }
        struct shm_buffer *shm = shmat(shmid, nullptr, 0);
        if (shm == (void *)-1) {
            perror("MPMC shmat");
            return EXIT_FAILURE;
        }

        struct sembuf lock_op   = {SEM_MUTEX, -1, SEM_UNDO};
        struct sembuf unlock_op = {SEM_MUTEX, +1, SEM_UNDO};

        if (semop(semid, &lock_op, 1) == -1) {
            perror("MPMC semop lock");
            return EXIT_FAILURE;
        }

        struct shm_buffer snap = *shm;
        shmdt(shm);

        unsigned short vals[3] = {0};
        union semun arg = { .array = vals };
        semctl(semid, 0, GETALL, arg);

        int wait_mutex = semctl(semid, SEM_MUTEX, GETNCNT);
        int wait_empty = semctl(semid, SEM_EMPTY_BOXES, GETNCNT);
        int wait_heavy = semctl(semid, SEM_HEAVY_BOXES, GETNCNT);

        semop(semid, &unlock_op, 1);

        printf("MPMC semid = %d\n\n", semid);

        printf("SEM_MUTEX = %d (waiting = %d)\n", vals[SEM_MUTEX], wait_mutex);
        printf("SEM_EMPTY_BOXES = %d (waiting = %d)\n", vals[SEM_EMPTY_BOXES], wait_empty);
        printf("SEM_HEAVY_BOXES = %d (waiting = %d)\n\n", vals[SEM_HEAVY_BOXES], wait_heavy);

        printf("MPMC shmid = %d\n\n", shmid);

        printf("head = %d\n", snap.head);
        printf("tail = %d\n\n", snap.tail);

        for (int i = 0; i < BUFFER_SIZE; ++i) {

            int offset = (i - snap.tail + BUFFER_SIZE) % BUFFER_SIZE;
            int is_heavy = (offset < vals[SEM_HEAVY_BOXES]);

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

    int shmid = shmget(key, sizeof(struct shm_buffer), 0666);
    int semid = semget(key, 3, 0666);
    if (shmid == -1 || semid == -1) {
        fprintf(stderr, "Error: IPC objects not found.\n");
        return EXIT_FAILURE;
    }

    struct shm_buffer *shm = shmat(shmid, nullptr, 0);
    if (shm == (void *)-1) {
        perror("shmat");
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

            if (semop207(semid, SEM_MUTEX, -1, SEM_EMPTY_BOXES, -1) == -1) {
                break;
            }

            int pos = shm->head;
            shm->buffer[pos] = it;
            shm->head = (shm->head + 1) % BUFFER_SIZE;

            semop207(semid, SEM_HEAVY_BOXES, +1, SEM_MUTEX, +1);

            printf("MPMC P %d (%d) pushed (%d, %u, %d, %u, %d) to box %d\n",
                   id, getpid(),
                   it.prod_id, it.prod_seq, it.cons_id, it.cons_seq, it.value,
                   pos);

            nanosleep(&delay_ts, nullptr);

        }

    } else {

        while (keep_running) {

            if (semop207(semid, SEM_MUTEX, -1, SEM_HEAVY_BOXES, -1) == -1) {
                break;
            }

            int pos = shm->tail;
            shm->buffer[pos].cons_id = id;
            shm->buffer[pos].cons_seq = ++seq;
            struct shm_item it = shm->buffer[pos];
            shm->tail = (shm->tail + 1) % BUFFER_SIZE;

            semop207(semid, SEM_EMPTY_BOXES, +1, SEM_MUTEX, +1);

            printf("MPMC C %d (%d) pulled (%d, %u, %d, %u, %d) from box %d\n",
                   id, getpid(),
                   it.prod_id, it.prod_seq, it.cons_id, it.cons_seq, it.value,
                   pos);

            nanosleep(&delay_ts, nullptr);

        }
    }

    shmdt(shm);

    printf("\n%s %d (pid = %d) processed %u items.\n",
           role == ROLE_PRODUCER ? "Producer" : "Consumer",
           id, getpid(), seq);

    return EXIT_SUCCESS;

}
