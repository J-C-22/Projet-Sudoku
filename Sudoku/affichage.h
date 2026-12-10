#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include "donnees.h"

/**
 @file affichage.h
 @brief Affichage du Sudoku dans la console.

 Ce module dessine les menus et l'écran de jeu en couleur, avec des
 séquences d'échappement ANSI et des caractères UTF-8.

 Principe : on ne déplace jamais le curseur. Pendant une partie, les
 fonctions notent seulement ce qui change (surbrillance, message...),
 puis zoneSaisie() efface l'écran et redessine tout, de haut en bas.

 Le temps de jeu est affiché dans le titre de la fenêtre : un thread
 le met à jour toutes les 200 ms, sans action du joueur (Windows uniquement).

 Les numéros de ligne et de colonne vont de 1 à 9, comme ce que tape le joueur.
*/

/** @def LARGEUR_CONSOLE
 @brief Largeur de console (en caractères) pour laquelle l'affichage est centré.
*/
#define LARGEUR_CONSOLE 80

/** @def HAUTEUR_CONSOLE
 @brief Hauteur de console (en lignes) prévue pour l'affichage.
*/
#define HAUTEUR_CONSOLE 40

/* ---------- Général ---------- */

/**
 @brief Prépare la console pour l'affichage.

 Sous Windows, active l'UTF-8 (accents et traits du cadre) et les
 couleurs ANSI, puis lance le thread qui affiche le chrono dans le
 titre de la fenêtre. Efface ensuite l'écran.

 À appeler une seule fois, au démarrage du programme.
*/
void initAffichage(void);

/**
 @brief Efface la console et replace le curseur en haut à gauche.
*/
void effacerEcran(void);

/**
 @brief Affiche le menu principal.

 Efface l'écran, puis affiche le titre et les options : nouvelle partie,
 continuer, règles et quitter. Le chrono du titre de la fenêtre est masqué.
*/
void afficherMenu();

/**
 @brief Affiche le menu de choix de la difficulté.

 Efface l'écran, puis affiche le titre et les options : facile, moyen,
 difficile et retour au menu principal. Le chrono du titre de la fenêtre est masqué.
*/
void afficherDifficulte();

/**
 @brief Affiche le début d'un message d'erreur.

 Passe à la ligne et écrit « Erreur: » en rouge. L'appelant écrit
 ensuite la suite du message sur la même ligne avec printf.
*/
void afficherErreur();

/* ---------- Partie ---------- */

/**
 @brief Commence l'affichage d'une partie.

 Mémorise la partie, enlève la surbrillance et le message, démarre le
 chrono du titre de la fenêtre à partir du temps déjà joué (utile pour
 une partie reprise d'une sauvegarde), puis dessine l'écran de jeu.

 @param s Pointeur vers la partie à afficher.
*/
void afficherPartie(Sudoku* s);

/**
 @brief Redessine tout l'écran de jeu.

 Efface l'écran puis dessine le compteur d'erreurs, la grille avec sa
 surbrillance et le message. Le curseur est laissé sous la grille, à
 l'endroit où l'appelant écrit sa question. Ne fait rien si aucune
 partie n'est affichée.
*/
void zoneSaisie(void);

/**
 @brief Choisit la ligne à mettre en surbrillance.

 Le changement est visible au prochain appel de zoneSaisie().

 @param ligne Numéro de la ligne (1 à 9), ou 0 pour enlever la surbrillance de ligne.
*/
void surlignerLigne(int ligne);

/**
 @brief Choisit la colonne à mettre en surbrillance.

 Le changement est visible au prochain appel de zoneSaisie().

 @param colonne Numéro de la colonne (1 à 9), ou 0 pour enlever la surbrillance de colonne.
*/
void surlignerColonne(int colonne);

/**
 @brief Enlève la surbrillance de la ligne et de la colonne.

 Le changement est visible au prochain appel de zoneSaisie().
*/
void effacerSurbrillance(void);

/**
 @brief Affiche un message sous la grille, puis redessine l'écran de jeu.

 Le message reste affiché jusqu'au prochain message ou à la prochaine partie.
 Seule l'adresse du texte est gardée : il doit donc rester valable
 (par exemple un texte écrit entre guillemets dans le code).

 @param texte Message à afficher, ou NULL pour effacer le message.
 @param succes 1 pour un message de réussite (vert), 0 pour un message d'erreur (rouge).
*/
void afficherMessage(const char* texte, int succes);

/**
 @brief Ne fait rien : conservée pour ne pas modifier saisie.c.

 La case est redessinée au prochain appel de zoneSaisie().

 @param ligne Numéro de la ligne (1 à 9).
 @param colonne Numéro de la colonne (1 à 9).
*/
void afficherCase(int ligne, int colonne);

/**
 @brief Ne fait rien : conservée pour ne pas modifier saisie.c.

 Le compteur d'erreurs est redessiné au prochain appel de zoneSaisie(),
 et le temps est affiché en continu dans le titre de la fenêtre.
*/
void afficherInfos(void);

/* ---------- Fin de partie ---------- */

/**
 @brief Affiche le message « Fin de partie » sous la grille.

 À compléter : proposera de sauvegarder la partie.
*/
void finDePartie(void);

/**
 @brief Affiche l'écran de fin d'une partie terminée.

 Efface l'écran, puis affiche le titre, un message de félicitations,
 le temps de jeu et le nombre d'erreurs, ainsi que les choix
 1 = retour au menu principal et 2 = quitter. La question
 « Votre choix : » est écrite ensuite par l'appelant.

 @param s Pointeur vers la partie terminée.
*/
void afficherFinPartie(Sudoku* s);

#endif
