#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "chess.h"

static int mateIn(const Position *p, int n);

static int defenderLoses(const Position *q, int n)
{
    Move replyMoves[MAX_MOVES];
    int inCheckStatus = inCheck(q, q->whiteToMove);
    int moveCount, i;

    if (n == 1 && !inCheckStatus) {
        return 0;
    }

    moveCount = genMoves(q, replyMoves);

    if (moveCount == 0) {
        return inCheckStatus;
    }

    if (n == 1) {
        return 0;
    }

    for (i = 0; i < moveCount; i++) {
        Position nextPosition = *q;
        makeMove(&nextPosition, replyMoves[i]);

        if (!mateIn(&nextPosition, n - 1)) {
            return 0;
        }
    }

    return 1;
}

static int mateIn(const Position *p, int n)
{
    Move moves[MAX_MOVES];
    int moveCount = genMoves(p, moves), i;

    for (i = 0; i < moveCount; i++) {
        Position nextPosition = *p;
        makeMove(&nextPosition, moves[i]);

        if (defenderLoses(&nextPosition, n)) {
            return 1;
        }
    }

    return 0;
}

int main(void)
{
    char *line;

    while ((line = readLine(stdin)) != NULL) {
        Position pos;
        int depth, found = 0;

        if (strcmp(line, "quit") == 0) {
            free(line);
            break;
        }

        if (fenParse(&pos, line) != 0 || !positionValid(&pos)) {
            printf("INVALID\n");
        } else {
            for (depth = 1; depth <= 3 && !found; depth++) {
                if (mateIn(&pos, depth)) {
                    printf("MATE %d\n", depth);
                    found = 1;
                }
            }

            if (!found) {
                printf("NONE\n");
            }
        }

        fflush(stdout);
        free(line);
    }

    return 0;
}
