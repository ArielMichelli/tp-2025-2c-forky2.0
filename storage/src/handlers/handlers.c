#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>
#include <commons/log.h>
#include <handlers/handlers.h>
#include <openssl/md5.h>

extern t_log* STORAGE_LOG;

    void handle_create_file_tag(const char* punto_montaje, const char* tag) {
        if (!tag || strlen(tag) == 0) {
        log_error(STORAGE_LOG, "Tag inválido recibido");
        return;
    }
    char files_path[512];
    snprintf(files_path, sizeof(files_path), "%s/Files", punto_montaje);

    // Crear la carpeta Files si no existe
    struct stat st = {0};
    if (stat(files_path, &st) == -1) {
        if (mkdir(files_path, 0755) == -1) {
            log_error(STORAGE_LOG, "No se pudo crear el directorio %s: %s", files_path, strerror(errno));
            return;
        }
        log_info(STORAGE_LOG, "Directorio %s creado automáticamente", files_path);
    }

    // Crear archivo vacío para el tag
    char tag_path[512];
    snprintf(tag_path, sizeof(tag_path), "%s/%s.txt", files_path, tag);

    FILE* f = fopen(tag_path, "w");
    if (!f) {
        log_error(STORAGE_LOG, "Error al crear archivo para tag '%s': %s", tag, strerror(errno));
        return;
    }

    log_info(STORAGE_LOG, "Archivo creado correctamente para el tag '%s'", tag);
    fclose(f);
}

    void handle_write_file_tag(const char* punto_montaje, const char* tag, const void* data, uint32_t size) {
            if (!tag || strlen(tag) == 0) {
            log_error(STORAGE_LOG, "Tag inválido recibido en WRITE");
            return;
        }
        char files_path[512];
        snprintf(files_path, sizeof(files_path), "%s/Files", punto_montaje);

        // Calcular hash MD5 del contenido
        char* md5_str = calcular_md5(data, size);
        log_info(STORAGE_LOG, "Hash MD5 del contenido: %s", md5_str);

        // Ruta del archivo basado en MD5 (para evitar duplicados)
        char md5_path[512];
        snprintf(md5_path, sizeof(md5_path), "%s/%s.bin", files_path, md5_str);

        // Verificar si ya existe
        if (access(md5_path, F_OK) == 0) {
            log_info(STORAGE_LOG, "Archivo con mismo MD5 ya existe, no se duplica.");
        } else {
            FILE* f = fopen(md5_path, "wb");
            if (!f) {
                log_error(STORAGE_LOG, "Error creando archivo '%s': %s", md5_path, strerror(errno));
                free(md5_str);
                return;
            }
            fwrite(data, 1, size, f);
            fclose(f);
            log_info(STORAGE_LOG, "Archivo nuevo creado con hash %s", md5_str);
        }

        // Ahora asociar el tag con ese MD5
        char tag_link[512];
        snprintf(tag_link, sizeof(tag_link), "%s/%s.txt", files_path, tag);

        FILE* link = fopen(tag_link, "w");
        if (!link) {
            log_error(STORAGE_LOG, "Error creando archivo de tag '%s': %s", tag_link, strerror(errno));
            free(md5_str);
            return;
        }
        fprintf(link, "%s\n", md5_str);
        fclose(link);

        free(md5_str);
    }

/* 
    Lee datos reales del archivo del tag dentro del FS.
    Devuelve un buffer dinámico que debe liberarse con free().
*/
    void* handle_read_file_tag(const char* punto_montaje, const char* tag, uint32_t offset, uint32_t size) {
            if (!tag || strlen(tag) == 0) {
            log_error(STORAGE_LOG, "Tag inválido recibido en READ");
            return NULL;
        }
        char files_path[512];
        snprintf(files_path, sizeof(files_path), "%s/Files", punto_montaje);

        // Leer el MD5 asociado al tag
        char tag_path[512];
        snprintf(tag_path, sizeof(tag_path), "%s/%s.txt", files_path, tag);

        FILE* f_tag = fopen(tag_path, "r");
        if (!f_tag) {
            log_error(STORAGE_LOG, "No se encontró el tag '%s'", tag);
            return NULL;
        }

        char md5_str[33];
        if (!fgets(md5_str, sizeof(md5_str), f_tag)) {
            fclose(f_tag);
            log_error(STORAGE_LOG, "Error leyendo MD5 del tag '%s'", tag);
            return NULL;
        }
        md5_str[strcspn(md5_str, "\n")] = 0; // eliminar salto de línea
        fclose(f_tag);

        // Abrir el archivo físico asociado al MD5
        char data_path[512];
        snprintf(data_path, sizeof(data_path), "%s/%s.bin", files_path, md5_str);

        FILE* f = fopen(data_path, "rb");
        if (!f) {
            log_error(STORAGE_LOG, "No se encontró archivo de datos '%s'", data_path);
            return NULL;
        }

        fseek(f, offset, SEEK_SET);
        void* buffer = malloc(size);
        if (!buffer) {
            fclose(f);
            log_error(STORAGE_LOG, "No se pudo reservar memoria para lectura");
            return NULL;
        }

        size_t read = fread(buffer, 1, size, f);
        fclose(f);

        log_info(STORAGE_LOG, "Lectura de %zu bytes desde '%s' (MD5: %s)", read, tag, md5_str);
        return buffer;
    }   


    char* calcular_md5(const void* data, size_t size) {
        unsigned char digest[MD5_DIGEST_LENGTH];
        MD5((unsigned char*)data, size, digest);

        char* md5_str = malloc(33); // 32 hex + '\0'
        for (int i = 0; i < MD5_DIGEST_LENGTH; i++)
            sprintf(&md5_str[i * 2], "%02x", digest[i]);

        return md5_str; // liberar luego con free()
    }

/*
    Elimina un archivo File:Tag del sistema de archivos.
    Elimina el archivo .txt que contiene el MD5 asociado al tag.
*/
void handle_delete_file_tag(const char* punto_montaje, const char* file_tag) {
    if (!file_tag || strlen(file_tag) == 0) {
        log_error(STORAGE_LOG, "File:Tag inválido recibido en DELETE");
        return;
    }
    
    char files_path[512];
    snprintf(files_path, sizeof(files_path), "%s/Files", punto_montaje);
    
    // Construir ruta del archivo tag
    char tag_path[512];
    snprintf(tag_path, sizeof(tag_path), "%s/%s.txt", files_path, file_tag);
    
    // Verificar si el archivo existe
    if (access(tag_path, F_OK) != 0) {
        log_warning(STORAGE_LOG, "El archivo '%s' no existe, no se puede eliminar", file_tag);
        return;
    }
    
    // Eliminar el archivo
    if (unlink(tag_path) == 0) {
        log_info(STORAGE_LOG, "Archivo '%s' eliminado exitosamente", file_tag);
    } else {
        log_error(STORAGE_LOG, "Error al eliminar archivo '%s': %s", file_tag, strerror(errno));
    }
}

