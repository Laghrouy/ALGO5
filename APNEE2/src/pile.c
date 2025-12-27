#include "pile.h"
#include <stdlib.h>

#define PILE_CAP_INITIALE 16

bool pile_initialiser(Pile *p) {
    if (!p) return false;
    p->taille = 0;
    p->capacite = PILE_CAP_INITIALE;
    p->donnees = (char *)malloc(p->capacite * sizeof(char));
    return p->donnees != NULL;
}

void pile_liberer(Pile *p) {
    if (!p) return;
    free(p->donnees);
    p->donnees = NULL;
    p->taille = 0;
    p->capacite = 0;
}

static bool pile_agrandir(Pile *p) {
    size_t nouv = p->capacite ? p->capacite * 2 : PILE_CAP_INITIALE;
    char *nd = (char *)realloc(p->donnees, nouv * sizeof(char));
    if (!nd) return false;
    p->donnees = nd;
    p->capacite = nouv;
    return true;
}

bool pile_empiler(Pile *p, char c) {
    if (!p) return false;
    if (p->taille == p->capacite) {
        if (!pile_agrandir(p)) return false;
    }
    p->donnees[p->taille++] = c;
    return true;
}

bool pile_depiler(Pile *p, char *sortie) {
    if (!p || p->taille == 0) return false;
    char v = p->donnees[--p->taille];
    if (sortie) *sortie = v;
    return true;
}

bool pile_sommet(const Pile *p, char *sortie) {
    if (!p || p->taille == 0) return false;
    if (sortie) *sortie = p->donnees[p->taille - 1];
    return true;
}

bool pile_est_vide(const Pile *p) {
    return !p || p->taille == 0;
}
