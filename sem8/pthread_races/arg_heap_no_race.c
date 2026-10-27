/*

NAME

arg_heap_no_race -- example of data passing to and from threads using structs within process heap

SYNOPSIS

Usage: ./arg_value_no_race num_threads

DESCRIPTION

Demonstrates data passing to and from threads using structs within process heap.

*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>

typedef struct Thread_data
{
    long input;
    long output;
} Thread_data;

void *
thread_start(void *ptr)
{
    auto data = (Thread_data *) ptr;
    printf("Thread input: %ld\n", data->input);
    data->output = -data->input;
    return nullptr;
}

int
main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s num_threads\n", argv[0]);
        return EXIT_FAILURE;
    }

    errno = 0;
    char *endptr = nullptr;
    long num_threads = strtol(argv[1], &endptr, 10);

    if (errno == ERANGE || endptr == argv[1] || *endptr != '\0' || num_threads < 1) {
        fprintf(stderr, "Invalid or unsafe quantity of threads: %s.\n", argv[1]);
        return EXIT_FAILURE;
    }

    pthread_t *thread = (pthread_t *) calloc(num_threads, sizeof(*thread));

    if (thread == nullptr) {
        fprintf(stderr, "Allocation failed for thread descriptors: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    Thread_data *thread_data = (Thread_data *) calloc(num_threads, sizeof(*thread_data));

    if (thread_data == nullptr) {
        fprintf(stderr, "Allocation failed for thread data structs: %s\n", strerror(errno));
        free(thread);
        return EXIT_FAILURE;
    }

    for (long i = 0; i < num_threads; ++i) {
        thread_data[i].input = i;

        int create_rc = pthread_create(&thread[i], nullptr, thread_start, &thread_data[i]);

        if (create_rc != 0) {
            fprintf(stderr, "Failed to create thread %ld: %s.\n", i, strerror(create_rc));
            exit(EXIT_FAILURE);
        }
    }

    for (long i = 0; i < num_threads; ++i) {
        int join_rc = pthread_join(thread[i], nullptr);

        if (join_rc != 0) {
            fprintf(stderr, "Error joining thread %ld: %s.\n", i, strerror(join_rc));
            exit(EXIT_FAILURE);
        }

        printf("Thread output: %ld\n", thread_data[i].output);
    }

    free(thread_data);
    free(thread);

    return EXIT_SUCCESS;
}
