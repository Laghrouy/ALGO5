#include "arbrebin.h"
#include "bfile.h"
#include "fap.h"
#include "huffman_code.h"
#include <assert.h>
#include <stdio.h>

typedef struct {
    int tab[256];
    unsigned long long total;
} TableOcc_t;

struct code_char HuffmanCode[256];
/*
FONCTION : Construit une table des occurrences des caractères dans un fichier.
PARAMETRES : 
    - fichier : pointeur vers le fichier à analyser.
    - tableOcc : pointeur vers la table des occurrences à remplir.
RETURN : Aucun, remplit la table des occurrences.
*/
void ConstruireTableOcc(FILE *fichier, TableOcc_t *tableOcc) {
    int c;
    tableOcc->total = 0;
    for (int i = 0; i < 256; i++) { tableOcc->tab[i] = 0; }
    c = fgetc(fichier);
    while (c != EOF) {
        tableOcc->tab[c]++;
        tableOcc->total++;
        c = fgetc(fichier);
    }
    printf("\n  === Tableau des Occurrences ===\n");
    printf("+-------+--------+-----------------+\n");
    printf("| ASCII | STRING | Occurrences     |\n");
    printf("+-------+--------+-----------------+\n");
    for (int i = 0; i < 256; i++) {
        if (tableOcc->tab[i] != 0) {
            if (i >= 32 && i <= 126) { printf("|  %3d  |  '%c'   | %15d |\n", i, i, tableOcc->tab[i]); }
            else { printf("|  %3d  |  ///   | %15d |\n", i, tableOcc->tab[i]); }
        }
    }
    printf("+-------+--------+-----------------+\n");
    rewind(fichier);
}

/*
FONCTION : Initialise une file de priorité pour l'algorithme de Huffman.
PARAMETRES : 
    - tableOcc : pointeur vers la table des occurrences.
RETURN : Une file de priorité contenant les noeuds de l'arbre de Huffman.
*/
fap InitialiserHuffman(TableOcc_t *tableOcc) {
    fap file = creer_fap_vide();
    for (int i = 0; i < 256; i++) {
        if (tableOcc->tab[i] > 0) {
            Arbre arbre = NouveauNoeud(ArbreVide(), (Element)i, ArbreVide());
            file = inserer(file, arbre, tableOcc->tab[i]);
        }
    }
    return file;
}

/*
FONCTION : Construit un arbre de Huffman à partir d'une file de priorité.
PARAMETRES : 
    - file : la file de priorité contenant les noeuds de l'arbre.
RETURN : L'arbre de Huffman construit.
*/
Arbre ConstruireArbre(fap file) {
    if (est_fap_vide(file)) { return ArbreVide(); }
    while (!est_fap_vide(file) && file->prochain != NULL) {
        Arbre arbre1, arbre2;
        int priorite1, priorite2;
        file = extraire(file, &arbre1, &priorite1);
        file = extraire(file, &arbre2, &priorite2);
        Arbre nouveau = NouveauNoeud(arbre1, 0, arbre2);
        file = inserer(file, nouveau, priorite1 + priorite2);
    }
    Arbre resultat;
    int priorite_finale;
    file = extraire(file, &resultat, &priorite_finale);
    return resultat;
}

/*
FONCTION : Fonction récursive pour construire le code de Huffman.
PARAMETRES : 
    - huff : l'arbre de Huffman.
    - code : tableau contenant le code en cours de construction.
    - profondeur : profondeur actuelle dans l'arbre.
RETURN : Aucun, remplit les codes de Huffman.
*/
void ConstruireCodeRec(Arbre huff, int code[], int profondeur) {
    if (profondeur >= 256) return;
    if (EstVide(huff)) return;
    if (EstVide(FilsGauche(huff)) && EstVide(FilsDroit(huff))) {
        Element c = Etiq(huff);
        if (c >= 0 && c < 256) {
            int longueur = (profondeur == 0) ? 1 : profondeur;
            HuffmanCode[c].lg = longueur;
            for (int i = 0; i < longueur; i++) {
                HuffmanCode[c].code[i] = (profondeur == 0) ? 0 : code[i];
            }
        } else { printf("Erreur : caractère hors des bornes (c = %d)\n", c); }
        return;
    }
    code[profondeur] = 0;
    ConstruireCodeRec(FilsGauche(huff), code, profondeur + 1);
    code[profondeur] = 1;
    ConstruireCodeRec(FilsDroit(huff), code, profondeur + 1);
}

/*
FONCTION : Construit les codes de Huffman à partir d'un arbre de Huffman.
PARAMETRES : 
    - huff : l'arbre de Huffman.
RETURN : Aucun, affiche les codes de Huffman.
*/
void ConstruireCode(Arbre huff) {
    int code[256];
    for (int i = 0; i < 256; i++) { HuffmanCode[i].lg = 0; }
    ConstruireCodeRec(huff, code, 0);
    printf("\n  === Tableau des Codes de Huffman ===\n");
    printf("+-------+--------+-----------+\n");
    printf("| ASCII | STRING | CODE      |\n");
    printf("+-------+--------+-----------+\n");
    for (int i = 0; i < 256; i++) {
        if (HuffmanCode[i].lg > 0) {
            printf("|  %3d  |", i);
            if (i >= 32 && i <= 126) { printf("  '%c'   | ", i); }
            else { printf("  ///   | "); }
            for (int j = 0; j < HuffmanCode[i].lg; j++) { printf("%d", HuffmanCode[i].code[j]); }
            printf("\n");
        }
    }
    printf("+-------+--------+-----------+\n");
}

/*
FONCTION : Encode un fichier en utilisant les codes de Huffman.
PARAMETRES : 
    - fic_in : fichier d'entrée à encoder.
    - fic_out : fichier de sortie encodé.
    - arbreHuffman : arbre de Huffman utilisé pour l'encodage.
RETURN : Aucun, écrit les données encodées dans fic_out.
*/
void Encoder(FILE *fic_in, FILE *fic_out, Arbre arbreHuffman, unsigned long long taille_message) {
    if (!fic_in || !fic_out) { perror("Erreur d'ouverture de fichier"); return; }
    if (EstVide(arbreHuffman)) {
        fprintf(stderr, "Erreur : arbre de Huffman vide.\n");
        return;
    }
    EcrireArbre(fic_out, arbreHuffman);
    fwrite(&taille_message, sizeof(unsigned long long), 1, fic_out);
    BFILE *bf_out = bstart(fic_out, "w");
    if (bf_out == NULL) {
        fprintf(stderr, "Erreur : impossible d'initialiser l'écriture bit à bit.\n");
        return;
    }
    int c = fgetc(fic_in);
    while (c != EOF) {
        struct code_char code = HuffmanCode[c];
        for (int i = 0; i < code.lg; i++) {
            if (bitwrite(bf_out, code.code[i]) == -1) {
                fprintf(stderr, "Erreur lors de l'écriture des bits.\n");
                bstop(bf_out);
                return;
            }
        }
        c = fgetc(fic_in);
    }
    bstop(bf_out);
}

/*
FONCTION : Point d'entrée du programme. Construit et encode un fichier en utilisant Huffman.
PARAMETRES : 
    - argc : nombre d'arguments de la ligne de commande.
    - argv : tableau des arguments de la ligne de commande.
RETURN : 0 si l'exécution est réussie, 1 sinon.
*/
int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <fichier d'entrée> <fichier de sortie>\n", argv[0]);
        return 1;
    }
    TableOcc_t tableOcc;
    FILE *fichier;
    FILE *fichier_encode;
    fichier = fopen(argv[1], "rb");
    if (fichier == NULL) {
        perror("Erreur d'ouverture du fichier d'entrée");
        return 1;
    }
    ConstruireTableOcc(fichier, &tableOcc);
    if (tableOcc.total == 0) {
        fprintf(stderr, "Fichier d'entrée vide, rien à encoder.\n");
        fclose(fichier);
        return 1;
    }
    fap file = InitialiserHuffman(&tableOcc);
    Arbre arbreHuffman = ConstruireArbre(file);
    if (EstVide(arbreHuffman)) {
        fprintf(stderr, "Erreur lors de la construction de l'arbre de Huffman.\n");
        fclose(fichier);
        return 1;
    }
    AfficherArbre(arbreHuffman);
    ConstruireCode(arbreHuffman);
    fichier_encode = fopen(argv[2], "wb");
    if (fichier_encode == NULL) {
        perror("Erreur d'ouverture du fichier de sortie");
        fclose(fichier);
        return 1;
    }
    rewind(fichier);
    Encoder(fichier, fichier_encode, arbreHuffman, tableOcc.total);
    fclose(fichier_encode);
    fclose(fichier);
    return 0;
}
