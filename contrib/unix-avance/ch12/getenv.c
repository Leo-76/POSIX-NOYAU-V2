/* Fig 12.11-12.13: getenv, from non reentrant to thread-safe */
#include "apue.h"
#include <pthread.h>
extern char **environ;
static pthread_mutex_t env_mutex;
static pthread_once_t once = PTHREAD_ONCE_INIT, keyonce = PTHREAD_ONCE_INIT;
static pthread_key_t key;

static void env_init(void)
{
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&env_mutex, &a);
    pthread_mutexattr_destroy(&a);
}
static const char *lookup(const char *name)
{
    size_t len = strlen(name);
    for (char **e = environ; *e; e++)
        if (strncmp(name, *e, len) == 0 && (*e)[len] == '=')
            return *e + len + 1;
    return NULL;
}
/* reentrant: the caller supplies the buffer */
static int my_getenv_r(const char *name, char *buf, size_t size)
{
    pthread_once(&once, env_init);
    pthread_mutex_lock(&env_mutex);
    const char *v = lookup(name);
    int rc = v == NULL ? ENOENT : strlen(v) >= size ? ENOSPC : 0;
    if (rc == 0)
        strcpy(buf, v);
    pthread_mutex_unlock(&env_mutex);
    return rc;
}
/* same interface as getenv, with one buffer per thread */
static void make_key(void) { pthread_key_create(&key, free); }
static char *my_getenv(const char *name)
{
    pthread_once(&keyonce, make_key);
    char *buf = pthread_getspecific(key);
    if (buf == NULL) {
        buf = malloc(MAXLINE);
        if (buf == NULL || pthread_setspecific(key, buf) != 0) {
            free(buf);
            return NULL;
        }
    }
    return my_getenv_r(name, buf, MAXLINE) == 0 ? buf : NULL;
}
static void *fn(void *arg)
{
    for (int i = 0; i < 10000; i++) {
        char *v = my_getenv(arg);
        if (v == NULL || strcmp(v, arg) != 0)
            err_quit("wrong value");
    }
    return NULL;
}
int main(void)
{
    setenv("AAA", "AAA", 1);
    setenv("BBB", "BBB", 1);
    pthread_t a, b;
    pthread_create(&a, NULL, fn, "AAA");
    pthread_create(&b, NULL, fn, "BBB");
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    puts("ok");
    return 0;
}
