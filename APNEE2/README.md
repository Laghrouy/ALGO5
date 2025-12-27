# Générateurs de chaînes parenthésées (C)

Ce projet fournit:
- Des générateurs de chaînes correctement parenthésées (par longueur minimale, par profondeur minimale)
- Un générateur de chaînes mal parenthésées (plusieurs cas d'erreurs)
- Une implémentation de pile simple pour gérer l'imbrication

## Construction

- Compiler:

make

- Nettoyer:

make clean

## Utilisation

Exécutable: ./apnee_gen

Modes:
- len: génération équilibrée d'au moins une longueur minimale
- depth: génération équilibrée avec profondeur minimale
- bad: génération mal parenthésée selon un cas

Options communes:
- -n N: nombre de chaînes à générer (défaut 5)
- --seed S: graine aléatoire (0 = temps)
- --alphabet A: alphabet de caractères non-parenthèses (défaut abcxyz012345)
- --probs o,c,t: probabilités respectives d'ouvrir, fermer, texte (défaut 40,40,20)
- --parens P: choisir sous-ensemble parmi ()[]{} (ex: (){})

Mode len:
- --min L: longueur minimale (défaut 32)

Mode depth:
- --mind D: profondeur minimale (défaut 3)
- --target T: longueur cible (défaut ≈ 2*D+8)

Mode bad:
- --kind K: extra_close | missing_close | mismatch | misorder | random (défaut random)
- --base B: longueur de base équilibrée avant insertion d'erreur (défaut 32)

Exemples:

./apnee_gen len --min 40 -n 3 --seed 42
./apnee_gen depth --mind 5 --target 50 -n 2
./apnee_gen bad --kind mismatch --base 40 -n 5

## Algorithmes

On dérive l'algorithme de vérification via une pile:
- Pour les versions équilibrées, on choisit aléatoirement à chaque pas entre:
  - Ouvrir une parenthèse (choix du type aléatoire), empiler
  - Fermer si possible (ferme la correspondante du sommet de pile), dépiler
  - Émettre un caractère non-parenthèse
- On continue jusqu'à atteindre l'objectif (longueur ou profondeur), puis on ferme tout ce qui reste en pile.

Pour la version profondeur minimale, on force d'abord min_depth ouvertures successives, puis on continue comme ci-dessus jusqu'à atteindre target_len (ou une valeur par défaut).

Pour les versions mal parenthésées, on génère d'abord une chaîne équilibrée de base, puis on injecte une erreur contrôlée parmi:
- extra_close: insertion d'une fermante orpheline
- missing_close: suppression de fermantes de fin
- mismatch: remplacement d'une fermante par un autre type
- misorder: permutation de deux fermantes consécutives ou insertion créant un croisement

## Tests et stratégie de détection de bugs

- Varier --probs pour encourager profondeur (open plus élevé) ou fermeture
- Varier --parens pour tester supports partiels
- Fixer --seed pour reproductibilité; essayer plusieurs seeds
- Utiliser bad pour s'assurer que les vérificateurs détectent bien tous les cas

## Fichiers

- src/pile.h, src/pile.c: pile de caractères (API: pile_initialiser, pile_empiler, pile_depiler, etc.)
- src/generateur.h, src/generateur.c: API des générateurs (generer_equilibree_longueur_min, generer_equilibree_profondeur_min, generer_desequilibree)
- src/main.c: CLI
- Makefile: build

## Licence

Ce code est fourni pour usage pédagogique.