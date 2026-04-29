Projet BICEPS - Réseau BEUIP
Ce projet implémente un système de communication de groupe en UDP via un shell personnalisé. Il a été développé dans le cadre du TP de Programmation Système (Mars 2026).

!!Architecture du projet!!
Le projet est découpé de manière modulaire pour respecter les principes de programmation système :

biceps.c : Interpréteur de commandes (Shell) gérant les commandes internes.

servbeuip.c : Serveur UDP gérant l'annuaire dynamique, le broadcast et le routage des messages.

creme.c / .h : Librairie de communication faisant le pont entre le Shell et le serveur (fork, signaux, envoi de trames).

Makefile : Gestion de la compilation modulaire avec options de TRACE.

!!Protocole BEUIP!!
Le serveur gère les codes de communication suivants :

Code 1/2 : Identification et Accusé de réception (Broadcast).

Code 3 : Consultation de l'annuaire local.

Code 4/9 : Envoi et réception de messages privés.

Code 5 : Diffusion de messages à tous les clients (Multicast simulé).

Code 0 : Déconnexion propre via interception du signal SIGTERM.

!!Utilisation!! (Environnement Linux requis)
1. Compilation
Bash
make clean
make
2. Lancement
Bash
./biceps
3. Commandes disponibles dans le shell
beuip start <pseudo> : Lance le serveur en arrière-plan et s'identifie sur le réseau.

mess liste : Affiche la liste des utilisateurs connectés détectés.

mess all "<message>" : Envoie un message à tout le monde.

mess <pseudo> "<message>" : Envoie un message privé.

beuip stop : Arrête le serveur proprement (envoie le code 0 au réseau).

exit : Quitte le shell.

!!Notes techniques!!
OS : Développé et testé sur Ubuntu 24.04.

Réseau : Nécessite une interface sur le sous-réseau 192.168.88.x.

Signaux : Utilisation de sigaction pour garantir l'envoi de la trame de déconnexion avant la fermeture du processus serveur.