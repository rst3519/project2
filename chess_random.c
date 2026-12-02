#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "chess.h"

int main(int argc, char **argv)
{
    char *line;
    int dummy = 0;

    (void)argc;
    (void)argv;

    srand((unsigned)time(NULL) ^ (unsigned)clock() ^ (unsigned)(size_t)&dummy);

    while ((line = readLine(stdin)) != NULL) {
        if (strncmp(line, "result", 6) == 0) {
            free(line);
            break;
        }

        if (strncmp(line, "position ", 9) == 0) {
            Position pos;
            Move mv[MAX_MOVES];

            if (fenParse(&pos, line + 9) == 0) {
                int n = genMoves(&pos, mv);

                if (n > 0) {
                    char buf[8];
                    moveStr(mv[rand() % n], buf);
                    printf("%s\n", buf);
                    fflush(stdout);
                }
            }
        }

        free(line);
    }

    return 0;
}
