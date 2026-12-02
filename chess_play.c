#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "chess.h"

static const char *gameResult(const Position *p, int repeats)
{
    Move mv[MAX_MOVES];
    int n = genMoves(p, mv);

    if (n == 0) {
        if (inCheck(p, p->whiteToMove)) {
            return p->whiteToMove ? "RESULT 0-1 checkmate"
                                  : "RESULT 1-0 checkmate";
        }
        return "RESULT 1/2-1/2 stalemate";
    }

    if (insufficientMaterial(p)) {
        return "RESULT 1/2-1/2 insufficient";
    }

    if (p->halfmove >= 100) {
        return "RESULT 1/2-1/2 fifty-move";
    }

    if (repeats >= 3) {
        return "RESULT 1/2-1/2 threefold";
    }

    return NULL;
}

int main(void)
{
    Position pos;
    char (*keys)[FEN_MAX] = NULL;
    size_t nkeys = 0, cap = 0, i;
    char *line;

    fenParse(&pos, START_FEN);

    cap = 64;
    keys = malloc(cap * sizeof *keys);
    if (!keys) {
        return 0;
    }

    positionKey(&pos, keys[nkeys++]);

    while ((line = readLine(stdin)) != NULL) {
        Move m;
        char fen[FEN_MAX];
        const char *result;
        int repeats = 0;

        if (strcmp(line, "quit") == 0) {
            free(line);
            break;
        }

        if (!moveFind(&pos, line, &m)) {
            printf("ILLEGAL %s\n", line);
            fflush(stdout);
            free(line);
            continue;
        }

        free(line);
        makeMove(&pos, m);
        fenWrite(&pos, fen);
        printf("%s\n", fen);

        if (nkeys == cap) {
            char (*bigger)[FEN_MAX];
            cap *= 2;
            bigger = realloc(keys, cap * sizeof *keys);

            if (!bigger) {
                break;
            }

            keys = bigger;
        }

        positionKey(&pos, keys[nkeys++]);

        for (i = 0; i < nkeys; i++) {
            if (strcmp(keys[i], keys[nkeys - 1]) == 0) {
                repeats++;
            }
        }

        result = gameResult(&pos, repeats);

        if (result) {
            printf("%s\n", result);
            fflush(stdout);
            free(keys);
            return 0;
        }

        fflush(stdout);
    }

    printf("RESULT INCOMPLETE\n");
    fflush(stdout);
    free(keys);

    return 0;
}
