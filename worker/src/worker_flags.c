#include "Include/worker_flags.h"

static int connections_error = 0;
static int query_exit = 0;
static int desalojo = 0;
static int query_control_disconnected = 0;

int get_connections_status() {
    return connections_error;
}

void set_connections_status(int status) {
    connections_error = status;
}

int get_query_exit_status() {
    return query_exit;
}

void set_query_exit_status(int status) {
    query_exit = status;
}

int get_desalojo_status() {
    return desalojo;
}

void set_desalojo_status(int status) {
    desalojo = status;
}
int get_query_control_disconnected_status() {
    return query_control_disconnected;
}
void set_query_control_disconnected_status(int status) {
    query_control_disconnected = status;
}

