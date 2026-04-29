#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include "creme.h"

#define PORT_SERVEUR 9998
#define LBUF 1024

pid_t pid_serveur = -1;

void envoyer_au_serveur(char *buf, int len) {
    int sid = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in serv;
    memset(&serv, 0, sizeof(serv));
    serv.sin_family = AF_INET;
    serv.sin_port = htons(PORT_SERVEUR);
    serv.sin_addr.s_addr = inet_addr("127.0.0.1");
    sendto(sid, buf, len, 0, (struct sockaddr *)&serv, sizeof(serv));
    close(sid);
}

int do_beuip(int argc, char *argv[]) {
    if (argc < 2) return 1;
    if (strcmp(argv[1], "start") == 0 && argc == 3) {
        pid_serveur = fork();
        if (pid_serveur == 0) {
            execl("./servbeuip", "servbeuip", argv[2], NULL);
            exit(1);
        }
    } else if (strcmp(argv[1], "stop") == 0) {
        if (pid_serveur != -1) {
            kill(pid_serveur, SIGTERM);
            pid_serveur = -1;
        }
    }
    return 0;
}

int do_mess(int argc, char *argv[]) {
    char buf[LBUF];
    if (argc < 2) return 1;
    if (strcmp(argv[1], "liste") == 0) {
        buf[0] = '3';
        envoyer_au_serveur(buf, 1);
    } else if (strcmp(argv[1], "all") == 0 && argc >= 3) {
        buf[0] = '5';
        strcpy(buf + 1, argv[2]);
        envoyer_au_serveur(buf, 1 + strlen(argv[2]) + 1);
    } else if (argc >= 3) {
        buf[0] = '4';
        strcpy(buf + 1, argv[1]);
        int p_len = strlen(argv[1]);
        buf[1 + p_len] = '\0';
        strcpy(buf + 1 + p_len + 1, argv[2]);
        envoyer_au_serveur(buf, 1 + p_len + 1 + strlen(argv[2]) + 1);
    }
    return 0;
}