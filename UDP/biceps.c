#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "creme.h"

#define LBUF 1024
#define NBMAXC 10

struct com_interne {
    char *nom;
    int (*fct)(int argc, char *argv[]);
};

struct com_interne tab_comm[NBMAXC];
int nb_comm_int = 0;

void ajouteCom(char *nom, int (*fct)(int, char **)) {
    if (nb_comm_int < NBMAXC) {
        tab_comm[nb_comm_int].nom = nom;
        tab_comm[nb_comm_int].fct = fct;
        nb_comm_int++;
    }
}

int do_exit(int argc, char *argv[]) {
    char *fake_argv[] = {"beuip", "stop"};
    do_beuip(2, fake_argv);
    exit(0);
    return 0;
}

int main() {
    char hostname[256];
    char *user = getenv("USER");
    if (user == NULL) user = "unknown";

    char ligne[LBUF], *argv[10];
    int argc;

    if (gethostname(hostname, sizeof(hostname)) != 0) strcpy(hostname, "unknown");

    ajouteCom("beuip", do_beuip);
    ajouteCom("mess", do_mess);
    ajouteCom("exit", do_exit);

    printf("serveur actif\n");

    while (1) {
        printf("%s@%s%c ", user, hostname, (getuid() == 0 ? '#' : '$'));
        fflush(stdout);

        if (fgets(ligne, LBUF, stdin) == NULL) {
            do_exit(0, NULL);
        }
        ligne[strcspn(ligne, "\n")] = 0;

        argc = 0;
        char *token = strtok(ligne, " ");
        while (token != NULL && argc < 10) {
            argv[argc++] = token;
            token = strtok(NULL, " ");
        }

        if (argc == 0) continue;

        int trouve = 0;
        for (int i = 0; i < nb_comm_int; i++) {
            if (strcmp(argv[0], tab_comm[i].nom) == 0) {
                tab_comm[i].fct(argc, argv);
                trouve = 1;
                break;
            }
        }
        if (!trouve) printf("%s: commande inconnue\n", argv[0]);
    }
    return 0;
}