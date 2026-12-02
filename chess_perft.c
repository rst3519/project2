
#include <stdio.h>
#include <stdlib.h>

#include "chess.h"

int main(void)
{
    char *fen = readLine(stdin);
    char *depthLine = readLine(stdin);
    Position pos;
    int depth = 0;

    if (depthLine) {
        depth = atoi(depthLine);
    }

    if (!fen || fenParse(&pos, fen) != 0) {
        printf("0\n");
    } else {
        printf("%llu\n", perft(&pos, depth));
    }

    free(fen);
    free(depthLine);

    return 0;
}
