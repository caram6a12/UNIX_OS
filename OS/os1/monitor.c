#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define COUNT 5

typedef struct {
    int id;
    char text[32];
} Event;

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t condition = PTHREAD_COND_INITIALIZER;
static int ready = 0;
static int stopping = 0;
static Event *data = NULL;

static void *producer(void *arg)
{
    int i = 1;
    while (i <= COUNT) {
        sleep(1);
        pthread_mutex_lock(&mutex);
        if (ready) {
            pthread_mutex_unlock(&mutex);
            continue;
        }
        Event *e = malloc(sizeof(Event));
        e->id = i;
        snprintf(e->text, sizeof(e->text), "event #%d", i);
        data = e;
        ready = 1;
        printf("Поставщик: отправлено %s\n", e->text);
        pthread_cond_signal(&condition);
        pthread_mutex_unlock(&mutex);
        i++;
    }
    pthread_mutex_lock(&mutex);
    stopping = 1;
    pthread_cond_broadcast(&condition);
    pthread_mutex_unlock(&mutex);
    return NULL;
}

static void *consumer(void *arg)
{
    pthread_mutex_lock(&mutex);
    for (;;) {
        while (!ready && !stopping)
            pthread_cond_wait(&condition, &mutex);
        if (!ready)
            break;
        Event *e = data;
        data = NULL;
        ready = 0;
        printf("Потребитель: получено %s\n", e->text);
        free(e);
    }
    pthread_mutex_unlock(&mutex);
    return NULL;
}

int main(void)
{
    pthread_t p, c;
    pthread_create(&c, NULL, consumer, NULL);
    pthread_create(&p, NULL, producer, NULL);
    pthread_join(p, NULL);
    pthread_join(c, NULL);
    pthread_cond_destroy(&condition);
    pthread_mutex_destroy(&mutex);
    return 0;
}
