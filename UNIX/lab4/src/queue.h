#ifndef QUEUE_H
#define QUEUE_H

#include <amqp.h>

#define QUEUE_NAME "primes"

amqp_connection_state_t queue_open(void);
void queue_close(amqp_connection_state_t conn);
int queue_publish(amqp_connection_state_t conn, const char *text);

#endif
