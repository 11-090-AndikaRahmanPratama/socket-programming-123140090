#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 8080
#define BUFFER_SIZE 1024

char name[32];
int sockfd = 0;
volatile int stop_flag = 0;

void str_trim_lf(char* arr, int length) {
  int i;
  for (i = 0; i < length; i++) {
    if (arr[i] == '\n') {
      arr[i] = '\0';
      break;
    }
  }
}

// Thread untuk mengirim pesan
void *send_msg_handler(void *arg) {
  char buffer[BUFFER_SIZE] = {};
  while(1) {
        fgets(buffer, BUFFER_SIZE, stdin);
    str_trim_lf(buffer, BUFFER_SIZE);
    
    if (strcmp(buffer, "exit") == 0) {
        stop_flag = 1;
        break;
    } else {
        send(sockfd, buffer, strlen(buffer), 0);
    }
    bzero(buffer, BUFFER_SIZE);
  }
  return NULL;
}

// Thread untuk menerima pesan
void *recv_msg_handler(void *arg) {
        char message[BUFFER_SIZE] = {};
  while (1) {
    int receive = recv(sockfd, message, BUFFER_SIZE, 0);
    if (receive > 0) {
      printf("%s", message);
      bzero(message, BUFFER_SIZE);
    } else if (receive == 0) {
      break;
    } else { 
        // Error atau disconnect
    }
  }
  return NULL;
}

int main() {
    struct sockaddr_in serv_addr;

    printf("Masukkan Nama Anda: ");
    fgets(name, 32, stdin);
    str_trim_lf(name, strlen(name));

    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("Socket creation error \n");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1"); // Localhost

    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("Connection Failed \n");
        return -1;
    }

    // Kirim nama sebagai paket pertama
    send(sockfd, name, 32, 0);

    printf("=== WELCOME TO CHAT ROOM ===\n");

    pthread_t send_msg_thread;
    if(pthread_create(&send_msg_thread, NULL, (void *) send_msg_handler, NULL) != 0){
        printf("ERROR: pthread\n");
        return EXIT_FAILURE;
    }

    pthread_t recv_msg_thread;
    if(pthread_create(&recv_msg_thread, NULL, (void *) recv_msg_handler, NULL) != 0){
        printf("ERROR: pthread\n");
        return EXIT_FAILURE;
    }

    while (1){
        if(stop_flag){
            printf("\nBye\n");
            break;
        }
    }
    close(sockfd);
    return 0;
}
      