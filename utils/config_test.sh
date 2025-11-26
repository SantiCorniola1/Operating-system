# Rutas a los archivos de configuración
MASTER="/home/utnso/tp-2025-2c-LosPesimistasYSanti/master/src/Config/master.config"
WORKER="/home/utnso/tp-2025-2c-LosPesimistasYSanti/worker/src/Config/worker.config"
STORAGE="/home/utnso/tp-2025-2c-LosPesimistasYSanti/storage/src/Config/storage.config"

# Validar argumento
if [ -z "$1" ]; then
    echo "Uso: $0 <numero_de_prueba>"
    exit 1
fi

# Configurar según número de prueba
case "$1" in
  1)
    # Prueba Planificación
    echo "Aplicando configuración para prueba 1: Prueba Planificación"
    sed -i 's/^ALGORITMO_PLANIFICACION=.*/ALGORITMO_PLANIFICACION=FIFO/' "$MASTER"
    sed -i 's/^TIEMPO_AGING=.*/TIEMPO_AGING=5000/' "$MASTER"

    sed -i 's/^TAM_MEMORIA=.*/TAM_MEMORIA=1024/' "$WORKER"
    sed -i 's/^RETARDO_MEMORIA=.*/RETARDO_MEMORIA=500/' "$WORKER"
    sed -i 's/^ALGORITMO_REEMPLAZO=.*/ALGORITMO_REEMPLAZO=LRU/' "$WORKER"

    sed -i 's/^RETARDO_OPERACION=.*/RETARDO_OPERACION=250/' "$STORAGE"
    sed -i 's/^RETARDO_ACCESO_BLOQUE=.*/RETARDO_ACCESO_BLOQUE=250/' "$STORAGE"
    sed -i 's/^FRESH_START=.*/FRESH_START=TRUE/' "$STORAGE"

    ;;
  2)
    # Prueba Memoria Worker
    echo "Aplicando configuración para prueba 2: Prueba Memoria Worker"
    sed -i 's/^ALGORITMO_PLANIFICACION=.*/ALGORITMO_PLANIFICACION=FIFO/' "$MASTER"
    sed -i 's/^TIEMPO_AGING=.*/TIEMPO_AGING=0/' "$MASTER"

    sed -i 's/^TAM_MEMORIA=.*/TAM_MEMORIA=48/' "$WORKER"
    sed -i 's/^RETARDO_MEMORIA=.*/RETARDO_MEMORIA=250/' "$WORKER"
    sed -i 's/^ALGORITMO_REEMPLAZO=.*/ALGORITMO_REEMPLAZO=CLOCK-M/' "$WORKER"

    sed -i 's/^RETARDO_OPERACION=.*/RETARDO_OPERACION=500/' "$STORAGE"
    sed -i 's/^RETARDO_ACCESO_BLOQUE=.*/RETARDO_ACCESO_BLOQUE=500/' "$STORAGE"
    sed -i 's/^FRESH_START=.*/FRESH_START=FALSE/' "$STORAGE"
    ;;
  3)
    # Prueba Errores
    echo "Aplicando configuración para prueba 3: Prueba Errores"
    sed -i 's/^ALGORITMO_PLANIFICACION=.*/ALGORITMO_PLANIFICACION=FIFO/' "$MASTER"
    sed -i 's/^TIEMPO_AGING=.*/TIEMPO_AGING=0/' "$MASTER"

    sed -i 's/^TAM_MEMORIA=.*/TAM_MEMORIA=256/' "$WORKER"
    sed -i 's/^RETARDO_MEMORIA=.*/RETARDO_MEMORIA=250/' "$WORKER"
    sed -i 's/^ALGORITMO_REEMPLAZO=.*/ALGORITMO_REEMPLAZO=LRU/' "$WORKER"

    sed -i 's/^RETARDO_OPERACION=.*/RETARDO_OPERACION=500/' "$STORAGE"
    sed -i 's/^RETARDO_ACCESO_BLOQUE=.*/RETARDO_ACCESO_BLOQUE=500/' "$STORAGE"
    sed -i 's/^FRESH_START=.*/FRESH_START=FALSE/' "$STORAGE"
    ;;
  4)
    # Prueba Storage
    echo "Aplicando configuración para prueba 4: Prueba Storage"
    sed -i 's/^ALGORITMO_PLANIFICACION=.*/ALGORITMO_PLANIFICACION=PRIORIDADES/' "$MASTER"
    sed -i 's/^TIEMPO_AGING=.*/TIEMPO_AGING=0/' "$MASTER"

    sed -i 's/^TAM_MEMORIA=.*/TAM_MEMORIA=128/' "$WORKER"
    sed -i 's/^RETARDO_MEMORIA=.*/RETARDO_MEMORIA=250/' "$WORKER"
    sed -i 's/^ALGORITMO_REEMPLAZO=.*/ALGORITMO_REEMPLAZO=LRU/' "$WORKER"

    sed -i 's/^RETARDO_OPERACION=.*/RETARDO_OPERACION=500/' "$STORAGE"
    sed -i 's/^RETARDO_ACCESO_BLOQUE=.*/RETARDO_ACCESO_BLOQUE=500/' "$STORAGE"
    sed -i 's/^FRESH_START=.*/FRESH_START=FALSE/' "$STORAGE"
    ;;
  5)
    # Prueba Estabilidad General
    echo "Aplicando configuración para prueba 5: Prueba Estabilidad General"
    sed -i 's/^ALGORITMO_PLANIFICACION=.*/ALGORITMO_PLANIFICACION=PRIORIDADES/' "$MASTER"
    sed -i 's/^TIEMPO_AGING=.*/TIEMPO_AGING=0/' "$MASTER"

    sed -i 's/^TAM_MEMORIA=.*/TAM_MEMORIA=128/' "$WORKER"
    sed -i 's/^RETARDO_MEMORIA=.*/RETARDO_MEMORIA=100/' "$WORKER"
    sed -i 's/^ALGORITMO_REEMPLAZO=.*/ALGORITMO_REEMPLAZO=LRU/' "$WORKER"

    sed -i 's/^RETARDO_OPERACION=.*/RETARDO_OPERACION=100/' "$STORAGE"
    sed -i 's/^RETARDO_ACCESO_BLOQUE=.*/RETARDO_ACCESO_BLOQUE=100/' "$STORAGE"
    sed -i 's/^FRESH_START=.*/FRESH_START=FALSE/' "$STORAGE"
    ;;
  *)
    echo "Número de prueba no reconocido."
    exit 1
    ;;
esac

echo "✔ Configuración actualizada correctamente."