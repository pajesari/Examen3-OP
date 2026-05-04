#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080
#define BUFFER_SIZE 1024

// hilopara manejar a los clintes
struct client_info {
    int socket;
};

void* worker(void*);

int main(int argc, char* argv[]) {
    pthread_t tid[2]; 
    char buffer[BUFFER_SIZE];


    int server_socket, client_socket;
    struct sockaddr_in server_addr;
    socklen_t addr_len = sizeof(server_addr);

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    // Bind
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        exit(EXIT_FAILURE);
    }
    // Listen
    if (listen(server_socket, 5) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }
    printf("Server listening on port %d...\n", PORT);

    // accepta solo a 2 clientes
    for (int i = 0; i < 2; i++) {
        client_socket = accept(server_socket, (struct sockaddr*)&server_addr, &addr_len);
        if (client_socket < 0) {
            perror("accept");
            exit(EXIT_FAILURE);
        }
        printf("Client %d connected.\n", i + 1);

        // Preparar a lo shilo 
        struct client_info* info = malloc(sizeof(struct client_info));
        info->socket = client_socket;

        if (pthread_create(&tid[i], NULL, worker, (void*)info) != 0) {
            perror("pthread_create");
            exit(EXIT_FAILURE);
        }
    }

    // esperando
    for (int i = 0; i < 2; i++) {
        pthread_join(tid[i], NULL);
    }

    close(server_socket);
    printf("Servidor cerrado tras procesar 2 clientes.\n");
    return 0;
}

void* worker(void* arg) {
    struct client_info* info = (struct client_info*)arg;
    int client_socket = info->socket;
    char buffer[BUFFER_SIZE];

    // Read message from client
    ssize_t bytes = read(client_socket, buffer, BUFFER_SIZE - 1);
    if (bytes > 0) {
        buffer[bytes] = '\0';
        
        for (int i = 0; buffer[i]; i++) {
            buffer[i] = toupper((unsigned char)buffer[i]);
        }
        
        printf("Processed message: %s\n", buffer);

        write(client_socket, buffer, strlen(buffer));
    }
    
    close(client_socket);
    free(info);
    return NULL;
}