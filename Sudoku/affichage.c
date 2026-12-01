#include "affichage.h"

#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

/* ---------- Couleurs (séquences ANSI) ---------- */
#define RESET   "\x1b[0m"
#define GRAS    "\x1b[1m"
#define GRIS    "\x1b[90m"
#define ROUGE   "\x1b[91m"
#define VERT    "\x1b[92m"
#define JAUNE   "\x1b[93m"
#define CYAN    "\x1b[96m"
#define BLANC   "\x1b[97m"
#define NOIR    "\x1b[30m"

/* Couleurs utilisées par l'interface (modifiable facilement ici) */
#define C_CADRE   CYAN
#define C_TITRE   CYAN GRAS
#define C_CHIFFRE BLANC GRAS
#define C_VIDE    GRIS
#define C_INDICE  JAUNE
#define C_TEXTE   RESET

/* Surbrillance */
#define FOND_BANDE  "\x1b[48;5;237m"            // ligne / colonne sélectionnée : gris foncé
#define S_BANDE     FOND_BANDE BLANC GRAS
#define S_CIBLE     "\x1b[46m" NOIR GRAS         // case à l'intersection : fond cyan
#define S_INDICE    "\x1b[103m" NOIR GRAS        // numéro de ligne / colonne sélectionné

/* ---------- Position des éléments à l'écran (lignes comptées à partir de 1) ---------- */
// La grille fait 4 (numéro de ligne) + 37 (cadre) = 41 caractères de large.
#define MARGE        ((LARGEUR_CONSOLE - 41) / 2)   // marge gauche de la grille
#define RETRAIT      (MARGE + 4)                    // colonne du bord gauche du cadre (0 = 1re colonne)
#define Y_INFOS      2                              // chrono + erreurs
#define Y_ENTETE     4                              // numéros de colonnes
#define Y_CADRE      5                              // bord haut de la grille
#define Y_MESSAGE    19                             // message "Chiffre placé", "Mauvais chiffre"...
#define Y_SAISIE     21                             // début de la zone où saisie.c écrit ses questions

#define SAUVER_CURSEUR    "\x1b" "7"
#define RESTAURER_CURSEUR "\x1b" "8"

/* ---------- État de l'affichage de la partie ---------- */
static Sudoku* partie = NULL;   // partie actuellement affichée (fixée par afficherPartie)
static int ligneSel = 0;        // ligne en surbrillance (1-9), 0 = aucune
static int colonneSel = 0;      // colonne en surbrillance (1-9), 0 = aucune

/* ---------- Outils internes ---------- */

// Écrit n espaces (sert à centrer).
static void espaces(int n){
    for (int i = 0; i < n; i++){putchar(' ');}
}

// Place le curseur (ligne et colonne comptées à partir de 1).
static void allerA(int y, int x){
    printf("\x1b[%d;%dH", y, x);
}

// Ligne d'écran de la ligne i (0-8) de la grille : on saute un séparateur tous les 3.
static int yLigne(int i){
    return Y_CADRE + 1 + i + i / 3;
}

// Colonne d'écran (à partir de 1) du début de la case j (0-8) : " d " fait 3 caractères.
static int xCase(int j){
    return RETRAIT + (j / 3) * 12 + 1 + (j % 3) * 4 + 1;
}

// Bannière "SUDOKU" en ASCII art, centrée.
static void afficherTitre(void){
    // Une lettre = 4 lignes, toutes les lignes d'une même lettre ont la même largeur.
    static const char* lettres[6][4] = {
        {" ___ ",   "/ __|",   "\\__ \\",  "|___/"  },  // S
        {" _   _ ", "| | | |", "| |_| |", " \\___/ "},  // U
        {" ___  ",  "|   \\ ", "| |) |",  "|___/ "  },  // D
        {"  ___  ", " / _ \\ ","| (_) |", " \\___/ "},  // O
        {" _  __",  "| |/ /",  "| ' < ",  "|_|\\_\\" },  // K
        {" _   _ ", "| | | |", "| |_| |", " \\___/ "},  // U
    };
    int largeur = 0;
    for (int l = 0; l < 6; l++){largeur += (int)strlen(lettres[l][0]) + 1;}
    largeur--;

    printf("\n");
    for (int ligne = 0; ligne < 4; ligne++){
        espaces((LARGEUR_CONSOLE - largeur) / 2);
        printf(C_TITRE);
        for (int l = 0; l < 6; l++){
            printf("%s", lettres[l][ligne]);
            if (l < 5){putchar(' ');}
        }
        printf(RESET "\n");
    }
    printf("\n");
}

// Trait horizontal fin et centré.
static void afficherSeparateur(int largeur){
    espaces((LARGEUR_CONSOLE - largeur) / 2);
    printf(C_CADRE);
    for (int i = 0; i < largeur; i++){printf("─");}
    printf(RESET "\n");
}

// Une option de menu : "  [n]  Texte" centrée sur une colonne fixe.
static void afficherOption(int numero, const char* texte, const char* couleur){
    espaces(LARGEUR_CONSOLE / 2 - 12);
    printf(C_INDICE "[%d]" RESET "  %s%s" RESET "\n", numero, couleur, texte);
}

// Dessine la case (i, j) (0-8) à sa place, en tenant compte de la surbrillance.
static void dessinerCase(int i, int j){
    int dansLigne = (ligneSel == i + 1);
    int dansColonne = (colonneSel == j + 1);
    int x = partie->grille[i][j];

    allerA(yLigne(i), xCase(j));
    if (dansLigne && dansColonne){printf(S_CIBLE);}
    else if (dansLigne || dansColonne){printf(S_BANDE);}

    if (x == 0){
        // Point gris pour une case vide (sauf sur la case ciblée, où il reste noir).
        if (!(dansLigne && dansColonne)){printf(C_VIDE);}
        printf(" · ");
    }
    else{
        if (!dansLigne && !dansColonne){printf(C_CHIFFRE);}
        printf(" %d ", x);
    }
    printf(RESET);

    // Espace entre deux cases d'un même bloc : coloré seulement si la ligne est sélectionnée.
    if (j % 3 != 2){
        printf("%s " RESET, dansLigne ? FOND_BANDE : "");
    }
}

// Dessine le numéro de la ligne i (0-8) à gauche de la grille.
static void dessinerIndiceLigne(int i){
    allerA(yLigne(i), MARGE + 2);
    if (ligneSel == i + 1){printf(S_INDICE " %d " RESET, i + 1);}
    else                  {printf(" " C_INDICE "%d" RESET " ", i + 1);}
}

// Dessine le numéro de la colonne j (0-8) au-dessus de la grille.
static void dessinerIndiceColonne(int j){
    allerA(Y_ENTETE, xCase(j));
    if (colonneSel == j + 1){printf(S_INDICE " %d " RESET, j + 1);}
    else                    {printf(" " C_INDICE "%d" RESET " ", j + 1);}
}

// Redessine toute une ligne (0-8) : numéro + 9 cases.
static void redessinerLigne(int i){
    if (i < 0 || i >= TAILLE){return;}
    dessinerIndiceLigne(i);
    for (int j = 0; j < TAILLE; j++){dessinerCase(i, j);}
}

// Redessine toute une colonne (0-8) : numéro + 9 cases.
static void redessinerColonne(int j){
    if (j < 0 || j >= TAILLE){return;}
    dessinerIndiceColonne(j);
    for (int i = 0; i < TAILLE; i++){dessinerCase(i, j);}
}

/* ---------- Fonctions publiques ---------- */

void effacerEcran(void){
    // Efface l'écran, l'historique, et replace le curseur en haut à gauche.
    printf("\x1b[2J\x1b[3J\x1b[H");
    fflush(stdout);
}

void initAffichage(void){
#ifdef _WIN32
    // Accents et caractères de cadre en UTF-8.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h != INVALID_HANDLE_VALUE){
        // Active les couleurs ANSI.
        DWORD mode = 0;
        if (GetConsoleMode(h, &mode)){
            SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
        // Taille fixe : on réduit d'abord la fenêtre, puis on ajuste le tampon, puis la fenêtre.
        SMALL_RECT mini = {0, 0, 1, 1};
        SetConsoleWindowInfo(h, TRUE, &mini);
        COORD tampon = {LARGEUR_CONSOLE, HAUTEUR_CONSOLE};
        SetConsoleScreenBufferSize(h, tampon);
        SMALL_RECT fenetre = {0, 0, LARGEUR_CONSOLE - 1, HAUTEUR_CONSOLE - 1};
        SetConsoleWindowInfo(h, TRUE, &fenetre);
    }
    // Empêche l'utilisateur de redimensionner / agrandir la fenêtre.
    HWND fen = GetConsoleWindow();
    if (fen != NULL){
        LONG style = GetWindowLong(fen, GWL_STYLE);
        style &= ~(WS_MAXIMIZEBOX | WS_SIZEBOX);
        SetWindowLong(fen, GWL_STYLE, style);
    }
    SetConsoleTitleA("Sudoku");
#endif
    // Séquence xterm de redimensionnement (ignorée si non supportée).
    printf("\x1b[8;%d;%dt", HAUTEUR_CONSOLE, LARGEUR_CONSOLE);
    effacerEcran();
}


void afficherPartie(Sudoku* s){
    if (s == NULL){return;}
    partie = s;
    ligneSel = 0;
    colonneSel = 0;

    effacerEcran();

    // --- Cadre (les cases sont remplies juste après) ---
    allerA(Y_CADRE, RETRAIT + 1);
    printf(C_CADRE "┌───────────┬───────────┬───────────┐" RESET);
    for (int i = 0; i < TAILLE; i++){
        if (i % 3 == 0 && i != 0){
            allerA(yLigne(i) - 1, RETRAIT + 1);
            printf(C_CADRE "├───────────┼───────────┼───────────┤" RESET);
        }
        allerA(yLigne(i), RETRAIT + 1);
        printf(C_CADRE "│           │           │           │" RESET);
    }
    allerA(yLigne(TAILLE - 1) + 1, RETRAIT + 1);
    printf(C_CADRE "└───────────┴───────────┴───────────┘" RESET);

    // --- Numéros et contenu des cases ---
    for (int j = 0; j < TAILLE; j++){dessinerIndiceColonne(j);}
    for (int i = 0; i < TAILLE; i++){redessinerLigne(i);}

    // --- Chrono + erreurs, puis curseur dans la zone de saisie ---
    afficherInfos();
    zoneSaisie();
}


void afficherInfos(void){
    if (partie == NULL){return;}
    long temps = 0;
    obtenirTempsEcoule(partie, &temps);

    printf(SAUVER_CURSEUR);
    allerA(Y_INFOS, 1);
    printf("\x1b[2K");   // efface la ligne
    espaces(MARGE);
    printf(C_TITRE "S U D O K U" RESET);
    espaces(6);
    printf(GRIS "temps " RESET VERT "%02ld:%02ld:%02ld" RESET,
           temps / 3600, (temps % 3600) / 60, temps % 60);
    espaces(3);
    printf(GRIS "erreurs " RESET "%s%d" RESET,
           partie->erreurs > 0 ? ROUGE : VERT, partie->erreurs);
    printf(RESTAURER_CURSEUR);
    fflush(stdout);
}


void surlignerLigne(int ligne){
    if (partie == NULL || ligne < 0 || ligne > TAILLE){return;}
    int ancienne = ligneSel;
    ligneSel = ligne;
    printf(SAUVER_CURSEUR);
    redessinerLigne(ancienne - 1);  // retire l'ancienne surbrillance
    redessinerLigne(ligne - 1);     // dessine la nouvelle
    printf(RESTAURER_CURSEUR);
    fflush(stdout);
}


void surlignerColonne(int colonne){
    if (partie == NULL || colonne < 0 || colonne > TAILLE){return;}
    int ancienne = colonneSel;
    colonneSel = colonne;
    printf(SAUVER_CURSEUR);
    redessinerColonne(ancienne - 1);
    redessinerColonne(colonne - 1);
    printf(RESTAURER_CURSEUR);
    fflush(stdout);
}


void effacerSurbrillance(void){
    surlignerColonne(0);
    surlignerLigne(0);
}


void afficherCase(int ligne, int colonne){
    if (partie == NULL || ligne < 1 || ligne > TAILLE || colonne < 1 || colonne > TAILLE){return;}
    printf(SAUVER_CURSEUR);
    dessinerCase(ligne - 1, colonne - 1);
    printf(RESTAURER_CURSEUR);
    fflush(stdout);
}


void afficherMessage(const char* texte, int succes){
    printf(SAUVER_CURSEUR);
    allerA(Y_MESSAGE, 1);
    printf("\x1b[2K");
    if (texte != NULL && texte[0] != '\0'){
        espaces(RETRAIT);
        if (succes){printf(VERT "✓ %s" RESET, texte);}
        else       {printf(ROUGE "✗ %s" RESET, texte);}
    }
    printf(RESTAURER_CURSEUR);
    fflush(stdout);
}


void zoneSaisie(void){
    // Va au début de la zone de saisie et efface tout ce qui est en dessous.
    allerA(Y_SAISIE, 1);
    printf("\x1b[J");
    espaces(RETRAIT);
    fflush(stdout);
}


void afficherMenu(){
    effacerEcran();
    afficherTitre();
    afficherSeparateur(40);
    printf("\n");
    afficherOption(1, "Nouvelle partie", C_TEXTE);
    afficherOption(2, "Continuer", C_TEXTE);
    afficherOption(3, "Règles", C_TEXTE);
    printf("\n");
    afficherOption(4, "Quitter", GRIS);
    printf("\n");
    afficherSeparateur(40);
}


void afficherDifficulte(){
    effacerEcran();
    afficherTitre();
    afficherSeparateur(40);
    espaces((LARGEUR_CONSOLE - 10) / 2);
    printf(GRIS "Difficulté" RESET "\n\n");
    afficherOption(1, "Facile", VERT);
    afficherOption(2, "Moyen", JAUNE);
    afficherOption(3, "Difficile", ROUGE);
    printf("\n");
    afficherOption(4, "Retour au menu principal", GRIS);
    printf("\n");
    afficherSeparateur(40);
    printf("\n");
}


void afficherErreur(){
    // Suivi, sur la même ligne, du message écrit par saisie.c.
    printf("\n");
    espaces(RETRAIT);
    printf(ROUGE GRAS "✗ " RESET);
}
