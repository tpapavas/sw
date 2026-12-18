/* TEMPORARY stubs for the pthread functions, so that kumd links. Threads do not work yet.
 *
 * newlib's <pthread.h> declares these functions, but no library defines them.
 *   - Locks, and signals to a condition: succeed and do nothing. Correct as long as there is only one thread.
 *   - Creating, joining or waiting for another thread: cannot work, so they say so and end the program. Returning an
 *     error instead would leave kumd waiting forever (Runtime::initEMU loops until the emulator thread answers).
 *
 * By default kumd is built without its emulator thread (NO_THREADS=1, see ../../Makefile), so it only calls the first
 * group. With NO_THREADS=0 it creates the thread and stops here.
 */
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>

static void no_threads(const char *name)
{
    printf("[kumd stub] %s(): threads are not implemented bare-metal, stopping\n", name);
    exit(EXIT_FAILURE);
}

int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *a) { (void)m; (void)a; return 0; }
int pthread_mutex_destroy(pthread_mutex_t *m) { (void)m; return 0; }
int pthread_mutex_lock(pthread_mutex_t *m) { (void)m; return 0; }
int pthread_mutex_unlock(pthread_mutex_t *m) { (void)m; return 0; }

int pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *a) { (void)c; (void)a; return 0; }
int pthread_cond_destroy(pthread_cond_t *c) { (void)c; return 0; }
int pthread_cond_signal(pthread_cond_t *c) { (void)c; return 0; }
int pthread_cond_broadcast(pthread_cond_t *c) { (void)c; return 0; }
int sched_yield(void) { return 0; }

int pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*start)(void *), void *arg)
{
    (void)t;
    (void)a;
    (void)start;
    (void)arg;
    no_threads("pthread_create");
    return -1;
}

int pthread_join(pthread_t t, void **result)
{
    (void)t;
    (void)result;
    no_threads("pthread_join");
    return -1;
}

int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m)
{
    (void)c;
    (void)m;
    no_threads("pthread_cond_wait");
    return -1;
}
