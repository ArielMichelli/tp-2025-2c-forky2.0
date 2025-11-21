#include "bitmap_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

// Inicializa el bitmap manager
t_bitmap_manager* bitmap_manager_init(const char* punto_montaje, uint32_t num_blocks, t_log* logger) {
    t_bitmap_manager* manager = malloc(sizeof(t_bitmap_manager));
    if (!manager) {
        log_error(logger, "Error al asignar memoria para bitmap manager");
        return NULL;
    }
    
    manager->num_blocks = num_blocks;
    manager->logger = logger;
    
    // Construir ruta del bitmap
    manager->bitmap_path = malloc(512);
    snprintf(manager->bitmap_path, 512, "%s/bitmap.bin", punto_montaje);
    
    // Calcular tamaño del bitmap en bytes
    uint32_t bitmap_size_bytes = (num_blocks + 7) / 8;
    
    // Leer el archivo bitmap.bin
    FILE* f = fopen(manager->bitmap_path, "rb");
    if (!f) {
        log_error(logger, "Error al abrir bitmap.bin: %s", strerror(errno));
        free(manager->bitmap_path);
        free(manager);
        return NULL;
    }
    
    char* bitmap_data = malloc(bitmap_size_bytes);
    if (!bitmap_data) {
        log_error(logger, "Error al asignar memoria para bitmap data");
        fclose(f);
        free(manager->bitmap_path);
        free(manager);
        return NULL;
    }
    
    fread(bitmap_data, 1, bitmap_size_bytes, f);
    fclose(f);
    
    // Crear bitarray con los datos leídos
    manager->bitarray = bitarray_create_with_mode(bitmap_data, bitmap_size_bytes, LSB_FIRST);
    
    log_info(logger, "Bitmap manager inicializado: %u bloques (%u bytes)", num_blocks, bitmap_size_bytes);
    
    return manager;
}

// Destruye el bitmap manager
void bitmap_manager_destroy(t_bitmap_manager* manager) {
    if (!manager) return;
    
    if (manager->bitarray) {
        // Sincronizar antes de destruir
        bitmap_sync_to_disk(manager);
        
        // Liberar el buffer interno del bitarray
        free(manager->bitarray->bitarray);
        bitarray_destroy(manager->bitarray);
    }
    
    free(manager->bitmap_path);
    free(manager);
}

// Encuentra el primer bloque libre
int32_t bitmap_find_free_block(t_bitmap_manager* manager) {
    for (uint32_t i = 0; i < manager->num_blocks; i++) {
        if (!bitarray_test_bit(manager->bitarray, i)) {
            return (int32_t)i;
        }
    }
    
    log_warning(manager->logger, "No hay bloques libres disponibles");
    return -1;
}

// Marca un bloque como ocupado
bool bitmap_set_block_used(t_bitmap_manager* manager, uint32_t block_num) {
    if (block_num >= manager->num_blocks) {
        log_error(manager->logger, "Número de bloque inválido: %u", block_num);
        return false;
    }
    
    bitarray_set_bit(manager->bitarray, block_num);
    log_trace(manager->logger, "Bloque %u marcado como ocupado", block_num);
    
    return true;
}

// Marca un bloque como libre
bool bitmap_set_block_free(t_bitmap_manager* manager, uint32_t block_num) {
    if (block_num >= manager->num_blocks) {
        log_error(manager->logger, "Número de bloque inválido: %u", block_num);
        return false;
    }
    
    bitarray_clean_bit(manager->bitarray, block_num);
    log_trace(manager->logger, "Bloque %u marcado como libre", block_num);
    
    return true;
}

// Verifica si un bloque está ocupado
bool bitmap_is_block_used(t_bitmap_manager* manager, uint32_t block_num) {
    if (block_num >= manager->num_blocks) {
        return false;
    }
    
    return bitarray_test_bit(manager->bitarray, block_num);
}

// Sincroniza el bitmap a disco
bool bitmap_sync_to_disk(t_bitmap_manager* manager) {
    FILE* f = fopen(manager->bitmap_path, "wb");
    if (!f) {
        log_error(manager->logger, "Error al abrir bitmap.bin para escritura: %s", strerror(errno));
        return false;
    }
    
    uint32_t bitmap_size_bytes = (manager->num_blocks + 7) / 8;
    fwrite(manager->bitarray->bitarray, 1, bitmap_size_bytes, f);
    fclose(f);
    
    log_trace(manager->logger, "Bitmap sincronizado a disco");
    return true;
}

// Cuenta bloques libres
uint32_t bitmap_count_free_blocks(t_bitmap_manager* manager) {
    uint32_t free_count = 0;
    
    for (uint32_t i = 0; i < manager->num_blocks; i++) {
        if (!bitarray_test_bit(manager->bitarray, i)) {
            free_count++;
        }
    }
    
    return free_count;
}

//Busca en el bitmap un bit en 0, lo pone en 1 y devuelve el número de bloque.
int reservar_bloque_libre(t_bitmap_manager* manager) {
    if (!manager) {
        return -1;
    }
    
    // Buscar primer bloque libre (bit en 0)
    int32_t bloque_libre = bitmap_find_free_block(manager);
    if (bloque_libre == -1) {
        log_warning(manager->logger, "No hay bloques libres disponibles");
        return -1;
    }
    
    // Marcar como ocupado (bit en 1)
    if (!bitmap_set_block_used(manager, (uint32_t)bloque_libre)) {
        log_error(manager->logger, "Error al marcar bloque %d como ocupado", bloque_libre);
        return -1;
    }
    
    // Sincronizar a disco
    if (!bitmap_sync_to_disk(manager)) {
        log_error(manager->logger, "Error al sincronizar bitmap después de reservar bloque %d", bloque_libre);
        // Revertir el cambio
        bitmap_set_block_free(manager, (uint32_t)bloque_libre);
        return -1;
    }

    // Log obligatorio
    extern uint32_t current_query_id; // definido en storage_operations.c
    log_info(manager->logger, "##%u - Bloque Físico Reservado - Número de Bloque: %d", current_query_id++, bloque_libre);
    return bloque_libre;
}

//Pone el bit en 0 para liberar el bloque.
bool liberar_bloque(t_bitmap_manager* manager, uint32_t numero) {
    if (!manager) {
        return false;
    }
    
    if (numero >= manager->num_blocks) {
        log_error(manager->logger, "Número de bloque inválido: %u (máximo: %u)", 
                 numero, manager->num_blocks - 1);
        return false;
    }
    
    // Verificar que el bloque esté ocupado
    if (!bitmap_is_block_used(manager, numero)) {
        log_warning(manager->logger, "Intento de liberar bloque ya libre: %u", numero);
        return false;
    }
    
    // Liberar bloque (bit en 0)
    if (!bitmap_set_block_free(manager, numero)) {
        log_error(manager->logger, "Error al liberar bloque %u", numero);
        return false;
    }
    
    // Sincronizar a disco
    if (!bitmap_sync_to_disk(manager)) {
        log_error(manager->logger, "Error al sincronizar bitmap después de liberar bloque %u", numero);
        return false;
    }
    
    // Log obligatorio
    extern uint32_t current_query_id;
    log_info(manager->logger, "##%u - Bloque Físico Liberado - Número de Bloque: %u", current_query_id++, numero);
    return true;
}
