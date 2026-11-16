/*

NAME

mpmc -- pthreads experiment for multiple producers and multiple consumers
problem using POSIX semaphores and a circular buffer

SYNOPSIS

mpmc

DESCRIPTION

Multiple producers send messages to the circular buffer,
blocking automatically when no free space is available.
Multiple consumers read messages from the circular buffer,
and block automatically when the buffer is empty.
Thread termination is handled via a poison pill approach.

*/

#define _POSIX_C_SOURCE 200112L // Required for strerror_r and POSIX semaphores

#include "gettime.h"

#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>

enum { 
    BUFFER_SIZE = 8,
    NUM_PRODUCERS = 4,
    NUM_CONSUMERS = 4
};

static char buffer[BUFFER_SIZE];
static int head = 0;
static int tail = 0;
static int count = 0;

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static sem_t sem_free_space;      
static sem_t sem_items_available; 

static void
exit_on_pthread_error(const int rc, const char *msg)
{
    char str[256];
    strerror_r(rc, str, sizeof(str));
    fprintf(stderr, "Fatal Pthread Error. %s (rc = %d, str = '%s')\n", msg, rc, str);
    exit(EXIT_FAILURE);
}

static void
exit_on_sem_error(const int err, const char *msg)
{
    char str[256];
    strerror_r(err, str, sizeof(str)); 
    fprintf(stderr, "Fatal Semaphore Error. %s (errno = %d, str = %s)\n", msg, err, str);
    exit(EXIT_FAILURE);
}

void
mpmc_send(const char msg)
{
    int rc;

    if (sem_wait(&sem_free_space) != 0) {
        exit_on_sem_error(errno, "Send: sem_wait failed");
    }

    if ((rc = pthread_mutex_lock(&mutex)) != 0) {
        exit_on_pthread_error(rc, "Send: pthread_mutex_lock failed");
    }

    buffer[tail] = msg;
    tail = (tail + 1) % BUFFER_SIZE;
    ++count;

    if (msg != '\0') {
        printf("Producer [%lu]: message '%c' at %f s sent (buffer usage: %d/%d).\n", 
               (unsigned long)pthread_self(), msg, gettime_monotonic(), count, BUFFER_SIZE);
    } else {
        printf("Producer [%lu]: sent POISON PILL at %f s (buffer usage: %d/%d).\n", 
               (unsigned long)pthread_self(), gettime_monotonic(), count, BUFFER_SIZE);
    }

    if ((rc = pthread_mutex_unlock(&mutex)) != 0) {
        exit_on_pthread_error(rc, "Send: pthread_mutex_unlock failed");
    }

    if (sem_post(&sem_items_available) != 0) {
        exit_on_sem_error(errno, "Send: sem_post failed");
    }
}

char
mpmc_recv(void)
{
    int rc;
    char msg;

    if (sem_wait(&sem_items_available) != 0) {
        exit_on_sem_error(errno, "Recv: sem_wait failed");
    }

    if ((rc = pthread_mutex_lock(&mutex)) != 0) {
        exit_on_pthread_error(rc, "Recv: pthread_mutex_lock failed");
    }

    msg = buffer[head];
    head = (head + 1) % BUFFER_SIZE;
    --count;

    if (msg != '\0') {
        printf("Consumer [%lu]: message '%c' at %f s received (buffer usage: %d/%d).\n", 
               (unsigned long)pthread_self(), msg, gettime_monotonic(), count, BUFFER_SIZE);
    } else {
        printf("Consumer [%lu]: received POISON PILL at %f s (buffer usage: %d/%d).\n", 
               (unsigned long)pthread_self(), gettime_monotonic(), count, BUFFER_SIZE);
    }

    if ((rc = pthread_mutex_unlock(&mutex)) != 0) {
        exit_on_pthread_error(rc, "Recv: pthread_mutex_unlock failed");
    }

    if (sem_post(&sem_free_space) != 0) {
        exit_on_sem_error(errno, "Recv: sem_post failed");
    }

    return msg;
}

void *
p_start(void *arg)
{
    (void)arg;
    for (char i = 'A'; i <= 'Z'; ++i) {
        mpmc_send(i);
    }
    return nullptr;
}

void *
c_start(void *arg)
{
    (void)arg;
    for (;;) {    
        char msg = mpmc_recv();
        
        if (msg == '\0') { 
            mpmc_send('\0'); 
            break;
        }
        
        assert('A' <= msg && msg <= 'Z'); 
    }
    return nullptr;
}

int
main(void)
{
    pthread_t producers[NUM_PRODUCERS];
    pthread_t consumers[NUM_CONSUMERS];

    int rc;

    if (sem_init(&sem_free_space, 0, BUFFER_SIZE) != 0) {
        exit_on_sem_error(errno, "Main: sem_init free_space failed");
    }
    if (sem_init(&sem_items_available, 0, 0) != 0) {
        exit_on_sem_error(errno, "Main: sem_init items_available failed");
    }

    for (int i = 0; i < NUM_PRODUCERS; ++i) {
        if ((rc = pthread_create(&producers[i], nullptr, p_start, nullptr)) != 0) {
            exit_on_pthread_error(rc, "Main: pthread_create (producer) failed");
        }
    }

    for (int i = 0; i < NUM_CONSUMERS; ++i) {
        if ((rc = pthread_create(&consumers[i], nullptr, c_start, nullptr)) != 0) {
            exit_on_pthread_error(rc, "Main: pthread_create (consumer) failed");
        }
    }

    for (int i = 0; i < NUM_PRODUCERS; ++i) {
        if ((rc = pthread_join(producers[i], nullptr)) != 0) {
            exit_on_pthread_error(rc, "Main: pthread_join (producer) failed");
        }
    }

    printf("Producers joined the majority.\n");

    mpmc_send('\0'); 

    for (int i = 0; i < NUM_CONSUMERS; ++i) {
        if ((rc = pthread_join(consumers[i], nullptr)) != 0) {
            exit_on_pthread_error(rc, "Main: pthread_join (consumer) failed");
        }
    }

    printf("Consumers joined the majority.\n");

    sem_destroy(&sem_free_space);
    sem_destroy(&sem_items_available);

    return EXIT_SUCCESS;
}
