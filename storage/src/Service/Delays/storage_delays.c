#include "../../Include/storage_delays.h"
#include "../../Include/storage_config.h"
#include <unistd.h>

void aplicar_retardo_operacion(void)
{
    if (config != NULL && config->retardo_operacion > 0)
    {
        usleep((useconds_t)config->retardo_operacion * 1000);
    }
}

void aplicar_retardo_acceso_bloque(void)
{
    if (config != NULL && config->retardo_acceso_bloque > 0)
    {
        usleep((useconds_t)config->retardo_acceso_bloque * 1000);
    }
}

