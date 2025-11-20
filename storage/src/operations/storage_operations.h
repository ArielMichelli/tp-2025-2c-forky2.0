#ifndef STORAGE_OPERATIONS_H
#define STORAGE_OPERATIONS_H

#include <stdint.h>
#include <stdbool.h>
#include <commons/log.h>
#include "bitmap/bitmap_manager.h"
#include "hash_index/hash_index.h"
#include "file_metadata/file_metadata.h"

/**
 * Contexto global del Storage con todas las estructuras necesarias.
 */
typedef struct {
    char* punto_montaje;
    uint32_t block_size;
    uint32_t num_blocks;
    t_bitmap_manager* bitmap;
    t_hash_index* hash_index;
    t_log* logger;
} t_storage_context;

/**
 * Inicializa el contexto del Storage.
 */
t_storage_context* storage_context_init(const char* punto_montaje, uint32_t block_size, 
                                       uint32_t num_blocks, t_log* logger);

/**
 * Destruye el contexto del Storage.
 */
void storage_context_destroy(t_storage_context* ctx);

/**
 * Operación: Crear un nuevo File con un Tag inicial.
 * 
 * @param ctx Contexto del Storage
 * @param file_name Nombre del File
 * @param tag_name Nombre del Tag inicial
 * @return true si fue exitoso, false en caso contrario
 */
bool storage_create_file(t_storage_context* ctx, const char* file_name, const char* tag_name);

/**
 * Operación: Truncar (agrandar o achicar) un File:Tag.
 * 
 * @param ctx Contexto del Storage
 * @param file_name Nombre del File
 * @param tag_name Nombre del Tag
 * @param new_size Nuevo tamaño en bytes
 * @return true si fue exitoso, false en caso contrario
 */
bool storage_truncate_file(t_storage_context* ctx, const char* file_name, 
                           const char* tag_name, uint32_t new_size);

/**
 * Operación: Crear un nuevo Tag como copia de un Tag existente.
 * 
 * @param ctx Contexto del Storage
 * @param file_name Nombre del File
 * @param tag_origen Nombre del Tag origen
 * @param tag_destino Nombre del Tag destino
 * @return true si fue exitoso, false en caso contrario
 */
bool storage_tag_file(t_storage_context* ctx, const char* file_name,
                     const char* tag_origen, const char* tag_destino);

/**
 * Operación: Confirmar (commit) un Tag.
 * Aplica deduplicación usando el hash index.
 * 
 * @param ctx Contexto del Storage
 * @param file_name Nombre del File
 * @param tag_name Nombre del Tag
 * @return true si fue exitoso, false en caso contrario
 */
bool storage_commit_tag(t_storage_context* ctx, const char* file_name, const char* tag_name);

/**
 * Operación: Escribir un bloque lógico de un File:Tag.
 * 
 * @param ctx Contexto del Storage
 * @param file_name Nombre del File
 * @param tag_name Nombre del Tag
 * @param logical_block_num Número de bloque lógico
 * @param data Datos a escribir
 * @param size Tamaño de los datos
 * @return true si fue exitoso, false en caso contrario
 */
bool storage_write_block(t_storage_context* ctx, const char* file_name, const char* tag_name,
                        uint32_t logical_block_num, const void* data, uint32_t size);

/**
 * Operación: Leer un bloque lógico de un File:Tag.
 * 
 * @param ctx Contexto del Storage
 * @param file_name Nombre del File
 * @param tag_name Nombre del Tag
 * @param logical_block_num Número de bloque lógico
 * @param buffer Buffer donde se escribirán los datos (debe tener BLOCK_SIZE bytes)
 * @return true si fue exitoso, false en caso contrario
 */
bool storage_read_block(t_storage_context* ctx, const char* file_name, const char* tag_name,
                       uint32_t logical_block_num, void* buffer);

/**
 * Operación: Eliminar un Tag.
 * Libera los bloques físicos que no sean referenciados por otros Tags.
 * 
 * @param ctx Contexto del Storage
 * @param file_name Nombre del File
 * @param tag_name Nombre del Tag
 * @return true si fue exitoso, false en caso contrario
 */
bool storage_delete_tag(t_storage_context* ctx, const char* file_name, const char* tag_name);

#endif // STORAGE_OPERATIONS_H
