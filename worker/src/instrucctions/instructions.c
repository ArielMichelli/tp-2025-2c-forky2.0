#include "./instructions.h"

void ejecutar_tarea(char *path, int *pc, int storage_fd, t_log *logger, t_config_worker *config)
{
    t_metadata *meta_asignacion = metadata_create(LOG_PROCESS);
    metadata_add(meta_asignacion, "pc", string_from_format("%d", pc));
    metadata_add(meta_asignacion, "path", string_from_format("%s", path));
    logger_info(logger, "Master asignó nuevo path al worker.", meta_asignacion);
    metadata_clear(meta_asignacion);

    char **instrucciones = leer_script(config->path_scripts, path);
    if (!instrucciones)
    {
        metadata_add(meta_asignacion, "ruta", string_from_format("%s", path));
        logger_error(logger, "No se pudo abrir el script", meta_asignacion);
        return;
    }

    for (int i = 0; instrucciones[i]; ++i)
    {
        t_inst_tipo tipo = identificar_instruccion(instrucciones[i]);
        metadata_add(meta_asignacion, "PC", string_from_format("%d", i));
        metadata_add(meta_asignacion, "tipo", string_from_format("%s", tipo == INST_CREATE ? "CREATE" : tipo == INST_TRUNCATE ? "TRUNCATE"
                                                                                                    : tipo == INST_WRITE      ? "WRITE"
                                                                                                    : tipo == INST_FLUSH      ? "FLUSH"
                                                                                                    : tipo == INST_COMMIT     ? "COMMIT"
                                                                                                    : tipo == INST_READ       ? "READ"
                                                                                                    : tipo == INST_TAG        ? "TAG"
                                                                                                    : tipo == INST_DELETE     ? "DELETE"
                                                                                                    : tipo == INST_END        ? "END"
                                                                                                                              : "UNKNOWN"));
        logger_info(logger, "Instrucción leida.", meta_asignacion);
        metadata_clear(meta_asignacion);

        switch (tipo)
        {
        case INST_CREATE:
            execute_create(instrucciones[i], logger, storage_fd);
            break;
        case INST_TRUNCATE:
            execute_truncate(instrucciones[i], logger, storage_fd);
            break;
        case INST_WRITE:
            execute_write(instrucciones[i], logger);
            break;
        case INST_READ:
            execute_read(instrucciones[i], logger);
        // case INST_FLUSH:
        //     execute_flush(instrucciones[i], logger, storage_fd);
            break;
        // case INST_COMMIT:
        //     execute_commit(instrucciones[i], logger, storage_fd);
        //     break; 
        case INST_TAG:
            execute_tag(instrucciones[i], logger, storage_fd);
            break;
        case INST_DELETE:
            execute_delete(instrucciones[i], logger, storage_fd);
            break;
        case INST_END:
            break;
        default:
            break;
        }

        sleep(3); /* WAIT: 1 segundos entre instrucción e instrucción */
    }

    free(instrucciones[0]);
    free(instrucciones);
}

static t_inst_tipo identificar_instruccion(const char *linea)
{
    if (strncmp(linea, "CREATE ", 7) == 0)
        return INST_CREATE;
    if (strncmp(linea, "TRUNCATE ", 9) == 0)
        return INST_TRUNCATE;
    if (strncmp(linea, "WRITE ", 6) == 0)
        return INST_WRITE;
    if (strncmp(linea, "FLUSH ", 6) == 0)
        return INST_FLUSH;
    if (strncmp(linea, "COMMIT ", 7) == 0)
        return INST_COMMIT;
    if (strncmp(linea, "READ ", 5) == 0)
        return INST_READ;
    if (strncmp(linea, "TAG ", 4) == 0)
        return INST_TAG;
    if (strncmp(linea, "DELETE ", 7) == 0)
        return INST_DELETE;
    if (strncmp(linea, "END", 3) == 0)
        return INST_END;
    return INST_UNK;
}

static char *read_file_to_string(const char *full_path, size_t *len_out)
{
    FILE *f = fopen(full_path, "rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    rewind(f);
    char *buf = malloc(len + 1);
    if (!buf)
    {
        fclose(f);
        return NULL;
    }
    size_t read = fread(buf, 1, len, f);
    buf[read] = '\0';
    if (len_out)
        *len_out = read;
    fclose(f);
    return buf;
}

static char **split_lines(char *text, const char *delim)
{
    int lines = 0;
    char *tmp = strtok(strdup(text), delim);
    while (tmp)
    {
        ++lines;
        tmp = strtok(NULL, delim);
    }
    char **array = malloc((lines + 1) * sizeof(char *));
    if (!array)
        return NULL;
    int i = 0;
    tmp = strtok(text, delim);
    while (tmp)
    {
        array[i++] = tmp;
        tmp = strtok(NULL, delim);
    }
    array[i] = NULL;
    return array;
}

char **leer_script(const char *path_scripts, const char *nombre_instruccion)
{
    size_t len = strlen(path_scripts) + strlen(nombre_instruccion) + 2;
    char *full_path = malloc(len);
    snprintf(full_path, len, "%s/%s", path_scripts, nombre_instruccion);
    size_t file_len;
    char *contenido = read_file_to_string(full_path, &file_len);
    free(full_path);
    if (!contenido)
        return NULL;
    char **lineas = split_lines(contenido, "\r\n");
    if (!lineas)
    {
        free(contenido);
        return NULL;
    }
    return lineas;
}