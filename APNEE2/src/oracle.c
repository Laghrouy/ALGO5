#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int OracleParenthesage(FILE * input, int reponse) {
  if (input) {
    fseek(input, 0, SEEK_SET);
  }

  char *pile = NULL;
  size_t taille = 0, capacite = 0;

  int correct = 1; 
  int c;

  while ((c = fgetc(input)) != EOF) {
    if (c == '(' || c == '[' || c == '{') {
      if (taille + 1 > capacite) {
        size_t nouv = capacite ? capacite * 2 : 16;
        char *np = (char *)realloc(pile, nouv);
        if (!np) { correct = 0; break; }
        pile = np; capacite = nouv;
      }
      pile[taille++] = (char)c;
    } else if (c == ')' || c == ']' || c == '}') {
      if (taille == 0) { correct = 0; break; }
      char o = pile[taille - 1];
      int match = (o == '(' && c == ')') || (o == '[' && c == ']') || (o == '{' && c == '}');
      if (!match) { correct = 0; break; }
      // dépiler
      taille--;
    } else {
      // ignorer les autres caractères
    }
  }

  if (correct && taille != 0) {
    correct = 0;
  }

  reponse = (reponse == correct) ? 1 : 0;

  free(pile);
  return reponse;
}

int main(int argc, char * argv[]) {
  FILE * input;
  FILE * output;
  char output_string[25];
  char *s;
  // Valeur booleenne de la sortie (vrai pour "Bon parenthesage")
  int output_value;

  if (argc < 3) {
    printf("Usage: %s <input_file> <output_file>\n", argv[0]);
    return 1;
  }

  input = fopen(argv[1], "r");
  if (input == NULL) {
    fprintf(stderr, "Erreur lors de l'ouverture du fichier %s\n", argv[1]);
    return 1;
  }

  output = fopen(argv[2], "r");
  if (output == NULL) {
    fprintf(stderr, "Erreur lors de l'ouverture du fichier %s\n", argv[2]);
    fclose(input);
    return 1;
  }

  s = fgets(output_string, 25, output);
  if (s==NULL) {
    fprintf(stderr, "Erreur lors de la lecture dans le fichier %s\n", argv[2]);
    fclose(input);
    fclose(output);
    return 1;
  }
  
  if (strcmp(output_string,"Bon parenthesage\n") == 0) {
    output_value = 1;
  } else if (strcmp(output_string,"Mauvais parenthesage\n") == 0) {
    output_value = 0;
  } else {
    printf("ERREUR\n");
    fclose(input);
    fclose(output);
    return 1;
  }

  if (OracleParenthesage(input,output_value)) {
    printf("OK\n");
    fclose(input);
    fclose(output);
    return 0;
  } else {
    printf("ERREUR\n");
    fclose(input);
    fclose(output);
    return 1;
  }
}
