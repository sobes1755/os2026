/*

NAME

sync -- pthreads experimnet for producer-consumer problem
with single producer and single consumer and no buffer

SYNOPSIS

spsc

DESCRIPTION

The producer sends a message to the consumer,
waits for the consumer to read the message and sends the next message.
The consumer waits for the message from the producer,
reads the message and waits for the next message.

*/

#define _POSIX_C_SOURCE 200112L // Should be >= 200112L for strerror_r.

#include "gettime.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <assert.h>

static enum {READY_TO_WRITE, READY_TO_READ} state = READY_TO_WRITE;
static char nobuffer = {};
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

static void
exit_on_pthread_error(int rc, const char *msg)
{
    char str[256];
    strerror_r(rc, str, sizeof(str));
    fprintf(stderr, "Error. %s (rc = %d, str = '%s')\n", msg, rc, str);
    exit(EXIT_FAILURE);
}

void
spsc_sync_send(char msg)
{
    int rc;

    if ((rc = pthread_mutex_lock(&mutex)) != 0) {
        exit_on_pthread_error(rc, "Send: pthread_mutex_lock failed");
    }

    while (state != READY_TO_WRITE) {
        if ((rc = pthread_cond_wait(&cond, &mutex)) != 0) {
            exit_on_pthread_error(rc, "Send: pthread_cond_wait failed");
        }
    }

    nobuffer = msg;
    printf("Producer: message '%c' at %f s sent.\n", msg, gettime_monotonic());
    state = READY_TO_READ;

    if ((rc = pthread_mutex_unlock(&mutex)) != 0) {
        exit_on_pthread_error(rc, "Send: pthread_mutex_unlock failed");
    }

    if ((rc = pthread_cond_signal(&cond)) != 0) {
        exit_on_pthread_error(rc, "Send: pthread_cond_signal failed");
    }

    return;
}

char
spsc_sync_recv(void)
{
    int rc;

    if ((rc = pthread_mutex_lock(&mutex)) != 0) {
        exit_on_pthread_error(rc, "Recv: pthread_mutex_lock failed");
    }

    while (state != READY_TO_READ) {
        if ((rc = pthread_cond_wait(&cond, &mutex)) != 0) {
            exit_on_pthread_error(rc, "Recv: pthread_cond_wait failed");
        }
    };

    char msg = nobuffer;
    printf("Consumer: message '%c' at %f s received.\n", msg, gettime_monotonic());
    state = READY_TO_WRITE;

    if ((rc = pthread_mutex_unlock(&mutex)) != 0) {
        exit_on_pthread_error(rc, "Recv: pthread_mutex_unlock failed");
    }

    if ((rc = pthread_cond_signal(&cond)) != 0) {
        exit_on_pthread_error(rc, "Recv: pthread_cond_signal failed");
    }

    return msg;
}

void *
p_start(void *)
{
    for (char i = 'A'; i <= 'Z'; ++i) {
        char msg = i;
        spsc_sync_send(msg);
    }

    return nullptr;
}

void *
c_start(void *)
{
    for (char i = 'A'; i <= 'Z'; ++i) {    
        char msg = spsc_sync_recv();
        assert(i == msg);
    }

    return nullptr;
}

int
main(void)
{
    pthread_t p;  // producer
    pthread_t c;  // consumer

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
