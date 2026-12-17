#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>
#include "queue.h"

static volatile sig_atomic_t stop = 0;

static void on_signal(int signal_number)
{
    stop = 1;
}

static long count_primes(long n)
{
    char *composite = calloc(n + 1, 1);
    long count = 0;
    for (long i = 2; i <= n; i++) {
        if (composite[i])
            continue;
        count++;
        for (long j = i * i; j <= n; j += i)
            composite[j] = 1;
    }
    free(composite);
    return count;
}

int main(void)
{
    char host[64];
    gethostname(host, sizeof(host));
    setvbuf(stdout, NULL, _IOLBF, 0);

    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_handler = on_signal;
    sigemptyset(&action.sa_mask);
    sigaction(SIGTERM, &action, NULL);
    sigaction(SIGINT, &action, NULL);

    amqp_connection_state_t conn = queue_open();
    if (conn == NULL) {
        fprintf(stderr, "cannot connect to broker\n");
        return 1;
    }

    amqp_basic_qos(conn, 1, 0, 1, 0);
    amqp_basic_consume(conn, 1, amqp_cstring_bytes(QUEUE_NAME),
                       amqp_empty_bytes, 0, 0, 0, amqp_empty_table);
    if (amqp_get_rpc_reply(conn).reply_type != AMQP_RESPONSE_NORMAL) {
        fprintf(stderr, "cannot start consuming\n");
        return 1;
    }
    printf("worker %s: ready\n", host);

    while (!stop) {
        amqp_envelope_t envelope;
        struct timeval timeout = { 1, 0 };
        amqp_maybe_release_buffers(conn);
        amqp_rpc_reply_t reply = amqp_consume_message(conn, &envelope, &timeout, 0);

        if (reply.reply_type == AMQP_RESPONSE_LIBRARY_EXCEPTION &&
            reply.library_error == AMQP_STATUS_TIMEOUT)
            continue;
        if (reply.reply_type != AMQP_RESPONSE_NORMAL)
            break;

        char text[64];
        size_t length = envelope.message.body.len;
        if (length >= sizeof(text))
            length = sizeof(text) - 1;
        memcpy(text, envelope.message.body.bytes, length);
        text[length] = 0;

        unsigned long id;
        long n;
        if (sscanf(text, "%lu %ld", &id, &n) == 2) {
            printf("worker %s: job %lu started\n", host, id);
            sleep(2);
            printf("worker %s: job %lu done, primes up to %ld: %ld\n",
                   host, id, n, count_primes(n));
        }
        amqp_basic_ack(conn, 1, envelope.delivery_tag, 0);
        amqp_destroy_envelope(&envelope);
    }

    printf("worker %s: stopped\n", host);
    queue_close(conn);
    return 0;
}
