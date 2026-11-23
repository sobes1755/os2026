#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <signal.h>

static inline bool is_vowel(const char c) {
    return c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U'
        || c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u';
}

static inline bool is_consonant(const char c) {
    return !is_vowel(c);
}

static inline bool is_even(const int n) {
    return (n % 2) == 0;
}

static inline bool is_odd(const int n) {
    return !is_even(n);
}

static inline double get_pi(void) {
    return acos(-1.0);
}

static inline double get_e(void) {
    return exp(1.0);
}

static void frame_with_double(void) {
    const double my_e = get_e();
    const double my_pi = get_pi();

    printf("frame_with_double: my_e = %.15f, my_pi = %.15f...\n",
           my_e, my_pi);

    printf("JACKPOT! Calling abort()...\n");
    abort();
}

static void frame_with_int(void) {
    const int my_int = rand() % 10;

    printf("frame_with_int: my_int = %d\n", my_int);

    if (is_odd(my_int)) {
        raise(SIGABRT);  // Aborts if odd
    }

    frame_with_double();
}

static void frame_with_char(void) {
    const int my_char_id = rand() % 52;  // 0..25 for 'A'..'Z', 26..51 for 'a'..'z'
    const char my_char = (my_char_id < 26) ? ('A' + my_char_id) : ('a' + (my_char_id - 26));

    printf("frame_with_char: my_char = '%c'\n", my_char);

    assert(is_consonant(my_char));  // Aborts if vowel

    frame_with_int();
}

int main(void) {
    srand((unsigned int)time(NULL));
    frame_with_char();

    return EXIT_SUCCESS;
}
