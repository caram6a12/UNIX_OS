#include <microhttpd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "queue.h"

static unsigned long next_job = 1;

static enum MHD_Result answer(struct MHD_Connection *connection, unsigned int code, const char *text)
{
    struct MHD_Response *response =
        MHD_create_response_from_buffer(strlen(text), (void *)text, MHD_RESPMEM_MUST_COPY);
    enum MHD_Result result = MHD_queue_response(connection, code, response);
    MHD_destroy_response(response);
    return result;
}

static enum MHD_Result handle(void *cls, struct MHD_Connection *connection,
                              const char *url, const char *method, const char *version,
                              const char *upload_data, size_t *upload_data_size,
                              void **con_cls)
{
    if (strcmp(method, "GET") != 0)
        return answer(connection, MHD_HTTP_METHOD_NOT_ALLOWED, "GET only\n");

    const char *value = MHD_lookup_connection_value(connection, MHD_GET_ARGUMENT_KIND, "n");
    long n = value ? atol(value) : 0;
    if (n < 1 || n > 5000000)
        return answer(connection, MHD_HTTP_BAD_REQUEST, "use /?n=1..5000000\n");

    amqp_connection_state_t conn = queue_open();
    if (conn == NULL)
        return answer(connection, MHD_HTTP_SERVICE_UNAVAILABLE, "broker is unavailable\n");

    char job[64], reply[64];
    unsigned long id = next_job++;
    snprintf(job, sizeof(job), "%lu %ld", id, n);
    int sent = queue_publish(conn, job);
    queue_close(conn);

    if (!sent)
        return answer(connection, MHD_HTTP_SERVICE_UNAVAILABLE, "cannot send the job\n");
    snprintf(reply, sizeof(reply), "job %lu accepted\n", id);
    return answer(connection, MHD_HTTP_OK, reply);
}

int main(void)
{
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGTERM);
    sigprocmask(SIG_BLOCK, &set, NULL);

    struct MHD_Daemon *daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD, 8080,
                                                 NULL, NULL, &handle, NULL, MHD_OPTION_END);
    if (daemon == NULL) {
        fprintf(stderr, "cannot start http server\n");
        return 1;
    }

    int signal_number;
    sigwait(&set, &signal_number);
    MHD_stop_daemon(daemon);
    return 0;
}
