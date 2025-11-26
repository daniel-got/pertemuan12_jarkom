#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 4950
#define MAX_CLIENTS 50
#define BUFFER_SZ 2048

// Struktur untuk menyimpan data client yang "terdaftar"
typedef struct {
    struct sockaddr_in addr;
    char username[32];
} client_t;

client_t clients[MAX_CLIENTS];
int client_count = 0;

// Fungsi helper: Memeriksa apakah dua alamat (IP & Port) sama
int is_same_address(struct sockaddr_in a, struct sockaddr_in b) {
    return (a.sin_addr.s_addr == b.sin_addr.s_addr) && (a.sin_port == b.sin_port);
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    char buffer[BUFFER_SZ];
    socklen_t addr_len;

    // 1. Buat Socket UDP
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // 2. Konfigurasi Server
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    // 3. Bind
    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    printf("=== UDP BROADCAST SERVER BERJALAN DI PORT %d ===\n", PORT);
    printf("Menunggu paket...\n");

    while (1) {
        addr_len = sizeof(client_addr);
        memset(buffer, 0, BUFFER_SZ);

        // Menerima paket dari SIAPAPUN
        int n = recvfrom(sockfd, buffer, BUFFER_SZ, 0, (struct sockaddr *)&client_addr, &addr_len);
        if (n < 0) continue;

        // Hilangkan newline
        buffer[strcspn(buffer, "\n")] = 0;

        // --- LOGIKA REGISTRASI ---
        if (strncmp(buffer, "JOIN : ", 7) == 0) {
            // Cek apakah client sudah ada (berdasarkan IP/Port)
            int found = 0;
            for (int i = 0; i < client_count; i++) {
                if (is_same_address(clients[i].addr, client_addr)) {
                    found = 1;
                    break;
                }
            }

            if (!found && client_count < MAX_CLIENTS) {
                // Simpan Client Baru
                clients[client_count].addr = client_addr;
                char *name_part = buffer + 7; // Ambil nama setelah "JOIN : "
                strncpy(clients[client_count].username, name_part, 31);
                
                printf("[LOG] Client Baru Terdaftar: %s (%s:%d)\n", 
                        clients[client_count].username, 
                        inet_ntoa(client_addr.sin_addr), 
                        ntohs(client_addr.sin_port));
                
                // Opsional: Beritahu client bahwa dia berhasil join
                char *ack = "SERVER: Anda berhasil bergabung.";
                sendto(sockfd, ack, strlen(ack), 0, (struct sockaddr*)&client_addr, addr_len);
                
                client_count++;
            }
        } 
        // --- LOGIKA BROADCAST ---
        else {
            // Cari siapa pengirimnya
            char sender_name[32] = "Unknown";
            int known_sender = 0;
            int sender_index = -1;

            for (int i = 0; i < client_count; i++) {
                if (is_same_address(clients[i].addr, client_addr)) {
                    strcpy(sender_name, clients[i].username);
                    known_sender = 1;
                    sender_index = i;
                    break;
                }
            }

            if (known_sender) {
                char broadcast_msg[BUFFER_SZ + 50];
                sprintf(broadcast_msg, "[%s]: %s", sender_name, buffer);
                printf("[BROADCAST] %s\n", broadcast_msg);

                // Kirim ke SEMUA client TERDAFTAR (kecuali pengirim)
                for (int i = 0; i < client_count; i++) {
                    if (i != sender_index) { // Jangan kirim balik ke pengirim (echo)
                        sendto(sockfd, broadcast_msg, strlen(broadcast_msg), 0,
                               (struct sockaddr *)&clients[i].addr, sizeof(clients[i].addr));
                    }
                }
            } else {
                // Jika pengirim belum JOIN, abaikan atau suruh JOIN
                char *err = "ERROR: Anda belum terdaftar. Kirim 'JOIN : <nama>' dahulu.";
                sendto(sockfd, err, strlen(err), 0, (struct sockaddr*)&client_addr, addr_len);
            }
        }
    }
    return 0;
}
