// #include "main.h"
// #include <pthread.h>
// #include <unistd.h>
// #include <stdio.h>

// extern t_list *clientes;
// extern pthread_mutex_t clientes_mutex;

// void* escuchar_cliente(void* arg) {
//     t_client_connection *cliente = (t_client_connection*)arg;
//     char buffer[1];

//     while (true) {
//         ssize_t bytes = recv(cliente->socket_conn, buffer, 1, MSG_PEEK);
//         if (bytes == 0 || bytes == -1) {

//             pthread_mutex_lock(&clientes_mutex);
//             list_remove_element(clientes, cliente);
//             pthread_mutex_unlock(&clientes_mutex);

//             close(cliente->socket_conn);
//             free(cliente);
//             break;
//         }
//         usleep(500000); // 0.5s
//     }

//     return NULL;
// }