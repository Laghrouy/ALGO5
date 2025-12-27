#ifndef PILE_H
#define PILE_H

#include <stdbool.h>
#include <stddef.h>

// Pile simple pour des caractères.

typedef struct Pile {
    char *donnees;
    size_t taille;
    size_t capacite;
} Pile;

bool pile_initialiser(Pile *p);
void pile_liberer(Pile *p);
bool pile_empiler(Pile *p, char c);
bool pile_depiler(Pile *p, char *sortie);
bool pile_sommet(const Pile *p, char *sortie);
bool pile_est_vide(const Pile *p);

#endif // PILE_H
