#if defined(_WIN32) || defined(WIN32)
#include <winsock2.h>
typedef int socklen_t;
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define PROTOPORT 5193   // Porta di default del server (Passo 1)
#define QLEN 5           // Dimensione coda richieste pendenti
#define BUFFERSIZE 512   // Dimensione buffer per invio stringhe

void clearwinsock() {
#if defined(_WIN32) || defined(WIN32)
    WSACleanup();
#endif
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

    // 1. CREAZIONE DEL SOCKET DI ASCOLTO
    int my_socket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (my_socket < 0) {
        printf("Errore nella creazione del socket.\n");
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

    // 3. MESSA IN ASCOLTO (Passo 1)
    if (listen(my_socket, QLEN) < 0) {
        printf("Errore nella listen().\n");
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    printf("Server avviato e in ascolto sulla porta %d...\n", PROTOPORT);

    struct sockaddr_in cad; // Struttura che ospiterà l'indirizzo del client connesso
    socklen_t client_len;

    // CICLO ESTERNO: il server resta sempre in ascolto (Passi 1 e 11)
    while (1) {
        client_len = sizeof(cad);
        // accept() blocca il server finché un client non richiede la connessione
        int client_socket = accept(my_socket, (struct sockaddr *)&cad, &client_len);
        if (client_socket < 0) {
            printf("Errore nella accept().\n");
            continue;
        }

        // Passo 4: stampa l'IP del client connesso
        printf("connesso con il client il cui nome IP: %s\n", inet_ntoa(cad.sin_addr));

        // Passo 5: invia al client la stringa "connessione avvenuta" (incluso '\0')
        char *welcome_msg = "connessione avvenuta";
        if (send(client_socket, welcome_msg, strlen(welcome_msg) + 1, 0) < 0) {
            printf("Errore nell'invio del messaggio di benvenuto.\n");
            closesocket(client_socket);
            continue;
        }

        // CICLO INTERNO: riceve triplette di interi finché res != 100 (Passi 8 e 9)
        while (1) {
            int32_t numeri_net[3];
            int total_rcvd = 0;
            int bytes_to_read = sizeof(numeri_net);
            char *buf_ptr = (char *)numeri_net;
            int client_disconnected = 0;

            // Lettura garantita di tutti i 12 byte (3 interi da 4 byte) sullo stream TCP
            while (total_rcvd < bytes_to_read) {
                int r = recv(client_socket, buf_ptr + total_rcvd, bytes_to_read - total_rcvd, 0);
                if (r <= 0) {
                    client_disconnected = 1;
                    break;
                }
                total_rcvd += r;
            }

            if (client_disconnected) {
                printf("Il client si e' disconnesso.\n");
                break;
            }

            // Converte i 3 interi dal Network Byte Order al formato della macchina host
            int n1 = (int)ntohl(numeri_net[0]);
            int n2 = (int)ntohl(numeri_net[1]);
            int n3 = (int)ntohl(numeri_net[2]);

            // Passo 8: calcola n1 + n2 - n3 e stampa il risultato
            int res = n1 + n2 - n3;
            printf("la somma di %d+%d-%d=%d\n", n1, n2, n3, res);

            // Passo 9: se res == 100 invia "QUIT", altrimenti invia res come stringa
            char out_buffer[BUFFERSIZE];
            if (res == 100) {
                strcpy(out_buffer, "QUIT");
            } else {
                sprintf(out_buffer, "%d", res);
            }

            if (send(client_socket, out_buffer, strlen(out_buffer) + 1, 0) < 0) {
                printf("Errore nell'invio del risultato al client.\n");
                break;
            }

            // Se res == 100 il client chiuderà la connessione: usciamo dal ciclo interno
            if (res == 100) {
                break;
            }
        }

        // Chiude solo il socket del client corrente; my_socket resta in ascolto (Passo 11)
        closesocket(client_socket);
    }

    closesocket(my_socket);
    clearwinsock();
    return 0;
}
