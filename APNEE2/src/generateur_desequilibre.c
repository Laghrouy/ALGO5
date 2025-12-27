#include "generation.h"
#include "generateur_desequilibre.h"
#include "generateur_equilibre_longueur.h"
#include <stdlib.h>
#include <string.h>

static int hasard(int n) { return n > 0 ? rand() % n : 0; }

// Valeurs par défaut
static const char *ALPH_DEFAUT = "abcxyz012345";
static const char *OUVRANTES_DEFAUT = "([{";
static const char *FERMANTES_DEFAUT = ")]}";

// Déclaration du générateur équilibré
char *generer_equilibree_longueur_min(size_t longueur_min, const OptionsGeneration *opts, size_t *longueur_sortie);

static void ajouter_char(char **tampon, size_t *lenp, size_t *capp, char ch) {
    if (*lenp + 1 >= *capp) {
        size_t nc = (*capp == 0) ? 64 : (*capp * 2);
        char *nb = (char *)realloc(*tampon, nc);
        if (!nb) return;
        *tampon = nb; *capp = nc;
    }
    (*tampon)[(*lenp)++] = ch; (*tampon)[*lenp] = '\0';
}

char *generer_desequilibree(TypeDesequilibre type, size_t longueur_base, const OptionsGeneration *opts_in, size_t *longueur_sortie) {
    if (longueur_base < 4) longueur_base = 8;
    // Normaliser les options
    OptionsGeneration obuf; const OptionsGeneration *opts = opts_in;
    if (!opts) {
        obuf.alphabet = ALPH_DEFAUT;
        obuf.prob_ouvrir = 40; obuf.prob_fermer = 40; obuf.prob_texte = 20;
        obuf.ouvrantes = OUVRANTES_DEFAUT; obuf.fermantes = FERMANTES_DEFAUT;
        opts = &obuf;
    }

    size_t len = 0;
    char *base = generer_equilibree_longueur_min(longueur_base, opts, &len);
    if (!base) return NULL;

    char *buf = NULL; size_t cap = 0; size_t nlen = 0;

    switch (type) {
        case DESQ_FERMANTE_SUPPL: {
            size_t pos = hasard((int)(len ? len : 1));
            for (size_t i = 0; i < pos; ++i) ajouter_char(&buf, &nlen, &cap, base[i]);
            ajouter_char(&buf, &nlen, &cap, opts->fermantes[hasard((int)strlen(opts->fermantes))]);
            for (size_t i = pos; i < len; ++i) ajouter_char(&buf, &nlen, &cap, base[i]);
            break;
        }
        case DESQ_FERMANTE_MANQUE: {
            size_t couper = len / 4 + 1; if (couper >= len) couper = len / 2;
            size_t garder = len > couper ? len - couper : len;
            for (size_t i = 0; i < garder; ++i) ajouter_char(&buf, &nlen, &cap, base[i]);
            break;
        }
        case DESQ_TYPE_MAUVAIS: {
            size_t pos = 0, i;
            for (i = 0; i < len; ++i) { if (strchr(opts->fermantes, base[i])) { pos = i; break; } }
            if (i == len) pos = len / 2;
            for (size_t j = 0; j < len; ++j) {
                if (j == pos) {
                    size_t n = strlen(opts->fermantes);
                    char c = opts->fermantes[hasard((int)n)];
                    if (c == base[j] && n > 1) c = opts->fermantes[(hasard((int)(n - 1)) + 1) % n];
                    ajouter_char(&buf, &nlen, &cap, c);
                } else ajouter_char(&buf, &nlen, &cap, base[j]);
            }
            break;
        }
        case DESQ_ORDRE_MAUVAIS: {
            size_t i = 0; int permute = 0;
            while (i + 1 < len) {
                if (strchr(opts->fermantes, base[i]) && strchr(opts->fermantes, base[i+1])) {
                    for (size_t j = 0; j < i; ++j) ajouter_char(&buf, &nlen, &cap, base[j]);
                    ajouter_char(&buf, &nlen, &cap, base[i+1]);
                    ajouter_char(&buf, &nlen, &cap, base[i]);
                    for (size_t j = i + 2; j < len; ++j) ajouter_char(&buf, &nlen, &cap, base[j]);
                    permute = 1; break;
                }
                ++i;
            }
            if (!permute) {
                size_t pos = len / 2;
                for (size_t j = 0; j < pos; ++j) ajouter_char(&buf, &nlen, &cap, base[j]);
                ajouter_char(&buf, &nlen, &cap, opts->fermantes[hasard((int)strlen(opts->fermantes))]);
                ajouter_char(&buf, &nlen, &cap, opts->fermantes[hasard((int)strlen(opts->fermantes))]);
                for (size_t j = pos; j < len; ++j) ajouter_char(&buf, &nlen, &cap, base[j]);
            }
            break;
        }
        case DESQ_ALEATOIRE: {
            int pick = hasard(4);
            free(base);
            return generer_desequilibree((TypeDesequilibre)pick, longueur_base, opts, longueur_sortie);
        }
    }

    free(base);
    if (longueur_sortie) *longueur_sortie = nlen;
    return buf;
}
