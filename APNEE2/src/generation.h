#ifndef GENERATION_H
#define GENERATION_H

#include <stddef.h>

typedef struct OptionsGeneration {
    const char *alphabet;       // caractères non-parenthèses
    int prob_ouvrir;            // 0..100
    int prob_fermer;            // 0..100
    int prob_texte;             // 0..100
    const char *ouvrantes;      // "([{"
    const char *fermantes;      // ")]}"
} OptionsGeneration;

typedef enum TypeDesequilibre {
    DESQ_FERMANTE_SUPPL,   // insertion d’une fermante orpheline à une position aléatoire
    DESQ_FERMANTE_MANQUE,  // suppression de plusieurs fermantes en fin
    DESQ_TYPE_MAUVAIS,     // remplacement d’une fermante par une fermante d’un autre type.
    DESQ_ORDRE_MAUVAIS,    // permutation de deux fermantes consécutives
    DESQ_ALEATOIRE         // choisit une erreur aleatoire parmi celles implementées
} TypeDesequilibre;

// Initialiser la RNG
void initialiser_hasard(unsigned int graine);

#endif // GENERATION_H
