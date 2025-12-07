#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 8080
#define MAX_CLIENTS 10
#define BUFFER_SIZE 1024

// Struktur untuk menyimpan data client
typedef struct {
    struct sockaddr_in address;
    int sockfd;
    int uid;
    char name[32];
} client_t;

client_t *clients[MAX_CLIENTS];
pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;
int uid = 10;

// Fungsi utilitas untuk membersihkan string (menghapus \r\n)
void str_trim_lf(char* arr, int length) {
  int i;
  for (i = 0; i < length; i++) {
    if (arr[i] == '\n') {
      arr[i] = '\0';
      break;
    }
  }
}

// Tambah client ke queue
void queue_add(client_t *cl){
        pthread_mutex_lock(&clients_mutex);
        for(int i=0; i < MAX_CLIENTS; ++i){
                if(!clients[i]){
                        clients[i] = cl;
                        break;
                }
        }
        pthread_mutex_unlock(&clients_mutex);
}

// Hapus client dari queue
void queue_remove(int uid){
        pthread_mutex_lock(&clients_mutex);
        for(int i=0; i < MAX_CLIENTS; ++i){
                if(clients[i]){
                        if(clients[i]->uid == uid){
                                clients[i] = NULL;
                                break;
                        }
                }
        }
        pthread_mutex_unlock(&clients_mutex);
}

// Kirim pesan ke semua client kecuali pengirim
void send_message(char *s, int uid){
        pthread_mutex_lock(&clients_mutex);
        for(int i=0; i<MAX_CLIENTS; ++i){
                if(clients[i]){
                        if(clients[i]->uid != uid){
                                if(write(clients[i]->sockfd, s, strlen(s)) < 0){
                                        perror("ERROR: write to descriptor failed");
                                        break;
                                }
                        }
                }
        }
        pthread_mutex_unlock(&clients_mutex);
}

// Handler komunikasi per client
void *handle_client(void *arg){
        char buff_out[BUFFER_SIZE];
        char name[32];
        int leave_flag = 0;

        client_t *cli = (client_t *)arg;

        // Nama sudah dikirim saat connect (diimplementasikan di client)
        if(recv(cli->sockfd, name, 32, 0) <= 0 || strlen(name) < 2){
                printf("Nama tidak valid.\n");
                leave_flag = 1;
        } else {
                strcpy(cli->name, name);
                sprintf(buff_out, "%s telah bergabung\n", cli->name);
                printf("%s", buff_out);
                send_message(buff_out, cli->uid);
        }

        bzero(buff_out, BUFFER_SIZE);

        while(1){
                if (leave_flag) {
                        break;
                }
                int receive = recv(cli->sockfd, buff_out, BUFFER_SIZE, 0);
                if (receive > 0){
                        if(strlen(buff_out) > 0){
                                str_trim_lf(buff_out, strlen(buff_out));
                char message_with_name[BUFFER_SIZE + 32];
                sprintf(message_with_name, "%s: %s\n", cli->name, buff_out);
                                send_message(message_with_name, cli->uid);
                printf("%s", message_with_name); // Log di server
                        }
                } else if (receive == 0 || strcmp(buff_out, "exit") == 0){
                        sprintf(buff_out, "%s telah keluar\n", cli->name);
                        printf("%s", buff_out);
                        send_message(buff_out, cli->uid);
                        leave_flag = 1;
                } else {
                        printf("ERROR: -1\n");
                        leave_flag = 1;
                }
                bzero(buff_out, BUFFER_SIZE);
        }

        close(cli->sockfd);
        queue_remove(cli->uid);
        free(cli);
        pthread_detach(pthread_self());
        return NULL;
}

int main(int argc, char **argv){
        int listenfd = 0, connfd = 0;
        struct sockaddr_in serv_addr;
        struct sockaddr_in cli_addr;
        pthread_t tid;

        // Socket setup
        listenfd = socket(AF_INET, SOCK_STREAM, 0);
        serv_addr.sin_family = AF_INET;
        serv_addr.sin_addr.s_addr = INADDR_ANY;
        serv_addr.sin_port = htons(PORT);

    // Bind & Listen
        if(bind(listenfd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0){
                perror("Socket bind failed");
                return EXIT_FAILURE;
        }

        if (listen(listenfd, 10) < 0) {
                perror("Socket listen failed");
                return EXIT_FAILURE;
        }

        printf("=== CHAT ROOM SERVER (TCP) ===\n");

        while(1){
                socklen_t clilen = sizeof(cli_addr);
                connfd = accept(listenfd, (struct sockaddr*)&cli_addr, &clilen);

                // Konfigurasi client baru
                client_t *cli = (client_t *)malloc(sizeof(client_t));
                cli->address = cli_addr;
                cli->sockfd = connfd;
                cli->uid = uid++;

                // Tambahkan ke queue dan buat thread
                queue_add(cli);
                pthread_create(&tid, NULL, &handle_client, (void*)cli);
                sleep(1);
        }
        return EXIT_SUCCESS;
}
         