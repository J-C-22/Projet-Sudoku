#include "affichage.h"

#ifdef _WIN32 // est définit dés que l'on compile sous windows
#include <windows.h>
#endif

/*
   Principe : on ne déplace jamais le curseur.
   Les fonctions de la partie se contentent de noter ce qui a changé (ligne choisie, colonne choisie, message...).
    Ensuite zoneSaisie() efface l'écran et redessine TOUT, de haut en bas, avec des printf.

    Inconvéniants:
    -->On redessine tout à chaque fois.
    -->On affiche pas en "temps réel" donc il faut fa  ire une action pour que les infos s'actualise.
    --> Solution utiliser un thread pour ça et gérer les interblocage avec un mutex.
*/

/* ---------- Couleurs (codes ANSI) ---------- */
#define RESET   "\x1b[0m" //Sert à reset la couleur
#define GRAS    "\x1b[1m"
#define GRIS    "\x1b[90m"
#define ROUGE   "\x1b[91m"
#define VERT    "\x1b[92m"
#define JAUNE   "\x1b[93m"
#define CYAN    "\x1b[96m"
#define BLANC   "\x1b[97m"

#define FOND_GRIS   "\x1b[48;5;237m" // ligne / colonne choisie
#define FOND_CYAN   "\x1b[46m\x1b[30m" // case choisie (texte noir)
#define FOND_JAUNE  "\x1b[103m\x1b[30m" // numéro choisi (texte noir)

#define MARGE "                    " // 20 espaces pour centrer

/* ---------- Ce qui est affiché ---------- */
static Sudoku* partie = NULL;
static int ligneSel = 0; // 1 à 9, 0 = aucune
static int colonneSel = 0; // 1 à 9, 0 = aucune
static const char* message = NULL; // message sous la grille
static int messageOk = 1; // 1 = vert, 0 = rouge

/* ---------- Chrono dans le titre de la fenêtre ----------
   Un deuxième fil d'exécution (thread) tourne en parallèle du programme.
   Toutes les 200 ms, il écrit le temps écoulé dans le titre de la fenêtre.
*/

static time_t debutChrono = 0;// heure de départ de la partie (temps déjà joué compris)
static int chronoVisible = 0;// 1 pendant une partie, 0 dans les menus

#ifdef _WIN32
static DWORD WINAPI threadChrono(LPVOID inutilise){
    char texte[50];
    while (1){
        if (chronoVisible){
            long t = (long)(time(NULL) - debutChrono);
            sprintf(texte, "Sudoku - %02ld:%02ld:%02ld", t / 3600, (t % 3600) / 60, t % 60);
            SetConsoleTitleA(texte);
        }
        else{SetConsoleTitleA("Sudoku");}
        Sleep(200);
    }
    return 0;
}
#endif


void effacerEcran(void){printf("\x1b[2J\x1b[H");} // efface l'écran et remet le curseur en haut


/*
    les terminaux Linux et macOS utilisent déjà l'UTF-8 et comprennent les couleurs ANSI par défaut.
    Cette fonction sert juste pour activer ces choses sur windows

*/
void initAffichage(void){
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);    // accents et traits du cadre
    SetConsoleCP(CP_UTF8);
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(h, &mode);
    SetConsoleMode(h, mode | 0x0004);   // 0x0004 = active les couleurs ANSI
    CreateThread(NULL, 0, threadChrono, NULL, 0, NULL); // lance le chrono du titre
#endif
    effacerEcran();
}

/* ---------- Menus ---------- */

static void titre(void){
    printf("\n" CYAN GRAS);
    printf("                   ___   _   _   ___     ___    _  __  _   _ \n");
    printf("                  / __| | | | | |   \\   / _ \\  | |/ / | | | |\n");
    printf("                  \\__ \\ | |_| | | |) | | (_) | | ' <  | |_| |\n");
    printf("                  |___/  \\___/  |___/   \\___/  |_|\\_\\  \\___/ \n");
    printf(RESET "\n");
}

static void trait(void){printf(MARGE CYAN "────────────────────────────────────────" RESET "\n");}

static void option(int numero, const char* texte, const char* couleur){
    printf("                            " JAUNE "[%d]" RESET "  %s%s" RESET "\n", numero, couleur, texte);
}

void afficherMenu(){
    chronoVisible = 0;
    effacerEcran();
    titre();
    trait();
    printf("\n");
    option(1, "Nouvelle partie", "");
    option(2, "Continuer", "");
    option(3, "Règles", "");
    printf("\n");
    option(4, "Quitter", GRIS);
    printf("\n");
    trait();
}

void afficherDifficulte(){
    chronoVisible = 0;
    effacerEcran();
    titre();
    trait();
    printf("                                   " GRIS "Difficulté" RESET "\n\n");
    option(1, "Facile", VERT);
    option(2, "Moyen", JAUNE);
    option(3, "Difficile", ROUGE);
    printf("\n");
    option(4, "Retour au menu principal", GRIS);
    printf("\n");
    trait();
    printf("\n");
}

void afficherErreur(){printf("\n" MARGE "   " ROUGE GRAS "Erreur: " RESET);}

/* ---------- Partie ---------- */

// Dessine une ligne (0 à 8) de la grille : son numéro puis ses 9 cases.
static void dessinerLigne(int i){
    if (ligneSel == i + 1){printf(MARGE FOND_JAUNE " %d " RESET, i + 1);}
    else{printf(MARGE JAUNE " %d " RESET, i + 1);}
    for (int j = 0; j < TAILLE; j++){
        int dansLigne = (ligneSel == i + 1);
        int dansColonne = (colonneSel == j + 1);

        // Avant chaque case : un trait de bloc, ou un espace entre deux cases.
        if (j % 3 == 0){printf(CYAN "│" RESET);}
        else if (dansLigne){printf(FOND_GRIS " " RESET);}
        else{printf(" ");}

        // Couleur de la case.
        if (dansLigne && dansColonne){printf(FOND_CYAN);}
        else if (dansLigne || dansColonne){printf(FOND_GRIS BLANC GRAS);}
        else if (partie->grille[i][j] == 0){printf(GRIS);}
        else{printf(BLANC GRAS);}

        // Contenu de la case.
        if (partie->grille[i][j] == 0){printf(" · " RESET);}
        else{printf(" %d " RESET, partie->grille[i][j]);}
    }
    printf(CYAN "│" RESET "\n");
}

// Efface l'écran et dessine toute la partie. Le curseur finit sous la grille.
static void dessinerPartie(void){
    effacerEcran();

    // Infos
    printf("\n" MARGE CYAN GRAS "S U D O K U" RESET "                    "); // le temps est dans le titre de la fenêtre
    printf(GRIS "erreurs " "%s%d" RESET "\n\n", partie->erreurs > 0 ? ROUGE : VERT, partie->erreurs);

    // Numéros des colonnes
    printf(MARGE "   ");
    for(int j = 0; j < TAILLE; j++){
        if(colonneSel == j + 1){printf(" " FOND_JAUNE " %d " RESET, j + 1);}
        else{printf(" " JAUNE " %d " RESET, j + 1);}
    }
    printf("\n");

    // Grille
    printf(MARGE "   " CYAN "┌───────────┬───────────┬───────────┐" RESET "\n");
    for(int i = 0; i < TAILLE; i++){
        if (i == 3 || i == 6){printf(MARGE "   " CYAN "├───────────┼───────────┼───────────┤" RESET "\n");}
        dessinerLigne(i);
    }
    printf(MARGE "   " CYAN "└───────────┴───────────┴───────────┘" RESET "\n\n");

    // Message
    if (message != NULL){
        if (messageOk){printf(MARGE "   " VERT " %s" RESET, message);}
        else          {printf(MARGE "   " ROUGE " %s" RESET, message);}
    }
    printf("\n\n" MARGE "   ");// zone de saisie
}

void afficherPartie(Sudoku* s){
    partie = s;
    ligneSel = 0;
    colonneSel = 0;
    message = NULL;
    long dejaJoue = 0;
    obtenirTempsEcoule(s, &dejaJoue);       // utile pour une partie reprise d'une sauvegarde
    debutChrono = time(NULL) - dejaJoue;
    chronoVisible = 1;
    zoneSaisie();
}

void zoneSaisie(void){if (partie != NULL){dessinerPartie();}}

void afficherMessage(const char* texte, int succes){
    message = texte;
    messageOk = succes;
    zoneSaisie();
}

// Ces fonctions notent seulement le changement : il sera visible au prochain zoneSaisie().
void surlignerLigne(int ligne){ligneSel = ligne;}
void surlignerColonne(int colonne){colonneSel = colonne;}
void effacerSurbrillance(void){ligneSel = 0; colonneSel = 0;}
void afficherCase(int ligne, int colonne){}
void afficherInfos(void){}

// Menu de fin de partie (à compléter : proposer de sauvegarder).
void finDePartie(void)
{
    afficherMessage("Fin de partie", 1);
}


/* ---------- Fin de partie ---------- */

// Écran de fin : temps écoulé, nombre d'erreurs, puis choix retour au menu / quitter.
void afficherFinPartie(Sudoku* s){
    long t = 0;
    obtenirTempsEcoule(s, &t);
    effacerEcran();
    titre();
    trait();
    printf("                         " VERT GRAS "Bravo, la grille est terminée !" RESET "\n\n");
    printf("                         " GRIS "temps " VERT "%02ld:%02ld:%02ld" RESET "   ", t / 3600, (t % 3600) / 60, t % 60);
    printf(GRIS "erreurs " "%s%d" RESET "\n\n", s->erreurs > 0 ? ROUGE : VERT, s->erreurs);
    option(1, "Retour au menu principal", "");
    option(2, "Quitter", GRIS);
    printf("\n");
    trait();
    printf("\n");
}
