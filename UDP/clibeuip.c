#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT_SERVEUR 9998
#define IP_LOCAL "127.0.0.1"

int main(int argc, char *argv[]) {
    // 1. Contrôle strict de l'utilisation
    if (argc < 2) {
        fprintf(stderr, "Utilisation incorrecte.\n");
        fprintf(stderr, "Commandes disponibles :\n");
        fprintf(stderr, "  %s liste\n", argv[0]);
        fprintf(stderr, "  %s msg <pseudo> <message>\n", argv[0]);
        fprintf(stderr, "  %s bcast <message>\n", argv[0]);
        exit(1);
    }

    int sid;
    struct sockaddr_in serv;

    // 2. Création du socket client
    if ((sid = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        perror("socket"); exit(2);
    }

    // 3. Ciblage du serveur local
    memset(&serv, 0, sizeof(serv));
    serv.sin_family = AF_INET;
    serv.sin_port = htons(PORT_SERVEUR);
    serv.sin_addr.s_addr = inet_addr(IP_LOCAL);

    char buf[512];
    int len = 0;

    // 4. Forgeage de la requête selon l'argument
    if (strcmp(argv[1], "liste") == 0) {
        // Code 3 : Demande de liste
        buf[0] = '3';
        len = 1;

    } else if (strcmp(argv[1], "msg") == 0 && argc == 4) {
        // Code 4 : Message privé -> '4' + pseudo + '\0' + message
        buf[0] = '4';
        strcpy(buf + 1, argv[2]); // Copie du pseudo
        int pseudo_len = strlen(argv[2]);
        buf[1 + pseudo_len] = '\0'; // Séparateur obligatoire
        strcpy(buf + 1 + pseudo_len + 1, argv[3]); // Copie du message
        len = 1 + pseudo_len + 1 + strlen(argv[3]) + 1;

    } else if (strcmp(argv[1], "bcast") == 0 && argc == 3) {
        // Code 5 : Message à tout le monde -> '5' + message
        buf[0] = '5';
        strcpy(buf + 1, argv[2]);
        len = 1 + strlen(argv[2]) + 1;

    } else {
        fprintf(stderr, "Commande invalide ou arguments manquants.\n");
        exit(3);
    }

    // 5. Tir vers le serveur
    if (sendto(sid, buf, len, 0, (struct sockaddr *)&serv, sizeof(serv)) < 0) {
        perror("sendto");
        exit(4);
    }

    printf("Requête envoyée au serveur local avec succès.\n");

    return 0;
}