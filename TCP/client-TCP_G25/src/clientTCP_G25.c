#if defined(_WIN32) || defined(WIN32)
#include <winsock2.h>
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

#define BUFFERSIZE 512

void clearwinsock() {
#if defined(_WIN32) || defined(WIN32)
    WSACleanup();
#endif
}

// Funzione di utilità per ricevere una stringa terminata da '\0' sullo stream TCP
int recv_string(int sock, char *buffer, int max_len) {
    int total = 0;
    while (total < max_len - 1) {
        int r = recv(sock, buffer + total, 1, 0);
        if (r <= 0) {
            return -1; // Connessione chiusa o errore
        }
        if (buffer[total] == '\0') {
            return total; // Fine stringa raggiunta
        }
        total++;
    }
    buffer[total] = '\0';
    return total;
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

    // 1. CREAZIONE DEL SOCKET DEL CLIENT
    int c_socket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (c_socket < 0) {
        printf("Errore nella creazione del socket.\n");
        clearwinsock();
        return -1;
    }

    // Passo 2: lettura da tastiera dell'IP del server e del numero di porta
    char ip_server[64];
    int port;

    printf("Inserisci l'indirizzo IP del server (es. 127.0.0.1): ");
    scanf("%63s", ip_server);

    printf("Inserisci il numero di porta del server (es. 5193): ");
    scanf("%d", &port);

    // Configurazione dell'indirizzo del server da contattare
    struct sockaddr_in sad;
    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    sad.sin_addr.s_addr = inet_addr(ip_server);
    sad.sin_port = htons((uint16_t)port);

    if (sad.sin_addr.s_addr == INADDR_NONE) {
        printf("Indirizzo IP non valido. Usa il formato numerico (es. 127.0.0.1).\n");
        closesocket(c_socket);
        clearwinsock();
        return -1;
    }

    // Passo 3: richiesta di connessione al server (CONNECT)
    if (connect(c_socket, (struct sockaddr *)&sad, sizeof(sad)) < 0) {
        printf("Errore nella connect(): impossibile raggiungere il server.\n");
        closesocket(c_socket);
        clearwinsock();
        return -1;
    }

    // Passo 6: riceve la stringa di conferma dal server e la stampa
    char buffer[BUFFERSIZE];
    if (recv_string(c_socket, buffer, BUFFERSIZE) < 0) {
        printf("Errore nella ricezione del messaggio di benvenuto.\n");
        closesocket(c_socket);
        clearwinsock();
        return -1;
    }
    printf("Messaggio dal server: %s\n", buffer);

    // Ciclo operativo (Passi 7 e 10)
    while (1) {
        int n1, n2, n3;

        // Passo 7: legge da standard input tre interi n1, n2 ed n3
        printf("\nInserisci tre interi (n1 n2 n3) separati da spazio: ");
        if (scanf("%d %d %d", &n1, &n2, &n3) != 3) {
            printf("Input non valido: inserisci esattamente tre numeri interi.\n");
            // Svuota eventuali caratteri non numerici rimasti nel buffer di tastiera
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF);
            continue;
        }

        // Converte i 3 interi in Network Byte Order (Big Endian) prima dell'invio
        int32_t numeri_net[3];
        numeri_net[0] = htonl((int32_t)n1);
        numeri_net[1] = htonl((int32_t)n2);
        numeri_net[2] = htonl((int32_t)n3);

        // Invia i 12 byte al server
        if (send(c_socket, (const char *)numeri_net, sizeof(numeri_net), 0) < 0) {
            printf("Errore nell'invio dei dati al server.\n");
            break;
        }

        // Passo 10: riceve la stringa dal server e la visualizza su stdout
        if (recv_string(c_socket, buffer, BUFFERSIZE) < 0) {
            printf("Connessione interrotta dal server.\n");
            break;
        }

        printf("Risposta dal server: %s\n", buffer);

        // Se la stringa corrisponde a "QUIT" chiude la connessione e termina
        if (strcmp(buffer, "QUIT") == 0) {
            printf("Chiusura connessione e terminazione del client.\n");
            break;
        }
        // Altrimenti il risultato res è già stato stampato e il ciclo torna al Passo 7
    }

    // Chiusura del socket e pulizia Winsock
    closesocket(c_socket);
    clearwinsock();
    return 0;
}
