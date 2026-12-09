#include "saisie.h"


#include <stdio.h>
#include <ctype.h>
#include <limits.h>
#include <string.h>

// Modifications (9 déc) :
// - menuQuitter + sauvegarderPartie : en partie, 0 ouvre le menu 0 revenir / 1 quitter / 2 sauvegarder et quitter (save1.txt).
// - continuerPartie + attendreEntree : Continuer recharge save1.txt avec initSave, message d'erreur si aucune sauvegarde.
// - grilleComplete deplacee dans donnees, finDePartie deplacee dans affichage.
// - finDePartie et menuQuitter utilisent afficherMessage au lieu de printf.
// - testerFinPartie + afficherFinPartie : grille finie -> temps, erreurs, 1 menu principal / 2 quitter (constantes PARTIE_*).
// - saisieColonne / saisieLigne : surlignerColonne(0) / surlignerLigne(0) quand on revient en arriere.

// Valeurs de retour de menuDifficulte().
#define DIFFICULTE_CHOISIE 0
#define RETOUR_MENU        1

// Valeurs de retour des fonctions de saisie de la partie.
#define SAISIE_EOF        -1   // flux d'entrée fermé
#define SAISIE_RETOUR      0   // l'utilisateur a saisi 0 : on revient en arrière
#define SAISIE_OK          1   // saisie complète validée

// Choix du menu affiché quand le joueur quitte la partie.
#define REVENIR_A_LA_PARTIE     0
#define QUITTER_SANS_SAUVEGARDE 1
#define QUITTER_AVEC_SAUVEGARDE 2

// Résultat d'une partie (renvoyé par saisiePartie, testerFinPartie, lancerPartie et continuerPartie).
#define PARTIE_NON_LANCEE  0   // la grille ou la sauvegarde n'a pas pu être chargée
#define PARTIE_EN_COURS    0   // (testerFinPartie) la grille n'est pas encore finie
#define PARTIE_QUITTEE     1   // le joueur quitte l'application
#define PARTIE_RETOUR_MENU 2   // le joueur veut revenir au menu principal

// Choix de l'écran de fin de partie.
#define FIN_RETOUR_MENU 1
#define FIN_QUITTER     2

// Nom du fichier de sauvegarde (placé dans grilles/saves/ par sauvegarderSudoku).
#define FICHIER_SAUVEGARDE "save1.txt"


int lireChoix(int min, int max)
{
    char saisie[100];
    int choix;
    int i;
    int invalide;

    while (1)
    {
        if (fgets(saisie, sizeof(saisie), stdin) == NULL)
            return -1;

        // Vérification que toute la ligne a bien été lue.
        int longueur = strlen(saisie);

        if (longueur > 0 && saisie[longueur - 1] != '\n'
            && !feof(stdin))
        {
            int c;
            while ((c = getchar()) != '\n' && c != EOF);

            printf("Saisie trop longue ou invalide. Entrez un nombre entre %d et %d : ", min, max);
            continue;
        }

        choix = 0;
        i = 0;
        invalide = 0;

        // Ignore les espaces placés avant le nombre.
        while (isspace((unsigned char)saisie[i]))
            i++;

        // Vérifie que la saisie contient au moins un chiffre.
        if (!isdigit((unsigned char)saisie[i]))
            invalide = 1;

        // Conversion des chiffres en entier.
        while (!invalide && isdigit((unsigned char)saisie[i]))
        {
            int chiffre = saisie[i] - '0';

            // Vérification du dépassement de capacité.
            if (choix > (INT_MAX - chiffre) / 10)
            {
                invalide = 1;
                break;
            }

            choix = choix * 10 + chiffre;
            i++;
        }

        // Ignore les espaces placés après le nombre.
        while (isspace((unsigned char)saisie[i]))
            i++;

        // Refuse tout caractère restant après le nombre.
        if (saisie[i] != '\0')
            invalide = 1;

        // Vérifie que le nombre est dans l'intervalle autorisé.
        if (!invalide && (choix < min || choix > max))
            invalide = 1;

        if (!invalide)
            return choix;

        afficherErreur();
        printf("Saisie invalide ! Entrez un nombre entre %d et %d : ", min, max);
    }
}


// Attend que le joueur appuie sur Entrée, pour lui laisser le temps de lire un message
// avant que l'écran soit effacé.
static void attendreEntree(void)
{
    char saisie[100];

    printf("Appuyez sur Entree pour revenir au menu...");
    fgets(saisie, sizeof(saisie), stdin);
}

// Reprend la partie enregistrée dans FICHIER_SAUVEGARDE.
// Renvoie PARTIE_NON_LANCEE s'il n'y a pas de sauvegarde valide,
// sinon PARTIE_QUITTEE ou PARTIE_RETOUR_MENU selon le choix du joueur.
static int continuerPartie(void)
{
    Sudoku *s = NULL;
    int resultat;

    if (!initSave(&s, FICHIER_SAUVEGARDE))
    {
        afficherErreur();
        printf("Aucune partie sauvegardee. Lancez une nouvelle partie.\n\n");
        attendreEntree();
        return PARTIE_NON_LANCEE;
    }

    resultat = saisiePartie(s);

    free(s);

    // Flux fermé : on quitte.
    if (resultat == SAISIE_EOF)
        return PARTIE_QUITTEE;

    return resultat;
}

void menu(void)
{
    int choix;

    while (1)
    {
        afficherMenu();

        // Récupération du choix avec vérification de la saisie.
        printf("\nVotre choix : ");
        choix = lireChoix(1, 4);

        // Flux d'entrée fermé : on quitte pour éviter une boucle infinie.
        if (choix == -1)
            return;

        // Exécution de l'action correspondant au choix.
        switch (choix)
        {
            case 1:
                // RETOUR_MENU : on réaffiche le menu principal.
                // Sinon (difficulté choisie ou flux fermé) : on quitte.
                if (menuDifficulte() != RETOUR_MENU)
                    return;
                break;

            case 2:
                // Le joueur quitte : on sort. Pas de sauvegarde ou
                // retour au menu demandé : on réaffiche le menu principal.
                if (continuerPartie() == PARTIE_QUITTEE)
                    return;
                break;

            case 3:
                printf("Aide \n\n");
                break;

            case 4:
                printf("Au revoir ! \n");
                return;

            default:
                // Ne devrait plus arriver : lireChoix filtre déjà 1 à 4.
                printf("Choix invalide ! \n\n");
                break;
        }
    }
}

// Lance une partie de la difficulté donnée.
// Renvoie PARTIE_NON_LANCEE si la grille n'a pas pu être chargée,
// sinon PARTIE_QUITTEE ou PARTIE_RETOUR_MENU selon le choix du joueur.
static int lancerPartie(int difficulte)
{
    Sudoku *s = NULL;
    int resultat;

    if (!initSudoku(&s, "grille1.txt", difficulte))
    {
        afficherErreur();
        printf("Impossible de charger la grille.\n\n");
        return PARTIE_NON_LANCEE;
    }

    resultat = saisiePartie(s);

    free(s);

    // Flux fermé : on quitte.
    if (resultat == SAISIE_EOF)
        return PARTIE_QUITTEE;

    return resultat;
}

int menuDifficulte(void)
{
    int choix;
    int difficulte;
    int resultat;

    while (1)
    {
        afficherDifficulte();

        printf("Votre choix : ");
        choix = lireChoix(1, 4);

        if (choix == -1)
            return DIFFICULTE_CHOISIE;

        switch (choix)
        {
            case 1:
                difficulte = FACILE;
                break;

            case 2:
                difficulte = MOYEN;
                break;

            case 3:
                difficulte = DIFFICILE;
                break;

            default:
                return RETOUR_MENU;
        }

        resultat = lancerPartie(difficulte);

        // Le joueur veut revenir au menu principal.
        if (resultat == PARTIE_RETOUR_MENU)
            return RETOUR_MENU;

        // Le joueur quitte l'application.
        if (resultat == PARTIE_QUITTEE)
            return DIFFICULTE_CHOISIE;

        // Grille non chargée : on réaffiche le menu de difficulté.
    }
}

// Demande le chiffre à placer (1 à 9).
// Renvoie SAISIE_OK, SAISIE_RETOUR (0 saisi) ou SAISIE_EOF.
int saisieChiffre(int *chiffre)
{
    int choix;

    zoneSaisie();
    printf("Chiffre (1-9, 0 pour revenir a la colonne) : ");
    choix = lireChoix(0, 9);

    if (choix == -1)
        return SAISIE_EOF;

    if (choix == 0)
        return SAISIE_RETOUR;

    *chiffre = choix;
    return SAISIE_OK;
}

// Demande la colonne (1 à 9), puis le chiffre.
// Renvoie SAISIE_OK, SAISIE_RETOUR (0 saisi) ou SAISIE_EOF.
int saisieColonne(int *colonne, int *chiffre)
{
    int choix;
    int resultat;

    while (1)
    {
        zoneSaisie();
        printf("Colonne (1-9, 0 pour revenir a la ligne) : ");
        choix = lireChoix(0, 9);

        if (choix == -1)
            return SAISIE_EOF;

        if (choix == 0)
            {
                surlignerColonne(0); //on renvient à la ligne : on enleve la colonne
                return SAISIE_RETOUR;
            }

        *colonne = choix;
        surlignerColonne(choix);

        resultat = saisieChiffre(chiffre);

        // OK ou EOF : on remonte l'information.
        // RETOUR : on reste ici et on redemande la colonne.
        if (resultat != SAISIE_RETOUR)
            return resultat;

        // Retour depuis le chiffre : on enlève la colonne, seule la ligne reste en surbrillance.
        surlignerColonne(0);
    }
}

// Demande la ligne (1 à 9), puis la colonne.
// Renvoie SAISIE_OK, SAISIE_RETOUR (0 saisi) ou SAISIE_EOF.
int saisieLigne(int *ligne, int *colonne, int *chiffre)
{
    int choix;
    int resultat;

    while (1)
    {
        zoneSaisie();
        printf("Ligne (1-9, 0 pour revenir a la partie) : ");
        choix = lireChoix(0, 9);

        if (choix == -1)
            return SAISIE_EOF;

        if (choix == 0)
            {
                effacerSurbrillance(); // retour à la partie
                return SAISIE_RETOUR;
            }


        *ligne = choix;
        surlignerLigne(choix);

        resultat = saisieColonne(colonne, chiffre);

        // OK ou EOF : on remonte l'information.
        // RETOUR : on reste ici et on redemande la ligne.
        if (resultat != SAISIE_RETOUR)
            return resultat;

        // Retour depuis la colonne : on enlève la ligne, plus rien n'est en surbrillance.
        surlignerLigne(0);
    }
}

// Sauvegarde la partie en cours dans FICHIER_SAUVEGARDE.
// Renvoie 1 si la sauvegarde a réussi, 0 sinon.
int sauvegarderPartie(Sudoku *s)
{
    if (s == NULL)
        return 0;

    return sauvegarderSudoku(s, FICHIER_SAUVEGARDE);
}

// Menu affiché quand le joueur quitte la partie (0 saisi) :
// 0 = revenir à la partie, 1 = quitter sans sauvegarder, 2 = sauvegarder puis quitter.
// Renvoie SAISIE_RETOUR (on revient à la partie, y compris si la sauvegarde échoue),
// SAISIE_OK (partie quittée) ou SAISIE_EOF (flux fermé).
int menuQuitter(Sudoku *s)
{
    int choix;

    // Le menu s'affiche dans la zone de message, sous la grille.
    afficherMessage("0 : Revenir / 1 : Quitter / 2 : Sauvegarder et quitter", 1);
    choix = lireChoix(0, 2);

    if (choix == -1)
        return SAISIE_EOF;

    // 0 saisi par erreur : on efface le menu et on revient à la partie.
    if (choix == REVENIR_A_LA_PARTIE)
    {
        afficherMessage(NULL, 1);
        return SAISIE_RETOUR;
    }

    if (choix == QUITTER_SANS_SAUVEGARDE)
    {
        afficherMessage("Partie terminee, a bientot !", 1);
        return SAISIE_OK;
    }

    // choix == QUITTER_AVEC_SAUVEGARDE
    if (sauvegarderPartie(s))
    {
        afficherMessage("Partie sauvegardee, a bientot !", 1);
        return SAISIE_OK;
    }

    // Échec de la sauvegarde : on prévient et on revient à la partie,
    // pour que le joueur ne perde pas sa partie sans le savoir.
    afficherMessage("La sauvegarde a echoue.", 0);
    return SAISIE_RETOUR;
}

// Teste si la partie est finie (grille complète).
// Si oui, affiche l'écran de fin et demande : 1 = menu principal, 2 = quitter.
// Renvoie PARTIE_EN_COURS, PARTIE_RETOUR_MENU, PARTIE_QUITTEE ou SAISIE_EOF.
int testerFinPartie(Sudoku *s)
{
    int choix;

    if (!grilleComplete(s))
        return PARTIE_EN_COURS;

    afficherFinPartie(s);

    printf("Votre choix : ");
    choix = lireChoix(1, 2);

    if (choix == -1)
        return SAISIE_EOF;

    if (choix == FIN_RETOUR_MENU)
        return PARTIE_RETOUR_MENU;

    // choix == FIN_QUITTER
    printf("Au revoir ! \n");
    return PARTIE_QUITTEE;
}

// Déroulement d'une partie : 0 = fin de partie, 1 = saisir un chiffre.
// Renvoie PARTIE_QUITTEE, PARTIE_RETOUR_MENU ou SAISIE_EOF (flux fermé).
int saisiePartie(Sudoku *s)
{
    int choix;
    int ligne = 0;
    int colonne = 0;
    int chiffre = 0;
    int valeur = 0;
    int resultat;

    if (s == NULL)
        return PARTIE_QUITTEE;

    afficherPartie(s);
    while (1)
    {
        afficherInfos();
        zoneSaisie();

        // Grille finie : écran de fin, puis menu principal ou quitter.
        resultat = testerFinPartie(s);

        if (resultat != PARTIE_EN_COURS)
            return resultat;

        printf("0 : Fin de partie / 1 : Saisir un chiffre\n");
        printf("Votre choix : ");

        choix = lireChoix(0, 1);

        if (choix == -1)
            return SAISIE_EOF;

        // 0 : on demande s'il faut revenir, quitter ou sauvegarder.
        if (choix == 0)
        {
            resultat = menuQuitter(s);

            if (resultat == SAISIE_EOF)
                return SAISIE_EOF;

            // Partie quittée (avec ou sans sauvegarde) : fin de partie.
            if (resultat == SAISIE_OK)
                return PARTIE_QUITTEE;

            // SAISIE_RETOUR : le joueur revient à la partie, on reboucle.
            continue;
        }

        // choix == 1 : saisie ligne -> colonne -> chiffre.
        resultat = saisieLigne(&ligne, &colonne, &chiffre);

        if (resultat == SAISIE_EOF)
            return SAISIE_EOF;

        if (resultat == SAISIE_OK)
        {
            // L'utilisateur saisit de 1 à 9, la grille est indexée de 0 à 8.
            obtenirValeur(s, ligne - 1, colonne - 1, &valeur);

            if (valeur != 0)
                afficherMessage("Cette case est deja remplie.", 0);
            else if (placerChiffre(s, ligne - 1, colonne - 1, chiffre))
            {
                afficherCase(ligne, colonne);
                afficherMessage("Chiffre place !", 1);
            }

            else
                afficherMessage("Ce n'est pas le bon chiffre pour cette case.", 0);

            effacerSurbrillance();
            afficherInfos();
        }
    }
}
