#if defined(_WIN32) || defined(WIN32)
#include <winsock2.h>
typedef int socklen_t;
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

#define PROTOPORT 5193     // Porta di ascolto del server UDP
#define BUFFERSIZE 512     // Dimensione massima del datagramma testuale
#define MAX_CLIENTS 64     // Numero massimo di sessioni client tracciate

typedef struct {
    uint32_t ip;
    uint16_t port;
} ClientEndpoint;

void clearwinsock() {
#if defined(_WIN32) || defined(WIN32)
    WSACleanup();
#endif
}

// Verifica se il client (IP + porta) ha già inviato il messaggio iniziale
int is_known_client(ClientEndpoint *clients, int count, uint32_t ip, uint16_t port) {
    for (int i = 0; i < count; i++) {
        if (clients[i].ip == ip && clients[i].port == port) {
            return 1;
        }
    }
    return 0;
}

// Converte in maiuscolo tutte le vocali presenti nella stringa
void uppercase_vowels(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        char c = (char)tolower((unsigned char)str[i]);
        if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') {
            str[i] = (char)toupper((unsigned char)str[i]);
        }
    }
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);

#if defined(_WIN32) || defined(WIN32)
    WSADATA wsa_data;
    int result = WSAStartup(MAKEWORD(2, 2), &wsa_data);
    if (result != 0) {
        printf("Errore nell'inizializzazione di Winsock (WSAStartup)\n");
        return -1;
    }
#endif

    // 1. CREAZIONE DEL SOCKET UDP (SOCK_DGRAM)
    int my_socket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (my_socket < 0) {
        printf("Errore nella creazione del socket UDP.\n");
        clearwinsock();
        return -1;
    }

    // 2. CONFIGURAZIONE INDIRIZZO E BIND
    struct sockaddr_in sad;
    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    sad.sin_addr.s_addr = inet_addr("0.0.0.0");
    sad.sin_port = htons(PROTOPORT);

    if (bind(my_socket, (struct sockaddr *)&sad, sizeof(sad)) < 0) {
        printf("Errore nella bind() sulla porta %d.\n", PROTOPORT);
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    printf("Server UDP avviato e in ascolto sulla porta %d...\n", PROTOPORT);

    ClientEndpoint known_clients[MAX_CLIENTS];
    int client_count = 0;
    int next_slot = 0;

    struct sockaddr_in cad;
    socklen_t client_len;
    char buffer[BUFFERSIZE];

    // Ciclo infinito: il server UDP resta sempre in attesa di datagrammi (Passo 10)
    while (1) {
        client_len = sizeof(cad);
        memset(buffer, 0, BUFFERSIZE);

        int rcvd = recvfrom(my_socket, buffer, BUFFERSIZE - 1, 0,
                            (struct sockaddr *)&cad, &client_len);
        if (rcvd < 0) {
            printf("Errore nella recvfrom().\n");
            continue;
        }
        buffer[rcvd] = '\0';

        uint32_t c_ip = cad.sin_addr.s_addr;
        uint16_t c_port = cad.sin_port;

        if (!is_known_client(known_clients, client_count, c_ip, c_port)) {
            // Registra il nuovo client nella tabella circolare
            known_clients[next_slot].ip = c_ip;
            known_clients[next_slot].port = c_port;
            next_slot = (next_slot + 1) % MAX_CLIENTS;
            if (client_count < MAX_CLIENTS) {
                client_count++;
            }

            // Risoluzione DNS inversa per ottenere il nome host del client
            struct hostent *client_host = gethostbyaddr((const char *)&cad.sin_addr,
                                                        sizeof(cad.sin_addr), AF_INET);
            const char *hostname = (client_host != NULL && client_host->h_name != NULL)
                                       ? client_host->h_name
                                       : inet_ntoa(cad.sin_addr);

            // Passo 3: stampa messaggio ricevuto e nome host del client
            printf("MSG ricevuto dal client con nomehost: %s (messaggio: \"%s\")\n",
                   hostname, buffer);

            // Passo 4: invia la stringa "OK" al client
            char *ok_msg = "OK";
            if (sendto(my_socket, ok_msg, strlen(ok_msg) + 1, 0,
                       (struct sockaddr *)&cad, client_len) < 0) {
                printf("Errore nell'invio di OK al client.\n");
            }
        } else {
            // Passo 7: converte in MAIUSCOLO le vocali e rinvia la stringa manipolata
            uppercase_vowels(buffer);
            if (sendto(my_socket, buffer, strlen(buffer) + 1, 0,
                       (struct sockaddr *)&cad, client_len) < 0) {
                printf("Errore nell'invio della stringa manipolata.\n");
            }
        }
    }

    closesocket(my_socket);
    clearwinsock();
    return 0;
}
