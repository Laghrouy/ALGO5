#ifndef GENERATEUR_EQ_PROFONDEUR_H
#define GENERATEUR_EQ_PROFONDEUR_H

#include <stddef.h>
#include "generation.h"

char *generer_equilibree_profondeur_min(size_t profondeur_min, size_t longueur_cible, const OptionsGeneration *opts, size_t *longueur_sortie);

#endif // GENERATEUR_EQ_PROFONDEUR_H
