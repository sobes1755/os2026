/*

NAME

async -- pthreads experimnet for producer-consumer problem
with single producer and single consumer and circular buffer

SYNOPSIS

async

DESCRIPTION

The producer sends messages to the circular buffer,
and blocks only when the buffer is full.
The consumer reads messages from the circular buffer,
and blocks only when the buffer is empty.

*/

#define _POSIX_C_SOURCE 200112L // Should be >= 200112L for strerror_r.

#include "gettime.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

enum { BUFFER_SIZE = 8 };

static char buffer[BUFFER_SIZE];
static int head = 0;  // head for consumer
static int tail = 0;  // tail for producer
static int count = 0;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond_not_full = PTHREAD_COND_INITIALIZER;  // condvar for producer
static pthread_cond_t cond_not_empty = PTHREAD_COND_INITIALIZER;  // condvar for consumer

static void
exit_on_pthread_error(int rc, const char *msg)
{
    char str[256];
    strerror_r(rc, str, sizeof(str));
    fprintf(stderr, "Error. %s (rc = %d, str = '%s')\n", msg, rc, str);
    exit(EXIT_FAILURE);
}


void
spsc_async_send(char msg)
{
    int rc;

    if ((rc = pthread_mutex_lock(&mutex)) != 0) {
        exit_on_pthread_error(rc, "Send: pthread_mutex_lock failed");
    }

    while (count == BUFFER_SIZE) {
        if ((rc = pthread_cond_wait(&cond_not_full, &mutex)) != 0) {
            exit_on_pthread_error(rc, "Send: pthread_cond_wait failed");
        }
    }

    buffer[tail] = msg;
    tail = (tail + 1) % BUFFER_SIZE;
    ++count;

    printf("Producer: message '%c' at %f s sent (buffer usage: %d/%d).\n", msg, gettime_monotonic(), count, BUFFER_SIZE);

    if ((rc = pthread_mutex_unlock(&mutex)) != 0) {
        exit_on_pthread_error(rc, "Send: pthread_mutex_unlock failed");
    }

    if ((rc = pthread_cond_signal(&cond_not_empty)) != 0) {
        exit_on_pthread_error(rc, "Send: pthread_cond_signal failed");
    }
}

char
spsc_async_recv(void)
{
    int rc;

    if ((rc = pthread_mutex_lock(&mutex)) != 0) {
        exit_on_pthread_error(rc, "Recv: pthread_mutex_lock failed");
    }

    while (count == 0) {
        if ((rc = pthread_cond_wait(&cond_not_empty, &mutex)) != 0) {
            exit_on_pthread_error(rc, "Recv: pthread_cond_wait failed");
        }
    }

    char msg = buffer[head];
    head = (head + 1) % BUFFER_SIZE;
    --count;

    printf("Consumer: message '%c' at %f s received (buffer usage: %d/%d).\n", msg, gettime_monotonic(), count, BUFFER_SIZE);

    if ((rc = pthread_mutex_unlock(&mutex)) != 0) {
        exit_on_pthread_error(rc, "Recv: pthread_mutex_unlock failed");
    }

    // Ѕуфер теперь гарантированно не полон Ч будим производител€
    if ((rc = pthread_cond_signal(&cond_not_full)) != 0) {
        exit_on_pthread_error(rc, "Recv: pthread_cond_signal failed");
    }

    return msg;
}

void *
p_start(void *)
{
    for (char i = 'A'; i <= 'Z'; ++i) {
        char msg = i;
        spsc_async_send(msg);
    }

    return nullptr;
}

void *
c_start(void *)
{
    for (char i = 'A'; i <= 'Z'; ++i) {    
        char msg = spsc_async_recv();
        assert(i == msg);
    }

    return nullptr;
}

int
main(void)
{
    pthread_t p;
    pthread_t c;

    int rc;

    if ((rc = pthread_create(&p, nullptr, p_start, nullptr)) != 0) {
        exit_on_pthread_error(rc, "Main: pthread_create (producer) failed");
    }
    if ((rc = pthread_create(&c, nullptr, c_start, nullptr)) != 0) {
        exit_on_pthread_error(rc, "Main: pthread_create (consumer) failed");
    }

    if ((rc = pthread_join(c, nullptr)) != 0) {
        exit_on_pthread_error(rc, "Main: pthread_join (consumer) failed");
    }
    if ((rc = pthread_join(p, nullptr)) != 0) {
        exit_on_pthread_error(rc, "Main: pthread_join (producer) failed");
    }

    return EXIT_SUCCESS;
}
