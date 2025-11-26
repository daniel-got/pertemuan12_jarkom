#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>

#define LENGTH 2048
#define PORT 4444

// Global variables
int sockfd = 0;
char name[32];

// --- PROTOTYPE FUNGSI (TAMBAHAN PENTING) ---
void str_write_prompt();

void str_trim_lf (char* arr, int length) {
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
  char message[LENGTH] = {};
  char buffer[LENGTH + 32] = {};

  while(1) {
    str_write_prompt();
    fgets(message, LENGTH, stdin);
    str_trim_lf(message, LENGTH);

    if (strcmp(message, "exit") == 0) {
      break;
    } else {
      sprintf(buffer, "%s: %s\n", name, message);
      send(sockfd, buffer, strlen(buffer), 0);
    }

    bzero(message, LENGTH);
    bzero(buffer, LENGTH + 32);
  }
  // Flag disconnect
  exit(0);
}

// Thread untuk menerima pesan
void *recv_msg_handler(void *arg) {
  char message[LENGTH] = {};
  while (1) {
    int receive = recv(sockfd, message, LENGTH, 0);
    if (receive > 0) {
      printf("\r%s", message); // \r untuk overwrite prompt "> "
      str_write_prompt(); // Tampilkan prompt lagi
      fflush(stdout);
    } else if (receive == 0) {
      break;
    }
    memset(message, 0, sizeof(message));
  }
  return NULL;
}

void str_write_prompt() {
    printf("> ");
    fflush(stdout);
}

int main(int argc, char **argv){
    if(argc != 2){
        printf("Usage: %s <server_ip>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *ip = argv[1];

    printf("Masukkan Username: ");
    fgets(name, 32, stdin);
    str_trim_lf(name, strlen(name));

    if (strlen(name) > 32 || strlen(name) < 2){
        printf("Username harus 2-30 karakter.\n");
        return EXIT_FAILURE;
    }

    struct sockaddr_in server_addr;

    // Socket settings
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(ip);
    server_addr.sin_port = htons(PORT);

    // Connect to Server
    int err = connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr));
    if (err == -1) {
        printf("ERROR: connect\n");
        return EXIT_FAILURE;
    }

    // Kirim username saat koneksi awal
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
        sleep(1);
    }

    close(sockfd);
    return EXIT_SUCCESS;
}
