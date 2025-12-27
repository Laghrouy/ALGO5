#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "generation.h"
#include "generateur_equilibre_longueur.h"
#include "generateur_equilibre_profondeur.h"
#include "generateur_desequilibre.h"

static void usage(const char *prog) {
    fprintf(stderr,
        "Usage: %s MODE [options]\n"
        "Modes:\n"
    "  len   - génération équilibrée par longueur minimale\n"
    "  depth - génération équilibrée par profondeur minimale\n"
    "  bad   - génération mal parenthésée\n"
        "Options communes:\n"
    "  -n N                  nombre de chaînes (défaut 5)\n"
    "  --graine S            graine aléatoire (alias: --seed)\n"
    "  --alphabet A         alphabet de bruit (défaut abcxyz012345)\n"
    "  --probas o,c,t       probabilités ouvrir,fermer,texte (alias: --probs)\n"
    "  --parentheses P      types de parenthèses parmi ()[]{} (alias: --parens)\n"
        "Mode len:\n"
    "  --longueur-min L     longueur minimale (alias: --min) (défaut 32)\n"
        "Mode depth:\n"
    "  --profondeur-min D   profondeur minimale (alias: --mind) (défaut 3)\n"
    "  --longueur-cible T   longueur cible (alias: --target) (défaut ≈ 2*D+8)\n"
        "Mode bad:\n"
    "  --type K              extra_close|missing_close|mismatch|misorder|random (alias: --kind)\n"
    "  --base B              longueur de base équilibrée avant erreur (défaut 32)\n",
        prog);
}

static void set_parens(const char *spec, const char **open_set, const char **close_set,
                       char open_buf[4], char close_buf[4]) {
    // spec ex: "()[]{}" ou subset comme "(){}"
    // Construit open_buf et close_buf dans le même ordre
    size_t k = 0; size_t n = strlen(spec);
    for (size_t i = 0; i + 1 < n && k < 3; ++i) {
        char a = spec[i]; char b = spec[i+1];
        if ((a == '(' && b == ')') || (a == '[' && b == ']') || (a == '{' && b == '}')) {
            open_buf[k] = a; close_buf[k] = b; ++k; ++i;
        }
    }
    open_buf[k] = '\0'; close_buf[k] = '\0';
    if (k == 0) { // fallback
            strcpy(open_buf, "([{"); strcpy(close_buf, ")]}");
    }
    *open_set = open_buf; *close_set = close_buf;
}

int main(int argc, char **argv) {
    if (argc < 2) { usage(argv[0]); return 1; }
    const char *mode = argv[1];
    size_t n = 5;
    unsigned int seed = 0;
    OptionsGeneration opts = {0};
    opts.alphabet = NULL; // utiliser défaut si NULL
    opts.prob_ouvrir = 40; opts.prob_fermer = 40; opts.prob_texte = 20;
    opts.ouvrantes = NULL; opts.fermantes = NULL;
    char open_buf[4] = {0};
    char close_buf[4] = {0};

    size_t min_len = 32;
    size_t min_depth = 3;
    size_t target = 0;
    TypeDesequilibre kind = DESQ_ALEATOIRE;
    size_t base = 32;

    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            n = (size_t)strtoul(argv[++i], NULL, 10);
        } else if ((strcmp(argv[i], "--seed") == 0 || strcmp(argv[i], "--graine") == 0) && i + 1 < argc) {
            seed = (unsigned int)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--alphabet") == 0 && i + 1 < argc) {
            opts.alphabet = argv[++i];
        } else if ((strcmp(argv[i], "--probs") == 0 || strcmp(argv[i], "--probas") == 0) && i + 1 < argc) {
            char *spec = argv[++i];
            int o=40,c=40,t=20; sscanf(spec, "%d,%d,%d", &o,&c,&t);
            opts.prob_ouvrir = o; opts.prob_fermer = c; opts.prob_texte = t;
        } else if ((strcmp(argv[i], "--parens") == 0 || strcmp(argv[i], "--parentheses") == 0) && i + 1 < argc) {
            set_parens(argv[++i], &opts.ouvrantes, &opts.fermantes, open_buf, close_buf);
        } else if (strcmp(mode, "len") == 0 && (strcmp(argv[i], "--min") == 0 || strcmp(argv[i], "--longueur-min") == 0) && i + 1 < argc) {
            min_len = (size_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(mode, "depth") == 0 && (strcmp(argv[i], "--mind") == 0 || strcmp(argv[i], "--profondeur-min") == 0) && i + 1 < argc) {
            min_depth = (size_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(mode, "depth") == 0 && (strcmp(argv[i], "--target") == 0 || strcmp(argv[i], "--longueur-cible") == 0) && i + 1 < argc) {
            target = (size_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(mode, "bad") == 0 && (strcmp(argv[i], "--kind") == 0 || strcmp(argv[i], "--type") == 0) && i + 1 < argc) {
            const char *k = argv[++i];
            if (strcmp(k, "extra_close") == 0) kind = DESQ_FERMANTE_SUPPL;
            else if (strcmp(k, "missing_close") == 0) kind = DESQ_FERMANTE_MANQUE;
            else if (strcmp(k, "mismatch") == 0) kind = DESQ_TYPE_MAUVAIS;
            else if (strcmp(k, "misorder") == 0) kind = DESQ_ORDRE_MAUVAIS;
            else kind = DESQ_ALEATOIRE;
        } else if (strcmp(mode, "bad") == 0 && strcmp(argv[i], "--base") == 0 && i + 1 < argc) {
            base = (size_t)strtoul(argv[++i], NULL, 10);
        } else {
            // ignorer ou afficher usage partiel
        }
    }

    initialiser_hasard(seed);

    for (size_t i = 0; i < n; ++i) {
        size_t out_len = 0;
        char *s = NULL;
        if (strcmp(mode, "len") == 0) {
            s = generer_equilibree_longueur_min(min_len, (opts.alphabet||opts.ouvrantes)? &opts : NULL, &out_len);
        } else if (strcmp(mode, "depth") == 0) {
            s = generer_equilibree_profondeur_min(min_depth, target, (opts.alphabet||opts.ouvrantes)? &opts : NULL, &out_len);
        } else if (strcmp(mode, "bad") == 0) {
            s = generer_desequilibree(kind, base, (opts.alphabet||opts.ouvrantes)? &opts : NULL, &out_len);
        } else {
            usage(argv[0]);
            return 1;
        }
        if (!s) {
            fprintf(stderr, "Erreur: génération échouée\n");
            return 2;
        }
        printf("%s\n", s);
        free(s);
    }
    return 0;
}
