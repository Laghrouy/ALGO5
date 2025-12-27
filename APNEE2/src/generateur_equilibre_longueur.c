#include "generation.h"
#include "generateur_equilibre_longueur.h"
#include "pile.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const char *ALPH_DEFAUT = "abcxyz012345";
static const char *OUVRANTES_DEFAUT = "([{";
static const char *FERMANTES_DEFAUT = ")]}";

static int hasard(int n) { return n > 0 ? rand() % n : 0; }

void initialiser_hasard(unsigned int graine) {
    if (graine == 0) graine = (unsigned int)time(NULL);
    srand(graine);
}

static char fermante_associee(const char *ouvrantes, const char *fermantes, char ouvr) {
    const char *p = strchr(ouvrantes, ouvr);
    if (!p) return '?';
    size_t idx = (size_t)(p - ouvrantes);
    return fermantes[idx];
}

static char ouvrir_aleatoire(const char *ouvrantes) {
    size_t n = strlen(ouvrantes);
    return ouvrantes[hasard((int)n)];
}

static char caractere_aleatoire(const char *alphabet) {
    size_t n = strlen(alphabet);
    return alphabet[hasard((int)n)];
}

static void ajouter_char(char **tampon, size_t *len, size_t *cap, char c) {
    if (*len + 1 >= *cap) {
        size_t nc = (*cap == 0) ? 64 : (*cap * 2);
        char *nb = (char *)realloc(*tampon, nc);
        if (!nb) return;
        *tampon = nb;
        *cap = nc;
    }
    (*tampon)[(*len)++] = c;
    (*tampon)[*len] = '\0';
}

static const OptionsGeneration *defauts(const OptionsGeneration *opts, OptionsGeneration *stock) {
    if (opts) return opts;
    stock->alphabet = ALPH_DEFAUT;
    stock->prob_ouvrir = 40;
    stock->prob_fermer = 40;
    stock->prob_texte = 20;
    stock->ouvrantes = OUVRANTES_DEFAUT;
    stock->fermantes = FERMANTES_DEFAUT;
    return stock;
}

char *generer_equilibree_longueur_min(size_t longueur_min, const OptionsGeneration *opts_in, size_t *longueur_sortie) {
    OptionsGeneration optbuf; const OptionsGeneration *opts = defauts(opts_in, &optbuf);
    Pile pile; pile_initialiser(&pile);
    char *buf = NULL; size_t len = 0, cap = 0;

    while (len < longueur_min) {
        int peut_fermer = !pile_est_vide(&pile);
        int p_ouv = opts->prob_ouvrir;
        int p_fer = peut_fermer ? opts->prob_fermer : 0;
        int p_txt = opts->prob_texte;
        int total = p_ouv + p_fer + p_txt;
        if (total == 0) { p_txt = 1; total = 1; }
        int r = hasard(total);
        if (r < p_ouv) {
            char o = ouvrir_aleatoire(opts->ouvrantes);
            pile_empiler(&pile, o);
            ajouter_char(&buf, &len, &cap, o);
        } else if (r < p_ouv + p_fer) {
            char sommet;
            if (pile_sommet(&pile, &sommet)) {
                char c = fermante_associee(opts->ouvrantes, opts->fermantes, sommet);
                pile_depiler(&pile, NULL);
                ajouter_char(&buf, &len, &cap, c);
            } else {
                ajouter_char(&buf, &len, &cap, caractere_aleatoire(opts->alphabet));
            }
        } else {
            ajouter_char(&buf, &len, &cap, caractere_aleatoire(opts->alphabet));
        }
    }

    char sommet;
    while (pile_depiler(&pile, &sommet)) {
        char c = fermante_associee(opts->ouvrantes, opts->fermantes, sommet);
        ajouter_char(&buf, &len, &cap, c);
    }
    pile_liberer(&pile);
    if (longueur_sortie) *longueur_sortie = len;
    return buf;
}
