#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define SERVER_PORT 4950
#define BUFFER_SZ 2048

int sockfd;
struct sockaddr_in server_addr;

// Thread khusus untuk mendengarkan pesan dari server (BROADCAST RECEIVER)
void *receive_handler(void *arg) {
    char buffer[BUFFER_SZ];
    struct sockaddr_in from_addr;
    socklen_t addr_len = sizeof(from_addr);

    while (1) {
        memset(buffer, 0, BUFFER_SZ);
        int n = recvfrom(sockfd, buffer, BUFFER_SZ, 0, (struct sockaddr *)&from_addr, &addr_len);
        if (n > 0) {
            // Hapus baris kosong input sebelumnya agar tampilan rapi
            printf("\r%s\n", buffer); 
            printf("> "); // Tampilkan prompt lagi
            fflush(stdout);
        }
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        printf("Usage: %s <server_ip>\n", argv[0]);
        exit(1);
    }

    char *server_ip = argv[1];
    char username[32];
    char message[BUFFER_SZ];
    char buffer[BUFFER_SZ];

    // 1. Buat Socket
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(1);
    }

    // 2. Setup Alamat Server
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(server_ip);

    // 3. Input Username & Kirim Packet Registrasi "JOIN"
    printf("Masukkan Username: ");
    fgets(username, 32, stdin);
    username[strcspn(username, "\n")] = 0; // Hapus newline

    // Format protokol: JOIN : <username>
    sprintf(buffer, "JOIN : %s", username);
    sendto(sockfd, buffer, strlen(buffer), 0, (const struct sockaddr *)&server_addr, sizeof(server_addr));

    printf("=== SELAMAT DATANG DI CHAT UDP ===\n");

    // 4. Jalankan Thread Penerima
    pthread_t recv_thread;
    if (pthread_create(&recv_thread, NULL, receive_handler, NULL) != 0) {
        perror("Gagal membuat thread");
        return 1;
    }

    // 5. Main Loop: Mengirim Pesan
    while (1) {
        printf("> ");
        fgets(message, BUFFER_SZ, stdin);
        
        // Hapus newline agar rapi di server
        message[strcspn(message, "\n")] = 0;

        if (strlen(message) > 0) {
            sendto(sockfd, message, strlen(message), 0, (const struct sockaddr *)&server_addr, sizeof(server_addr));
        }
    }

    close(sockfd);
    return 0;
}
