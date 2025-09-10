#include "Include/query_control_config.h"
#include "Include/Communication/query_control_connection.h"
#include "Include/Communication/query_control_communication_handler.h"
#include <commons/log.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    // Validar argumentos según consigna: ./bin/query [archivo_config] [archivo_query] [prioridad]
    // if (argc != 4) {
    //     printf("Uso: %s [archivo_config] [archivo_query] [prioridad]\n", argv[0]);
    //     return EXIT_FAILURE;
    // }

//    char* config_path = argv[1];
//    char* query_path = argv[2];
//    int prioridad = atoi(argv[3]);

    char* config_path = "src/Config/query_control.config";
    char* query_path = "src/Config/query/query_example.config";
    int prioridad = 2;

    // Validar prioridad
    if (prioridad < 0) {
        printf("Error: La prioridad debe ser un valor numérico mayor o igual a 0\n");
        return EXIT_FAILURE;
    }

    // Crear logger
    t_log* logger = log_create("Query_Control.log", "Query_Control", 1, LOG_LEVEL_TRACE);
    if (logger == NULL) {
        perror("Error al crear el logger");
        return EXIT_FAILURE;
    }

    log_info(logger, "Iniciando Query Control");
    log_info(logger, "Query: %s, Prioridad: %d", query_path, prioridad);

    // Cargar configuración
    t_query_control_config* config = leer_config_query_control(config_path, logger);
    if (config == NULL) {
        log_error(logger, "Error al cargar la configuración del query control");
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Inicializar conexión con Master
    t_query_control_connection* connection = query_control_init_connection(
        config->ip_master,
        config->puerto_master,
        query_path,
        prioridad,
        logger
    );

    if (connection == NULL) {
        log_error(logger, "Error al inicializar conexión con Master");
        destruir_config_query_control(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Enviar query al Master
    if (query_control_send_query(connection) != 0) {
        log_error(logger, "Error al enviar query al Master");
        query_control_close_connection(connection);
        destruir_config_query_control(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_info(logger, "Query enviada exitosamente, esperando respuestas del Master...");

    // Esperar mensajes del Master
    query_control_wait_for_messages(connection);

    log_info(logger, "Query Control finalizando");

    // Limpiar recursos
    query_control_close_connection(connection);
    destruir_config_query_control(config);
    log_destroy(logger);

    return 0;
}
