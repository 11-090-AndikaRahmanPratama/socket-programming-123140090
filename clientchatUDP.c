#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int sockfd;
struct sockaddr_in servaddr;
char username[32];

// Thread untuk menerima broadcast server
void *receive_handler(void *arg) {
    char buffer[BUFFER_SIZE];
    socklen_t len = sizeof(servaddr);
    while (1) {
        int n = recvfrom(sockfd, buffer, BUFFER_SIZE, MSG_WAITALL, (struct sockaddr *)&servaddr, &len);
        if (n > 0) {
            buffer[n] = '\0';
            printf("%s\n", buffer);
        }
    }
    return NULL;
}

int main() {
    char buffer[BUFFER_SIZE];

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    servaddr.sin_addr.s_addr = INADDR_ANY;

    printf("Masukkan Username: ");
    fgets(username, 32, stdin);
    username[strcspn(username, "\n")] = 0;

    // 1. Registrasi (JOIN)
    char join_msg[50];
    sprintf(join_msg, "JOIN: %s", username);
    sendto(sockfd, join_msg, strlen(join_msg), MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));

    printf("Terhubung ke server. Silakan chat.\n");

    // 2. Buat thread penerima
    pthread_t recv_thread;
    pthread_create(&recv_thread, NULL, receive_handler, NULL);

    // 3. Loop kirim pesan (Main thread)
    while (1) {
        fgets(buffer, BUFFER_SIZE, stdin);
        buffer[strcspn(buffer, "\n")] = 0;
        
        sendto(sockfd, buffer, strlen(buffer), MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));
    }

    close(sockfd);
    return 0;
}
              