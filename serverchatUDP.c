#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define MAX_CLIENTS 10

typedef struct {
    struct sockaddr_in addr;
    char username[32];
    int active; // 1 jika aktif
} client_t;

client_t clients[MAX_CLIENTS];
int client_count = 0;

// Cek apakah client sudah terdaftar berdasarkan IP dan Port
int find_client(struct sockaddr_in cliaddr) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active &&
            clients[i].addr.sin_addr.s_addr == cliaddr.sin_addr.s_addr &&
            clients[i].addr.sin_port == cliaddr.sin_port) {
            return i;
        }
    }
    return -1;
}

int main() {
    int sockfd;
    char buffer[BUFFER_SIZE];
    struct sockaddr_in servaddr, cliaddr;

    // Inisialisasi client list
    for(int i=0; i<MAX_CLIENTS; i++) clients[i].active = 0;

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(PORT);

    if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    printf("UDP Chat Server berjalan di port %d...\n", PORT);

    while (1) {
        socklen_t len = sizeof(cliaddr);
        int n = recvfrom(sockfd, buffer, BUFFER_SIZE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
        buffer[n] = '\0';
        
        // Menghapus newline
        buffer[strcspn(buffer, "\n")] = 0;

        // Logika JOIN
        if (strncmp(buffer, "JOIN:", 5) == 0) {
            int idx = find_client(cliaddr);
            if (idx == -1 && client_count < MAX_CLIENTS) {
                // Cari slot kosong
                for(int i=0; i<MAX_CLIENTS; i++) {
                    if (!clients[i].active) {
                        clients[i].addr = cliaddr;
                        strcpy(clients[i].username, buffer + 6); // Ambil nama setelah "JOIN: "
                        clients[i].active = 1;
                        client_count++;
                        printf("Client baru: %s bergabung.\n", clients[i].username);
                        break;
                    }
                }
            }
        } else {
            // Logika Broadcast Chat
            int sender_idx = find_client(cliaddr);
            if (sender_idx != -1) {
                char message[BUFFER_SIZE + 50];
                sprintf(message, "%s: %s", clients[sender_idx].username, buffer);
                printf("%s\n", message); // Log di server

                // Kirim ke semua client aktif KECUALI pengirim
                for (int i = 0; i < MAX_CLIENTS; i++) {
                    if (clients[i].active && i != sender_idx) {
                        sendto(sockfd, message, strlen(message), MSG_CONFIRM, 
                              (const struct sockaddr *)&clients[i].addr, sizeof(clients[i].addr));
                    }
                }
            }
        }
    }
    return 0;
}
          