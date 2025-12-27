CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic
LDFLAGS :=

SRC_DIR := src
BIN := apnee_gen

SRCS := $(SRC_DIR)/pile.c \
	$(SRC_DIR)/generateur_equilibre_longueur.c \
	$(SRC_DIR)/generateur_equilibre_profondeur.c \
	$(SRC_DIR)/generateur_desequilibre.c \
	$(SRC_DIR)/main.c

.PHONY: all clean dist

all: $(BIN)

$(BIN): $(SRCS)
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDFLAGS)

clean:
	rm -f $(BIN)

dist:
	tar -czf apnee2_sources.tar.gz $(SRC_DIR) Makefile README.md
