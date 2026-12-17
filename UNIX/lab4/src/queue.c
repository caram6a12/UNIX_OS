#include <stdlib.h>
#include <amqp.h>
#include <amqp_tcp_socket.h>
#include <amqp_framing.h>
#include "queue.h"

static int succeeded(amqp_connection_state_t conn)
{
    return amqp_get_rpc_reply(conn).reply_type == AMQP_RESPONSE_NORMAL;
}

amqp_connection_state_t queue_open(void)
{
    const char *user = getenv("BROKER_USER");
    const char *pass = getenv("BROKER_PASS");
    if (user == NULL || pass == NULL)
        return NULL;

    amqp_connection_state_t conn = amqp_new_connection();
    amqp_socket_t *socket = amqp_tcp_socket_new(conn);
    if (socket == NULL || amqp_socket_open(socket, "rabbitmq", 5672) != AMQP_STATUS_OK)
        goto fail;

    amqp_rpc_reply_t login = amqp_login(conn, "/", 0, 131072, 0,
                                        AMQP_SASL_METHOD_PLAIN, user, pass);
    if (login.reply_type != AMQP_RESPONSE_NORMAL)
        goto fail;

    amqp_channel_open(conn, 1);
    if (!succeeded(conn))
        goto fail;

    amqp_queue_declare(conn, 1, amqp_cstring_bytes(QUEUE_NAME),
                       0, 1, 0, 0, amqp_empty_table);
    if (!succeeded(conn))
        goto fail;
    return conn;

fail:
    amqp_destroy_connection(conn);
    return NULL;
}

void queue_close(amqp_connection_state_t conn)
{
    amqp_channel_close(conn, 1, AMQP_REPLY_SUCCESS);
    amqp_connection_close(conn, AMQP_REPLY_SUCCESS);
    amqp_destroy_connection(conn);
}

int queue_publish(amqp_connection_state_t conn, const char *text)
{
    amqp_basic_properties_t props;
    props._flags = AMQP_BASIC_CONTENT_TYPE_FLAG | AMQP_BASIC_DELIVERY_MODE_FLAG;
    props.content_type = amqp_cstring_bytes("text/plain");
    props.delivery_mode = 2;

    int status = amqp_basic_publish(conn, 1, amqp_empty_bytes,
                                    amqp_cstring_bytes(QUEUE_NAME),
                                    0, 0, &props, amqp_cstring_bytes(text));
    return status == AMQP_STATUS_OK;
}
