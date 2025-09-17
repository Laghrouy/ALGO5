
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#define NMAX 50000		/* peut etre modifie si necessaire */



/*
generation_aleatoire
Donnees : t : tableau d'entiers de taille > n, n : entier > 0
Resultat : les valeurs t[0..n-1] ont ete initialisees avec n valeurs aleatoires
           prises dans [0,2147483647] selon une loi uniforme.
Pre-condition : le generateur aleatoire doit avoir ete initialise avec "srand"
*/

void generation_aleatoire(int t[], int n) {
  int i ;

  for (i=0 ; i<n ; i++) {
	  t[i] = rand() ;
  } ;
}

/*
generation_aleatoire_non_uniforme
Donnees : t : tableau d'entiers de taille > n, n : entier > 0
Resultat : les valeurs t[0..n-1] ont ete initialisees avec n valeurs aleatoires
           prises dans [0,2147483647].
Pre-condition : le generateur aleatoire doit avoir ete initialise avec "srand"
*/
void generation_aleatoire_non_uniforme(int t[], int n) {
  int i;
  int x = 0;

  for (i=0; i < n; i++) {
    t[i] = x;
    x = x + ((rand() % 10) - 2);
  }
}

/*
tri_insertion
Donnees : t : tableau d'entiers de taille > n, n : entier > 0
Resultat : le tableau t est trie en ordre croissant
*/
void tri_insertion(int t[], int n) {
  int i, j;
  int nb_comparaisons = 0;

  for (i = 0; i < n - 1; i++) {
    int min = i;
    for (j = i + 1; j < n; j++) {
      nb_comparaisons++;
      if (t[j] < t[min]) {
        min = j;
      }
    }
    if (min != i) {
      int tmp = t[i];
      t[i] = t[min];
      t[min] = tmp;
    }
  }
  printf("Nombre de comparaisons : %d\n", nb_comparaisons);
}

/*
tri_segmentation
Donnees : t : tableau d'entiers de taille > n, n : entier > 0
Resultat : le tableau t est trie en ordre croissant
*/
void tri_segmentation(int t[], int n) {
  /* A completer */
}



void lancer_mesures() {

  // Paramètres faciles à adapter
  int N_values[] = {100, 500, 1000, 5000}; // tailles de tableau à tester
  int num_N = sizeof(N_values) / sizeof(N_values[0]);
  int X = 10; // nombre de mesures par N

  srand(1503); // Initialisation du générateur aléatoire une seule fois

  int T[NMAX];

  printf("N\tMoyenne (s)\n");
  for (int idx = 0; idx < num_N; idx++) {
    int N = N_values[idx];
    double somme = 0.0;
    for (int i = 0; i < X; i++) {
      generation_aleatoire(T, N);
      clock_t debut = clock();
      tri_insertion(T, N);
      clock_t fin = clock();
      double temps = (double)(fin - debut) / CLOCKS_PER_SEC;
      somme += temps;
    }
    double moyenne = somme / X;
    printf("%d\t%.6f\n", N, moyenne);
  }
}
