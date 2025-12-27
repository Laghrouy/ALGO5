#include <stdio.h>     // Pour FILE, fopen, fclose, fprintf, perror
#include <stddef.h>    // Pour NULL
#include "arbrebin.h"  // Inclure l'en-tête qui définit 'Arbre' et 'LireArbre'
#include "bfile.h"     // Accès bit à bit


/*
FONCTION : Décoder un fichier compressé à l'aide de l'arbre de Huffman.
PARAMETRES :
    - fichier_encode : fichier encodé à décoder (en lecture).
    - fichier_decode : fichier de sortie pour les données décodées (en écriture).
    - ArbreHuffman : arbre de Huffman utilisé pour le décodage.
RETURN : Aucun, écrit les données décodées dans fichier_decode.
*/
void Decoder(FILE *fichier_encode, FILE *fichier_decode, Arbre ArbreHuffman, unsigned long long taille_message) {
    if (EstVide(ArbreHuffman)) {
        fprintf(stderr, "Erreur : arbre de Huffman vide pour le décodage.\n");
        return;
    }
    BFILE *bf_in = bstart(fichier_encode, "r");
    if (bf_in == NULL) {
        fprintf(stderr, "Erreur : impossible d'initialiser la lecture bit à bit.\n");
        return;
    }
    unsigned long long symboles_decodes = 0;
    while (symboles_decodes < taille_message) {
        Arbre courant = ArbreHuffman;
        while (!(EstVide(FilsGauche(courant)) && EstVide(FilsDroit(courant)))) {
            int bit = bitread(bf_in);
            if (bit == -1) {
                fprintf(stderr, "Flux encodé incomplet ou corrompu.\n");
                bstop(bf_in);
                return;
            }
            courant = (bit == 0) ? FilsGauche(courant) : FilsDroit(courant);
            if (EstVide(courant)) {
                fprintf(stderr, "Flux encodé corrompu : chemin invalide.\n");
                bstop(bf_in);
                return;
            }
        }
        fputc(Etiq(courant), fichier_decode);
        symboles_decodes++;
    }
    bstop(bf_in);
}

/*
FONCTION : Point d'entrée du programme. Décodage d'un fichier compressé avec Huffman.
PARAMETRES :
    - argc : nombre d'arguments en ligne de commande.
    - argv : tableau contenant les arguments de la ligne de commande.
RETURN : 0 si le programme s'exécute avec succès, 1 sinon.
*/
int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <fichier encodé> <fichier décodé>\n", argv[0]);
        return 1;
    }
    FILE *fichier_encode = fopen(argv[1], "rb");
    FILE *fichier_decode = fopen(argv[2], "wb");
    if (fichier_encode == NULL || fichier_decode == NULL) {
        perror("Erreur d'ouverture de fichier");
        return 1;
    }
    Arbre ArbreHuffman = LireArbre(fichier_encode);
    unsigned long long taille_message = 0;
    size_t lu = fread(&taille_message, sizeof(unsigned long long), 1, fichier_encode);
    if (lu != 1) {
        fprintf(stderr, "Fichier encodé invalide : taille du message absente.\n");
        fclose(fichier_encode);
        fclose(fichier_decode);
        return 1;
    }
    Decoder(fichier_encode, fichier_decode, ArbreHuffman, taille_message);
    fclose(fichier_encode);
    fclose(fichier_decode);
    return 0;
}
