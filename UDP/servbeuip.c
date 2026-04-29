#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <errno.h>

#define PORT 9998
#define LBUF 512
#define BCAST_IP "192.168.88.255"

struct client {
    char pseudo[50];
    unsigned long ip;
};

struct client table[255];
int nb_clients = 0;

// Variable de contrôle pour la boucle infinie
volatile sig_atomic_t keep_running = 1;

void handle_sigterm(int sig) {
    keep_running = 0; // Le signal met fin à la boucle
}

int main(int argc, char *argv[]) {
    if (argc != 2) exit(1);
    char *mon_pseudo = argv[1];
    int sid;
    struct sockaddr_in SockConf, BcastSock;

    // Mise en place de l'interception du SIGTERM
    struct sigaction sa;
    sa.sa_handler = handle_sigterm;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGTERM, &sa, NULL);

    if ((sid = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) exit(2);

    int broadcastEnable = 1;
    setsockopt(sid, SOL_SOCKET, SO_BROADCAST, &broadcastEnable, sizeof(broadcastEnable));

    memset(&SockConf, 0, sizeof(SockConf));
    SockConf.sin_family = AF_INET;
    SockConf.sin_port = htons(PORT);
    SockConf.sin_addr.s_addr = INADDR_ANY;
    bind(sid, (struct sockaddr *)&SockConf, sizeof(SockConf));

    memset(&BcastSock, 0, sizeof(BcastSock));
    BcastSock.sin_family = AF_INET;
    BcastSock.sin_port = htons(PORT);
    BcastSock.sin_addr.s_addr = inet_addr(BCAST_IP);

    char msg_bcast[LBUF];
    msg_bcast[0] = '1';
    memcpy(msg_bcast + 1, "BEUIP", 5);
    strcpy(msg_bcast + 6, mon_pseudo);
    int len_bcast = 6 + strlen(mon_pseudo) + 1;

    sendto(sid, msg_bcast, len_bcast, 0, (struct sockaddr *)&BcastSock, sizeof(BcastSock));

    char buf[LBUF];
    struct sockaddr_in expediteur;
    socklen_t len_exp = sizeof(expediteur);

    // La boucle dépend maintenant de keep_running
    while (keep_running) {
        int n = recvfrom(sid, buf, LBUF - 1, 0, (struct sockaddr *)&expediteur, &len_exp);
        
        if (n < 0) {
            if (errno == EINTR) continue; // recvfrom interrompu par notre signal
            continue;
        }
        
        buf[n] = '\0';
        unsigned long ip_expediteur = expediteur.sin_addr.s_addr;
        unsigned long ip_localhost = inet_addr("127.0.0.1");

        // --- GESTION DU CODE 0 (DÉCONNEXION) ---
        if (buf[0] == '0' && n >= 7 && strncmp(buf + 1, "BEUIP", 5) == 0) {
            char *pseudo_quitte = buf + 6;
            for (int i = 0; i < nb_clients; i++) {
                if (table[i].ip == ip_expediteur && strcmp(table[i].pseudo, pseudo_quitte) == 0) {
                    #ifdef TRACE
                    printf("\n>> Déconnexion de %s\n", pseudo_quitte);
                    #endif
                    // On comble le trou avec le dernier élément du tableau
                    table[i] = table[nb_clients - 1];
                    nb_clients--;
                    break;
                }
            }
            continue;
        }

        if ((buf[0] == '1' || buf[0] == '2') && n >= 7 && strncmp(buf + 1, "BEUIP", 5) == 0) {
            char *pseudo_recu = buf + 6;
            int connu = 0;
            for (int i = 0; i < nb_clients; i++) {
                if (table[i].ip == ip_expediteur && strcmp(table[i].pseudo, pseudo_recu) == 0) {
                    connu = 1; break;
                }
            }

            if (!connu && nb_clients < 255) {
                strncpy(table[nb_clients].pseudo, pseudo_recu, 49);
                table[nb_clients].pseudo[49] = '\0';
                table[nb_clients].ip = ip_expediteur;
                nb_clients++;
                #ifdef TRACE
                printf("\n>> Nouveau client : %s\n", pseudo_recu);
                #endif
            }

            if (buf[0] == '1') {
                char ack[LBUF];
                ack[0] = '2';
                memcpy(ack + 1, "BEUIP", 5);
                strcpy(ack + 6, mon_pseudo); 
                sendto(sid, ack, 6 + strlen(mon_pseudo) + 1, 0, (struct sockaddr *)&expediteur, len_exp);
            }
        }
        else if (buf[0] == '3') {
            if (ip_expediteur != ip_localhost) continue;
            printf("\n--- Annuaire BEUIP ---\n");
            for (int i = 0; i < nb_clients; i++) {
                struct in_addr ip_addr;
                ip_addr.s_addr = table[i].ip;
                printf("- %s (%s)\n", table[i].pseudo, inet_ntoa(ip_addr));
            }
            printf("----------------------\n");
        }
        else if (buf[0] == '4') {
            if (ip_expediteur != ip_localhost) continue;
            char *dest_pseudo = buf + 1;
            int dest_len = strlen(dest_pseudo);
            char *message = buf + 1 + dest_len + 1; 

            for (int i = 0; i < nb_clients; i++) {
                if (strcmp(table[i].pseudo, dest_pseudo) == 0) {
                    char msg9[LBUF];
                    msg9[0] = '9';
                    strcpy(msg9 + 1, message);
                    struct sockaddr_in dest_sock;
                    memset(&dest_sock, 0, sizeof(dest_sock));
                    dest_sock.sin_family = AF_INET;
                    dest_sock.sin_port = htons(PORT);
                    dest_sock.sin_addr.s_addr = table[i].ip;
                    sendto(sid, msg9, 1 + strlen(message) + 1, 0, (struct sockaddr *)&dest_sock, sizeof(dest_sock));
                    break;
                }
            }
        }
        else if (buf[0] == '5') {
            if (ip_expediteur != ip_localhost) continue;
            char *message = buf + 1;
            char msg9[LBUF];
            msg9[0] = '9';
            strcpy(msg9 + 1, message);
            int len9 = 1 + strlen(message) + 1;

            for (int i = 0; i < nb_clients; i++) {
                struct sockaddr_in dest_sock;
                memset(&dest_sock, 0, sizeof(dest_sock));
                dest_sock.sin_family = AF_INET;
                dest_sock.sin_port = htons(PORT);
                dest_sock.sin_addr.s_addr = table[i].ip;
                sendto(sid, msg9, len9, 0, (struct sockaddr *)&dest_sock, sizeof(dest_sock));
            }
        }
        else if (buf[0] == '9') {
            char *message = buf + 1;
            char *sender_pseudo = "INCONNU";
            for (int i = 0; i < nb_clients; i++) {
                if (table[i].ip == ip_expediteur) {
                    sender_pseudo = table[i].pseudo;
                    break;
                }
            }
            printf("\n[Message de %s] : %s\n", sender_pseudo, message);
        }
    }

    // --- LE NETTOYAGE (Quand keep_running passe à 0) ---
    msg_bcast[0] = '0';
    sendto(sid, msg_bcast, len_bcast, 0, (struct sockaddr *)&BcastSock, sizeof(BcastSock));
    
    #ifdef TRACE
    printf("Serveur arrêté proprement. Avis de déconnexion envoyé.\n");
    #endif

    close(sid);
    return 0;
}