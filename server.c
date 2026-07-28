/*
 * server.c
 *
 * Server di chat TCP multi-client.
 *
 * Gestisce piu' connessioni contemporaneamente usando select(): un solo
 * processo, un solo thread, nessun blocco. Ogni messaggio ricevuto da un
 * client viene ritrasmesso (broadcast) a tutti gli altri client collegati.
 *
 * Compilazione:  make        (oppure: gcc -Wall -o server server.c)
 * Esecuzione:    ./server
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

int main(void)
{
    int listener;                    /* socket in ascolto per nuove connessioni   */
    int clients[MAX_CLIENTS] = {0};  /* descrittori dei client connessi (0 = vuoto)*/
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);
    char buffer[BUFFER_SIZE];

    /* 1. Creazione del socket di ascolto (IPv4, TCP) */
    listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    /* Permette di riusare subito la porta dopo un riavvio del server */
    int opt = 1;
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }

    /* 2. Bind: associa il socket a indirizzo e porta */
    address.sin_family      = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;   /* accetta connessioni su ogni interfaccia */
    address.sin_port        = htons(PORT);

    if (bind(listener, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind");
        exit(EXIT_FAILURE);
    }

    /* 3. Listen: mette il socket in modalita' ascolto */
    if (listen(listener, 5) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    printf("Server avviato sulla porta %d. In attesa di connessioni...\n", PORT);

    /* 4. Ciclo principale: multiplexing con select() */
    while (1) {
        fd_set read_fds;
        FD_ZERO(&read_fds);

        /* Il socket di ascolto va sempre monitorato per nuove connessioni */
        FD_SET(listener, &read_fds);
        int max_fd = listener;

        /* Aggiungiamo tutti i client attivi all'insieme monitorato */
        for (int i = 0; i < MAX_CLIENTS; i++) {
            int fd = clients[i];
            if (fd > 0)
                FD_SET(fd, &read_fds);
            if (fd > max_fd)
                max_fd = fd;
        }

        /* select() si blocca finche' almeno un descrittore e' pronto a leggere */
        if (select(max_fd + 1, &read_fds, NULL, NULL, NULL) < 0) {
            perror("select");
            continue;
        }

        /* 4a. Nuova connessione in arrivo sul socket di ascolto */
        if (FD_ISSET(listener, &read_fds)) {
            int new_socket = accept(listener,
                                    (struct sockaddr *)&address, &addrlen);
            if (new_socket < 0) {
                perror("accept");
            } else {
                printf("Nuova connessione: socket %d da %s:%d\n",
                       new_socket,
                       inet_ntoa(address.sin_addr),
                       ntohs(address.sin_port));

                /* Inserisce il nuovo client nel primo slot libero */
                int added = 0;
                for (int i = 0; i < MAX_CLIENTS; i++) {
                    if (clients[i] == 0) {
                        clients[i] = new_socket;
                        added = 1;
                        break;
                    }
                }
                if (!added) {
                    printf("Numero massimo di client raggiunto, connessione rifiutata.\n");
                    close(new_socket);
                }
            }
        }

        /* 4b. Dati in arrivo da uno dei client gia' connessi */
        for (int i = 0; i < MAX_CLIENTS; i++) {
            int fd = clients[i];
            if (fd > 0 && FD_ISSET(fd, &read_fds)) {
                int nbytes = recv(fd, buffer, BUFFER_SIZE - 1, 0);

                if (nbytes <= 0) {
                    /* recv() <= 0 significa disconnessione o errore */
                    printf("Client sul socket %d disconnesso.\n", fd);
                    close(fd);
                    clients[i] = 0;
                } else {
                    buffer[nbytes] = '\0';

                    /* Costruiamo il messaggio con un prefisso identificativo */
                    char outgoing[BUFFER_SIZE + 32];
                    snprintf(outgoing, sizeof(outgoing),
                             "[Client %d]: %s", fd, buffer);

                    /* Broadcast: invia a tutti i client tranne il mittente */
                    for (int j = 0; j < MAX_CLIENTS; j++) {
                        int dest = clients[j];
                        if (dest > 0 && dest != fd) {
                            if (send(dest, outgoing, strlen(outgoing), 0) < 0)
                                perror("send");
                        }
                    }
                }
            }
        }
    }

    close(listener);
    return 0;
}
