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

#define BUFFERSIZE 512

void clearwinsock() {
#if defined(_WIN32) || defined(WIN32)
    WSACleanup();
#endif
}

// Controlla che la stringa contenga solo caratteri alfanumerici
int is_alphanumeric_string(const char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (!isalnum((unsigned char)str[i])) {
            return 0;
        }
    }
    return 1;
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

    // 1. CREAZIONE DEL SOCKET UDP
    int c_socket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (c_socket < 0) {
        printf("Errore nella creazione del socket UDP.\n");
        clearwinsock();
        return -1;
    }

    // Passo 1: lettura da tastiera del nome host e della porta del server
    char host_name[256];
    int port;

    printf("Inserisci il nome dell'host del server (es. localhost): ");
    scanf("%255s", host_name);

    printf("Inserisci il numero di porta del server (es. 5193): ");
    if (scanf("%d", &port) != 1) {
        printf("Numero di porta non valido.\n");
        closesocket(c_socket);
        clearwinsock();
        return -1;
    }

    // Svuota il carattere '\n' rimasto nel buffer di tastiera prima di usare fgets()
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);

    // Risoluzione DNS del nome host inserito
    struct hostent *server_host = gethostbyname(host_name);
    if (server_host == NULL) {
        printf("Errore DNS: impossibile risolvere l'host '%s'.\n", host_name);
        closesocket(c_socket);
        clearwinsock();
        return -1;
    }

    struct sockaddr_in sad;
    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    memcpy(&sad.sin_addr, server_host->h_addr_list[0], server_host->h_length);
    sad.sin_port = htons((uint16_t)port);

    // Passo 2: invio del messaggio iniziale al server
    char *init_msg = "Richiesta connessione client UDP";
    if (sendto(c_socket, init_msg, strlen(init_msg) + 1, 0,
               (struct sockaddr *)&sad, sizeof(sad)) < 0) {
        printf("Errore nell'invio del messaggio iniziale al server.\n");
        closesocket(c_socket);
        clearwinsock();
        return -1;
    }

    // Passo 5: riceve la stringa "OK" e la visualizza su stdout
    char buffer[BUFFERSIZE];
    struct sockaddr_in from_addr;
    socklen_t from_len = sizeof(from_addr);

    int rcvd = recvfrom(c_socket, buffer, BUFFERSIZE - 1, 0,
                        (struct sockaddr *)&from_addr, &from_len);
    if (rcvd < 0) {
        printf("Errore nella ricezione della conferma dal server.\n");
        closesocket(c_socket);
        clearwinsock();
        return -1;
    }
    buffer[rcvd] = '\0';
    printf("Risposta dal server: %s\n", buffer);

    // Ciclo operativo (Passi 6, 8 e 9)
    char input[BUFFERSIZE];
    while (1) {
        printf("\nInserisci una stringa alfanumerica (premi INVIO per terminare): ");
        if (fgets(input, BUFFERSIZE, stdin) == NULL) {
            break;
        }

        // Rimuove eventuali caratteri di fine riga (\r o \n)
        input[strcspn(input, "\r\n")] = '\0';

        // Passo 9: se l'utente inserisce la stringa vuota, il client termina
        if (strlen(input) == 0) {
            printf("Stringa vuota inserita. Chiusura del client.\n");
            break;
        }

        // Verifica che la stringa contenga solo caratteri alfanumerici (Passo 6)
        if (!is_alphanumeric_string(input)) {
            printf("Input non valido: inserisci solo caratteri alfanumerici (lettere e cifre).\n");
            continue;
        }

        // Passo 6: invia la stringa al server
        if (sendto(c_socket, input, strlen(input) + 1, 0,
                   (struct sockaddr *)&sad, sizeof(sad)) < 0) {
            printf("Errore nell'invio della stringa al server.\n");
            break;
        }

        // Riceve la stringa manipolata dal server
        from_len = sizeof(from_addr);
        rcvd = recvfrom(c_socket, buffer, BUFFERSIZE - 1, 0,
                        (struct sockaddr *)&from_addr, &from_len);
        if (rcvd < 0) {
            printf("Errore nella ricezione della risposta dal server.\n");
            break;
        }
        buffer[rcvd] = '\0';

        // Passo 8: visualizza sullo std output ogni vocale maiuscola ricevuta
        printf("Vocali maiuscole ricevute dal server: ");
        int found = 0;
        for (int i = 0; buffer[i] != '\0'; i++) {
            if (buffer[i] == 'A' || buffer[i] == 'E' || buffer[i] == 'I' ||
                buffer[i] == 'O' || buffer[i] == 'U') {
                printf("%c ", buffer[i]);
                found = 1;
            }
        }
        if (!found) {
            printf("(nessuna)");
        }
        printf("\n");
    }

    closesocket(c_socket);
    clearwinsock();
    return 0;
}
