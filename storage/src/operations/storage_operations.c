#include "storage_operations.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <dirent.h>
#include <commons/string.h>
#include <commons/crypto.h>

// Inicializa el contexto del Storage
t_storage_context* storage_context_init(const char* punto_montaje, uint32_t block_size,
                                       uint32_t num_blocks, t_log* logger) {
    t_storage_context* ctx = malloc(sizeof(t_storage_context));
    if (!ctx) return NULL;
    
    ctx->punto_montaje = strdup(punto_montaje);
    ctx->block_size = block_size;
    ctx->num_blocks = num_blocks;
    ctx->logger = logger;
    
    // Inicializar bitmap
    ctx->bitmap = bitmap_manager_init(punto_montaje, num_blocks, logger);
    if (!ctx->bitmap) {
        free(ctx->punto_montaje);
        free(ctx);
        return NULL;
    }
    
    // Inicializar hash index
    ctx->hash_index = hash_index_init(punto_montaje, logger);
    if (!ctx->hash_index) {
        bitmap_manager_destroy(ctx->bitmap);
        free(ctx->punto_montaje);
        free(ctx);
        return NULL;
    }
    
    log_info(logger, "Contexto de Storage inicializado correctamente");
    return ctx;
}

// Destruye el contexto del Storage
void storage_context_destroy(t_storage_context* ctx) {
    if (!ctx) return;
    
    bitmap_manager_destroy(ctx->bitmap);
    hash_index_destroy(ctx->hash_index);
    free(ctx->punto_montaje);
    free(ctx);
}

// CREATE: Crear un nuevo File con un Tag inicial
bool storage_create_file(t_storage_context* ctx, const char* file_name, const char* tag_name) {
    log_info(ctx->logger, "CREATE: %s/%s", file_name, tag_name);
    
    // Verificar que el File no exista
    if (file_exists(ctx->punto_montaje, file_name)) {
        log_error(ctx->logger, "Error: File '%s' ya existe", file_name);
        return false;
    }
    
    // Crear el directorio del Tag (esto también crea el File si no existe)
    if (!create_tag_directory(ctx->punto_montaje, file_name, tag_name, ctx->logger)) {
        return false;
    }
    
    log_info(ctx->logger, "File:Tag creado: %s/%s (metadata: TAMAÑO=0, BLOCKS=[], WORK_IN_PROGRESS)",
             file_name, tag_name);
    
    return true;
}

// TRUNCATE: Modificar el tamaño de un File:Tag
bool storage_truncate_file(t_storage_context* ctx, const char* file_name,
                           const char* tag_name, uint32_t new_size) {
    log_info(ctx->logger, "TRUNCATE: %s/%s a %u bytes", file_name, tag_name, new_size);
    
    // Verificar que el Tag exista
    if (!tag_exists(ctx->punto_montaje, file_name, tag_name)) {
        log_error(ctx->logger, "Error: File:Tag '%s/%s' no existe", file_name, tag_name);
        return false;
    }
    
    // Leer metadata actual
    t_file_tag_metadata* metadata = read_metadata(ctx->punto_montaje, file_name, tag_name, ctx->logger);
    if (!metadata) {
        return false;
    }
    
    // Verificar que no esté COMMITED
    if (metadata->estado == ESTADO_COMMITED) {
        log_error(ctx->logger, "Error: No se puede truncar un Tag COMMITED");
        metadata_destroy(metadata);
        return false;
    }
    
    uint32_t old_size = metadata->tamanio;
    uint32_t old_blocks = (old_size + ctx->block_size - 1) / ctx->block_size;
    uint32_t new_blocks = (new_size + ctx->block_size - 1) / ctx->block_size;
    
    if (new_blocks > old_blocks) {
        // AGRANDAR: Asignar nuevos bloques apuntando reservar bloques libres
        log_info(ctx->logger, "Agrandando de %u a %u bloques", old_blocks, new_blocks);
        
        for (uint32_t i = old_blocks; i < new_blocks; i++) {
            // Reservar bloque libre del bitmap
            int physical_block = reservar_bloque_libre(ctx->bitmap);
            if (physical_block == -1) {
                log_error(ctx->logger, "No hay bloques físicos libres para asignar");
                metadata_destroy(metadata);
                return false;
            }

            // Crear hard link 
            if (!create_logical_block_link(ctx->punto_montaje, file_name, tag_name, i, (uint32_t)physical_block, ctx->logger)) {
                liberar_bloque(ctx->bitmap, (uint32_t)physical_block); // Si falla, liberar el bloque reservado
                metadata_destroy(metadata);
                return false;
            }
            
            // Agregar bloque a la lista
            uint32_t* block_num = malloc(sizeof(uint32_t));
            *block_num = (uint32_t)physical_block;
            list_add(metadata->blocks, block_num);

            log_debug(ctx->logger, "Bloque lógico %u -> bloque físico %d (hard link creado)", 
                     i, physical_block);
        }
        
    } else if (new_blocks < old_blocks) {
        // ACHICAR: Eliminar bloques desde el final
        log_info(ctx->logger, "Achicando de %u a %u bloques", old_blocks, new_blocks);
        
        for (uint32_t i = old_blocks - 1; i >= new_blocks && i < old_blocks; i--) {
            // Obtener el bloque físico que se va a liberar
            uint32_t* block_num_ptr = list_remove(metadata->blocks, i);
            uint32_t physical_block = *block_num_ptr;
            free(block_num_ptr);
            
            // Eliminar hard link
            remove_logical_block_link(ctx->punto_montaje, file_name, tag_name, i, ctx->logger);
            
            // Verificar si el bloque físico puede liberarse
            // Contar cuántos links tiene (usando stat)
            char physical_path[512];
            snprintf(physical_path, sizeof(physical_path), "%s/physical_blocks/block%04u.dat",
                     ctx->punto_montaje, physical_block);
            
            struct stat st;
            if (stat(physical_path, &st) == 0) {
                // st_nlink es la cantidad de hard links
                if (st.st_nlink == 1) {
                    // Solo queda un link (el archivo físico original), liberar
                    if (liberar_bloque(ctx->bitmap, physical_block)) {
                        log_info(ctx->logger, "Bloque físico %u liberado (sin referencias)", physical_block);
                    } else {
                        log_warning(ctx->logger, "Error al liberar bloque físico %u", physical_block);
                    }
                } else {
                    log_debug(ctx->logger, "Bloque físico %u sigue referenciado (%ld links)", 
                             physical_block, st.st_nlink - 1);
                }
            }
        }
    }
    
    // Actualizar metadata
    metadata->tamanio = new_size;
    write_metadata(metadata, ctx->logger);
    
    log_info(ctx->logger, "TRUNCATE exitoso: %s/%s ahora tiene %u bytes (%u bloques)",
             file_name, tag_name, new_size, new_blocks);
    
    metadata_destroy(metadata);
    return true;
}

// Función auxiliar para copiar directorio recursivamente
static bool copy_directory_recursive(const char* src, const char* dst, t_log* logger) {
    // Crear directorio destino
    if (mkdir(dst, 0755) != 0 && errno != EEXIST) {
        log_error(logger, "Error al crear directorio '%s': %s", dst, strerror(errno));
        return false;
    }
    
    DIR* dir = opendir(src);
    if (!dir) {
        log_error(logger, "Error al abrir directorio '%s': %s", src, strerror(errno));
        return false;
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        char src_path[1024], dst_path[1024];
        snprintf(src_path, sizeof(src_path), "%s/%s", src, entry->d_name);
        snprintf(dst_path, sizeof(dst_path), "%s/%s", dst, entry->d_name);
        
        struct stat st;
        if (stat(src_path, &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                // Recursión para subdirectorios
                if (!copy_directory_recursive(src_path, dst_path, logger)) {
                    closedir(dir);
                    return false;
                }
            } else {
                // Copiar archivo (hacer hard link)
                if (link(src_path, dst_path) != 0) {
                    log_error(logger, "Error al copiar '%s' a '%s': %s", 
                             src_path, dst_path, strerror(errno));
                    closedir(dir);
                    return false;
                }
            }
        }
    }
    
    closedir(dir);
    return true;
}

// TAG: Crear copia de un Tag
bool storage_tag_file(t_storage_context* ctx, const char* file_name,
                     const char* tag_origen, const char* tag_destino) {
    log_info(ctx->logger, "TAG: %s/%s -> %s/%s", file_name, tag_origen, file_name, tag_destino);
    
    // Verificar que el Tag origen exista
    if (!tag_exists(ctx->punto_montaje, file_name, tag_origen)) {
        log_error(ctx->logger, "Error: Tag origen '%s/%s' no existe", file_name, tag_origen);
        return false;
    }
    
    // Verificar que el Tag destino no exista
    if (tag_exists(ctx->punto_montaje, file_name, tag_destino)) {
        log_error(ctx->logger, "Error: Tag destino '%s/%s' ya existe", file_name, tag_destino);
        return false;
    }
    
    // Copiar directorio completo
    char src_path[512], dst_path[512];
    snprintf(src_path, sizeof(src_path), "%s/files/%s/%s", ctx->punto_montaje, file_name, tag_origen);
    snprintf(dst_path, sizeof(dst_path), "%s/files/%s/%s", ctx->punto_montaje, file_name, tag_destino);
    
    if (!copy_directory_recursive(src_path, dst_path, ctx->logger)) {
        return false;
    }
    
    // Modificar metadata del Tag destino a WORK_IN_PROGRESS
    t_file_tag_metadata* metadata = read_metadata(ctx->punto_montaje, file_name, tag_destino, ctx->logger);
    if (metadata) {
        metadata->estado = ESTADO_WORK_IN_PROGRESS;
        write_metadata(metadata, ctx->logger);
        metadata_destroy(metadata);
    }
    
    log_info(ctx->logger, "TAG exitoso: %s/%s copiado a %s/%s (WORK_IN_PROGRESS)",
             file_name, tag_origen, file_name, tag_destino);
    
    return true;
}

// COMMIT: Confirmar un Tag con deduplicación
bool storage_commit_tag(t_storage_context* ctx, const char* file_name, const char* tag_name) {
    log_info(ctx->logger, "COMMIT: %s/%s", file_name, tag_name);
    
    // Leer metadata
    t_file_tag_metadata* metadata = read_metadata(ctx->punto_montaje, file_name, tag_name, ctx->logger);
    if (!metadata) {
        return false;
    }
    
    // Si ya está COMMITED, no hacer nada
    if (metadata->estado == ESTADO_COMMITED) {
        log_info(ctx->logger, "Tag %s/%s ya está COMMITED", file_name, tag_name);
        metadata_destroy(metadata);
        return true;
    }
    
    // Para cada bloque lógico, aplicar deduplicación
    int num_blocks = list_size(metadata->blocks);
    int bloques_deduplicados = 0;
    int bloques_nuevos = 0;
    
    for (int i = 0; i < num_blocks; i++) {
        uint32_t* physical_block_ptr = list_get(metadata->blocks, i);
        uint32_t current_physical_block = *physical_block_ptr;
        
        // Leer contenido del bloque físico
        char block_path[512];
        snprintf(block_path, sizeof(block_path), "%s/physical_blocks/block%04u.dat",
                 ctx->punto_montaje, current_physical_block);
        
        FILE* f = fopen(block_path, "rb");
        if (!f) continue;
        
        char* block_data = malloc(ctx->block_size);
        fread(block_data, 1, ctx->block_size, f);
        fclose(f);
        
        // Calcular hash MD5
        char* hash = string_from_format("%s", crypto_md5(block_data, ctx->block_size));
        
        // Buscar en el índice si existe un bloque con el mismo hash
        int32_t existing_block = hash_index_find_block(ctx->hash_index, hash);
        
        if (existing_block >= 0 && (uint32_t)existing_block != current_physical_block) {
            // Deduplicación: reapuntar al bloque existente
            log_info(ctx->logger, "DEDUPLICACIÓN: bloque lógico %d reapuntado de físico %u a %u (hash: %s)", i, current_physical_block, existing_block, hash);
            
            bloques_deduplicados++;

            // Eliminar hard link actual
            remove_logical_block_link(ctx->punto_montaje, file_name, tag_name, i, ctx->logger);
            
            // Crear nuevo hard link al bloque existente
            create_logical_block_link(ctx->punto_montaje, file_name, tag_name, i, existing_block, ctx->logger);
            
            // Actualizar metadata
            *physical_block_ptr = (uint32_t)existing_block;
            
            // Verificar si el bloque anterior puede liberarse
            char old_block_path[512];
            snprintf(old_block_path, sizeof(old_block_path), "%s/physical_blocks/block%04u.dat",
                     ctx->punto_montaje, current_physical_block);
            
            struct stat st;
            if (stat(old_block_path, &st) == 0 && st.st_nlink == 1) {
                // Liberar bloque duplicado
                if (liberar_bloque(ctx->bitmap, current_physical_block)) {
                    log_info(ctx->logger, "Bloque físico %u liberado tras deduplicación", current_physical_block);
                } else {
                    log_warning(ctx->logger, "Error al liberar bloque físico %u tras deduplicación", current_physical_block);
                }
            }
            
        } else if (existing_block < 0) {
            // No existe, agregar al índice
            hash_index_add_entry(ctx->hash_index, hash, current_physical_block);
            log_trace(ctx->logger, "Hash %s agregado al índice (bloque %u)", hash, current_physical_block);
            bloques_nuevos++;
        }
        
        free(hash);
        free(block_data);
    }
    
    // Cambiar estado a COMMITED
    metadata->estado = ESTADO_COMMITED;
    write_metadata(metadata, ctx->logger);
    
    // Sincronizar estructuras
    bitmap_sync_to_disk(ctx->bitmap);
    hash_index_sync_to_disk(ctx->hash_index);
    
    // Mostrar estadísticas de deduplicación
    log_info(ctx->logger, "COMMIT exitoso: %s/%s ahora está COMMITED", file_name, tag_name);
    log_info(ctx->logger, "Estadísticas: %d bloques deduplicados, %d bloques nuevos de %d totales", bloques_deduplicados, bloques_nuevos, num_blocks);
    
    if (bloques_deduplicados > 0) {
        float porcentaje = (float)bloques_deduplicados / num_blocks * 100.0f;
        log_info(ctx->logger, "Deduplicación: %.1f%% de espacio ahorrado", porcentaje);
    }

    metadata_destroy(metadata);
    return true;
}

// WRITE: Escribir un bloque lógico
bool storage_write_block(t_storage_context* ctx, const char* file_name, const char* tag_name,
                        uint32_t logical_block_num, const void* data, uint32_t size) {
    log_info(ctx->logger, "WRITE: %s/%s bloque lógico %u", file_name, tag_name, logical_block_num);
    
    // Leer metadata
    t_file_tag_metadata* metadata = read_metadata(ctx->punto_montaje, file_name, tag_name, ctx->logger);
    if (!metadata) {
        return false;
    }
    
    // Verificar que no esté COMMITED
    if (metadata->estado == ESTADO_COMMITED) {
        log_error(ctx->logger, "Error: No se puede escribir en un Tag COMMITED");
        metadata_destroy(metadata);
        return false;
    }
    
    // Verificar que el bloque lógico esté asignado
    if (logical_block_num >= (uint32_t)list_size(metadata->blocks)) {
        log_error(ctx->logger, "Error: Bloque lógico %u fuera de límite", logical_block_num);
        metadata_destroy(metadata);
        return false;
    }
    
    uint32_t* physical_block_ptr = list_get(metadata->blocks, logical_block_num);
    uint32_t current_physical_block = *physical_block_ptr;
    
    // Verificar si el bloque físico tiene más de un hard link
    char block_path[512];
    snprintf(block_path, sizeof(block_path), "%s/physical_blocks/block%04u.dat", ctx->punto_montaje, current_physical_block);
    
    struct stat st;
    if (stat(block_path, &st) != 0) {
        log_error(ctx->logger, "Error: No se puede acceder al bloque físico %u", current_physical_block);
        metadata_destroy(metadata);
        return false;
    }
    
    uint32_t target_physical_block = current_physical_block;
    
    if (st.st_nlink > 1) {
        // Hay múltiples referencias, necesitamos un nuevo bloque físico
        // Usar reservar_bloque_libre()
        int32_t new_block = reservar_bloque_libre(ctx->bitmap);
        if (new_block < 0) {
            log_error(ctx->logger, "Error: No hay bloques libres disponibles para Copy-on-Write");
            metadata_destroy(metadata);
            return false;
        }
        
        target_physical_block = (uint32_t)new_block;
        
        // Eliminar hard link anterior
        remove_logical_block_link(ctx->punto_montaje, file_name, tag_name, logical_block_num, ctx->logger);
        
        // Crear nuevo hard link
        if (!create_logical_block_link(ctx->punto_montaje, file_name, tag_name, logical_block_num, target_physical_block, ctx->logger)) {
            liberar_bloque(ctx->bitmap, target_physical_block); // Si falla, liberar el bloque reservado
            metadata_destroy(metadata);
            return false;
        }
        
        // Actualizar metadata
        *physical_block_ptr = target_physical_block;
        write_metadata(metadata, ctx->logger);
        
        log_info(ctx->logger, "CoW aplicado: nuevo bloque físico %u asignado", target_physical_block);
    }
    
    // Escribir datos en el bloque físico
    snprintf(block_path, sizeof(block_path), "%s/physical_blocks/block%04u.dat", ctx->punto_montaje, target_physical_block);
    
    FILE* f = fopen(block_path, "wb");
    if (!f) {
        log_error(ctx->logger, "Error al abrir bloque físico para escritura: %s", strerror(errno));
        metadata_destroy(metadata);
        return false;
    }
    
    // Escribir hasta BLOCK_SIZE bytes (rellenar con ceros si es necesario)
    fwrite(data, 1, size < ctx->block_size ? size : ctx->block_size, f);
    
    // Rellenar con ceros si size < BLOCK_SIZE
    if (size < ctx->block_size) {
        char zero = 0;
        for (uint32_t i = size; i < ctx->block_size; i++) {
            fwrite(&zero, 1, 1, f);
        }
    }
    
    fclose(f);
    
    log_info(ctx->logger, "WRITE exitoso: %u bytes escritos en bloque físico %u", size, target_physical_block);
    
    metadata_destroy(metadata);
    return true;
}

// READ: Leer un bloque lógico
bool storage_read_block(t_storage_context* ctx, const char* file_name, const char* tag_name, uint32_t logical_block_num, void* buffer) {
    log_info(ctx->logger, "READ: %s/%s bloque lógico %u", file_name, tag_name, logical_block_num);
    
    // Leer metadata
    t_file_tag_metadata* metadata = read_metadata(ctx->punto_montaje, file_name, tag_name, ctx->logger);
    if (!metadata) {
        return false;
    }
    
    // Verificar que el bloque lógico esté asignado
    if (logical_block_num >= (uint32_t)list_size(metadata->blocks)) {
        log_error(ctx->logger, "Error: Bloque lógico %u fuera de límite", logical_block_num);
        metadata_destroy(metadata);
        return false;
    }
    
    uint32_t* physical_block_ptr = list_get(metadata->blocks, logical_block_num);
    uint32_t physical_block = *physical_block_ptr;
    
    // Leer del bloque físico
    char block_path[512];
    snprintf(block_path, sizeof(block_path), "%s/physical_blocks/block%04u.dat", ctx->punto_montaje, physical_block);
    
    FILE* f = fopen(block_path, "rb");
    if (!f) {
        log_error(ctx->logger, "Error al abrir bloque físico %u para lectura: %s", physical_block, strerror(errno));
        metadata_destroy(metadata);
        return false;
    }
    
    size_t bytes_read = fread(buffer, 1, ctx->block_size, f);
    fclose(f);
    
    log_info(ctx->logger, "READ exitoso: %zu bytes leídos desde bloque físico %u", bytes_read, physical_block);
    
    metadata_destroy(metadata);
    return true;
}

// DELETE: Eliminar un Tag
bool storage_delete_tag(t_storage_context* ctx, const char* file_name, const char* tag_name) {
    log_info(ctx->logger, "DELETE: %s/%s", file_name, tag_name);
    
    // Verificar que no sea initial_file/BASE (protegido)
    if (strcmp(file_name, "initial_file") == 0 && strcmp(tag_name, "BASE") == 0) {
        log_error(ctx->logger, "Error: No se puede eliminar initial_file/BASE (protegido)");
        return false;
    }
    
    // Verificar que el Tag exista
    if (!tag_exists(ctx->punto_montaje, file_name, tag_name)) {
        log_error(ctx->logger, "Error: Tag '%s/%s' no existe", file_name, tag_name);
        return false;
    }
    
    // Leer metadata para obtener los bloques
    t_file_tag_metadata* metadata = read_metadata(ctx->punto_montaje, file_name, tag_name, ctx->logger);
    if (!metadata) {
        return false;
    }
    
    // Para cada bloque, verificar si puede liberarse
    int num_blocks = list_size(metadata->blocks);
    
    for (int i = 0; i < num_blocks; i++) {
        uint32_t* physical_block_ptr = list_get(metadata->blocks, i);
        uint32_t physical_block = *physical_block_ptr;
        
        // Eliminar hard link
        remove_logical_block_link(ctx->punto_montaje, file_name, tag_name, i, ctx->logger);
        
        // Verificar referencias restantes
        char block_path[512];
        snprintf(block_path, sizeof(block_path), "%s/physical_blocks/block%04u.dat", ctx->punto_montaje, physical_block);
        
        struct stat st;
        if (stat(block_path, &st) == 0 && st.st_nlink == 1) {
            // Solo queda el archivo físico original, liberar
            if (liberar_bloque(ctx->bitmap, physical_block)) {
                log_info(ctx->logger, "Bloque físico %u liberado (sin referencias)", physical_block);
            } else {
                log_warning(ctx->logger, "Error al liberar bloque físico %u", physical_block);
            }
        }
    }
    
    metadata_destroy(metadata);
    
    // Eliminar directorio del Tag
    char tag_path[512];
    snprintf(tag_path, sizeof(tag_path), "%s/files/%s/%s", ctx->punto_montaje, file_name, tag_name);
    
    // Eliminar directorio recursivamente (usando system() por simplicidad)
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "rm -rf '%s'", tag_path);
    if (system(cmd) != 0) {
        log_error(ctx->logger, "Error al eliminar directorio %s", tag_path);
        return false;
    }
    
    // Sincronizar bitmap
    bitmap_sync_to_disk(ctx->bitmap);
    
    log_info(ctx->logger, "DELETE exitoso: %s/%s eliminado", file_name, tag_name);
    
    return true;
}
