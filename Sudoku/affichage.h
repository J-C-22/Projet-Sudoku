#include "donnees.h"

#ifndef AFFICHAGE_H
#define AFFICHAGE_H

/** Taille fixe de la console (en caractères). */
#define LARGEUR_CONSOLE 80
#define HAUTEUR_CONSOLE 40

/* ---------- Général ---------- */

void initAffichage(void);   // Fixe la taille de la console, active les couleurs et l'UTF-8 (à appeler une fois au démarrage)

void effacerEcran(void);    // Efface la console et replace le curseur en haut

void afficherMenu();        // Menu principal

void afficherDifficulte();  // Menu de choix de la difficulté

void afficherErreur();      // Petit "✗" rouge, suivi du message écrit par l'appelant

/* ---------- Partie ----------
   Les fonctions ci-dessous notent ce qui change (surbrillance, message...),
   puis zoneSaisie() efface l'écran et redessine toute la partie.
   Les numéros de ligne / colonne vont de 1 à 9 (comme ce que tape le joueur). */

void afficherPartie(Sudoku* s);     // Efface l'écran, dessine la grille complète et mémorise la partie affichée

void afficherInfos(void);           // Met à jour le chrono et le compteur d'erreurs

void surlignerLigne(int ligne);     // Met la ligne (1-9) en surbrillance, 0 = enlève la surbrillance de ligne

void surlignerColonne(int colonne); // Met la colonne (1-9) en surbrillance, 0 = enlève la surbrillance de colonne

void effacerSurbrillance(void);     // Enlève toute surbrillance

void afficherCase(int ligne, int colonne); // Redessine une seule case (ex. juste après avoir placé un chiffre)

void afficherMessage(const char* texte, int succes); // Message sous la grille (vert si succes, rouge sinon). NULL = efface

void zoneSaisie(void);              // Place le curseur sous la grille et efface les anciennes questions

void finDePartie(void);             // Gère la fin de la partie (et proposera de sauvegarder).

/* ---------- Fin de partie ---------- */

void afficherFinPartie(Sudoku* s);  // Écran de fin : temps écoulé, erreurs, et choix 1 = menu principal / 2 = quitter


#endif
