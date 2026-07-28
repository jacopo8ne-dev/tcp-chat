/*
 * client.c
 *
 * Client per il server di chat TCP.
 *
 * Si connette al server e, tramite select(), gestisce contemporaneamente:
 *   - l'input da tastiera (stdin), da inviare al server;
 *   - i messaggi in arrivo dal server, da stampare a schermo.
 *
 * Compilazione:  make        (oppure: gcc -Wall -o client client.c)
 * Esecuzione:    ./client 127.0.0.1      (indirizzo IP del server)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "common.h"

int main(int argc, char *argv[])
{
    /* Se non viene passato un indirizzo, usa il localhost */
    const char *server_ip = (argc > 1) ? argv[1] : "127.0.0.1";

    /* 1. Creazione del socket */
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(PORT);

    /* Converte l'indirizzo IP da testo a formato binario */
    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        fprintf(stderr, "Indirizzo IP non valido: %s\n", server_ip);
        exit(EXIT_FAILURE);
    }

    /* 2. Connessione al server */
    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        exit(EXIT_FAILURE);
    }

    printf("Connesso al server %s:%d. Scrivi un messaggio e premi Invio.\n",
           server_ip, PORT);

    char buffer[BUFFER_SIZE];

    /* 3. Ciclo principale: monitora insieme stdin e il socket */
    while (1) {
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(STDIN_FILENO, &read_fds);   /* input da tastiera */
        FD_SET(sockfd, &read_fds);         /* dati dal server   */

        int max_fd = (sockfd > STDIN_FILENO) ? sockfd : STDIN_FILENO;

        if (select(max_fd + 1, &read_fds, NULL, NULL, NULL) < 0) {
            perror("select");
            break;
        }

        /* 3a. L'utente ha scritto qualcosa: inviamolo al server */
        if (FD_ISSET(STDIN_FILENO, &read_fds)) {
            if (fgets(buffer, BUFFER_SIZE, stdin) == NULL)
                break;   /* EOF (Ctrl+D): chiudiamo */
            if (send(sockfd, buffer, strlen(buffer), 0) < 0) {
                perror("send");
                break;
            }
        }

        /* 3b. E' arrivato un messaggio dal server: stampiamolo */
        if (FD_ISSET(sockfd, &read_fds)) {
            int nbytes = recv(sockfd, buffer, BUFFER_SIZE - 1, 0);
            if (nbytes <= 0) {
                printf("Connessione chiusa dal server.\n");
                break;
            }
            buffer[nbytes] = '\0';
            printf("%s", buffer);
            fflush(stdout);
        }
    }

    close(sockfd);
    return 0;
}
