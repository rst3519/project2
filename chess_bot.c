#define _POSIX_C_SOURCE 199309L

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "chess.h"

#define MOVE_MS 200.0
#define MATE_SCORE 30000
#define INF_SCORE 32000
#define MAX_DEPTH 10

static double searchStart;
static int searchAborted;
static unsigned long nodesSearched;

static double nowMs(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

static int outOfTime(void)
{
    if ((++nodesSearched & 1023UL) == 0 && nowMs() - searchStart > MOVE_MS) {
        searchAborted = 1;
    }
    return searchAborted;
}

static int pieceValue(char c)
{
    switch (toupper((unsigned char)c)) {
    case 'P': return 100;
    case 'N': return 320;
    case 'B': return 330;
    case 'R': return 500;
    case 'Q': return 900;
    default: return 0;
    }
}

static int centerDist(int file, int rank)
{
    int centerFile = file < 4 ? 3 - file : file - 4;
    int centerRank = rank < 4 ? 3 - rank : rank - 4;
    return centerFile + centerRank;
}

static int evaluate(const Position *p)
{
    int score = 0;
    int whiteNonPawnMaterial = 0, blackNonPawnMaterial = 0;
    int whiteKing = -1, blackKing = -1, sq;
    int whiteBishops = 0, blackBishops = 0, endgame;

    for (sq = 0; sq < 64; sq++) {
        char piece = p->board[sq];
        char upperPiece = (char)toupper((unsigned char)piece);

        if (!piece) {
            continue;
        }

        if (upperPiece == 'K') {
            if (isupper((unsigned char)piece)) {
                whiteKing = sq;
            } else {
                blackKing = sq;
            }
        } else if (upperPiece != 'P') {
            if (isupper((unsigned char)piece)) {
                whiteNonPawnMaterial += pieceValue(piece);
            } else {
                blackNonPawnMaterial += pieceValue(piece);
            }
        }
    }

    endgame = (whiteNonPawnMaterial + blackNonPawnMaterial) <= 2600;

    for (sq = 0; sq < 64; sq++) {
        char piece = p->board[sq];
        char upperPiece = (char)toupper((unsigned char)piece);
        int file = sq & 7, rank = sq >> 3, isWhite, centerDistance, value;

        if (!piece) {
            continue;
        }

        isWhite = isupper((unsigned char)piece) ? 1 : 0;
        centerDistance = centerDist(file, rank);
        value = pieceValue(piece);

        if (upperPiece == 'P') {
            int advance = isWhite ? rank - 1 : 6 - rank;
            value += advance * advance * 3;
        } else if (upperPiece == 'N') {
            value += (6 - centerDistance) * 6;
        } else if (upperPiece == 'B') {
            value += (6 - centerDistance) * 3;

            if (isWhite) {
                whiteBishops++;
            } else {
                blackBishops++;
            }
        } else if (upperPiece == 'K') {
            int relativeRank = isWhite ? rank : 7 - rank;

            if (endgame) {
                value += (6 - centerDistance) * 8;
            } else {
                value -= relativeRank * 12;

                if (relativeRank == 0 && (file == 6 || file == 2 || file == 1)) {
                    value += 25;
                }
            }
        }

        score += isWhite ? value : -value;
    }

    if (whiteBishops >= 2) {
        score += 30;
    }

    if (blackBishops >= 2) {
        score -= 30;
    }

    if (endgame && whiteKing >= 0 && blackKing >= 0) {
        int distance = abs((whiteKing & 7) - (blackKing & 7))
                     + abs((whiteKing >> 3) - (blackKing >> 3));

        if (score >= 300) {
            score += 10 * centerDist(blackKing & 7, blackKing >> 3) + 4 * (14 - distance);
        } else if (score <= -300) {
            score -= 10 * centerDist(whiteKing & 7, whiteKing >> 3) + 4 * (14 - distance);
        }
    }

    return p->whiteToMove ? score : -score;
}

static int isTactical(const Position *p, Move move)
{
    char piece = p->board[move.from];

    if (p->board[move.to] || move.promo) {
        return 1;
    }

    return (piece == 'P' || piece == 'p') && move.to == p->ep
           && (move.from & 7) != (move.to & 7);
}

static int moveScore(const Position *p, Move move)
{
    int score = 0;

    if (isTactical(p, move)) {
        int victim = p->board[move.to] ? pieceValue(p->board[move.to]) : 100;
        score = 10000 + victim * 10 - pieceValue(p->board[move.from]) / 10;

        if (move.promo == 'q') {
            score += 9000;
        }
    }

    return score;
}

static void orderMoves(const Position *p, Move *moves, int moveCount, Move first)
{
    int scores[MAX_MOVES], i, j;

    for (i = 0; i < moveCount; i++) {
        scores[i] = moveScore(p, moves[i]);

        if (moves[i].from == first.from && moves[i].to == first.to
            && moves[i].promo == first.promo) {
            scores[i] += 1000000;
        }
    }

    for (i = 0; i < moveCount; i++) {
        int best = i;

        for (j = i + 1; j < moveCount; j++) {
            if (scores[j] > scores[best]) {
                best = j;
            }
        }

        if (best != i) {
            Move tempMove = moves[i];
            int tempScore = scores[i];

            moves[i] = moves[best];
            scores[i] = scores[best];
            moves[best] = tempMove;
            scores[best] = tempScore;
        }
    }
}

static int qsearch(const Position *p, int alpha, int beta)
{
    Move moves[MAX_MOVES], tacticalMoves[MAX_MOVES];
    Move none = {-1, -1, 0};
    int moveCount, tacticalCount = 0, i, standPat;

    if (outOfTime()) {
        return 0;
    }

    standPat = evaluate(p);

    if (standPat >= beta) {
        return standPat;
    }

    if (standPat > alpha) {
        alpha = standPat;
    }

    moveCount = genMoves(p, moves);

    for (i = 0; i < moveCount; i++) {
        if (isTactical(p, moves[i])) {
            tacticalMoves[tacticalCount++] = moves[i];
        }
    }

    orderMoves(p, tacticalMoves, tacticalCount, none);

    for (i = 0; i < tacticalCount; i++) {
        Position nextPosition = *p;
        int score;

        makeMove(&nextPosition, tacticalMoves[i]);
        score = -qsearch(&nextPosition, -beta, -alpha);

        if (searchAborted) {
            return 0;
        }

        if (score >= beta) {
            return score;
        }

        if (score > alpha) {
            alpha = score;
        }
    }

    return alpha;
}

static int search(const Position *p, int depth, int alpha, int beta, int ply)
{
    Move moves[MAX_MOVES];
    Move none = {-1, -1, 0};
    int moveCount, i, best = -INF_SCORE, inCheckStatus;

    if (outOfTime()) {
        return 0;
    }

    inCheckStatus = inCheck(p, p->whiteToMove);

    if (inCheckStatus && ply < 20) {
        depth++;
    }

    if (depth <= 0) {
        return qsearch(p, alpha, beta);
    }

    moveCount = genMoves(p, moves);

    if (moveCount == 0) {
        return inCheckStatus ? -(MATE_SCORE - ply) : 0;
    }

    if (p->halfmove >= 100 || insufficientMaterial(p)) {
        return 0;
    }

    orderMoves(p, moves, moveCount, none);

    for (i = 0; i < moveCount; i++) {
        Position nextPosition = *p;
        int score;

        makeMove(&nextPosition, moves[i]);
        score = -search(&nextPosition, depth - 1, -beta, -alpha, ply + 1);

        if (searchAborted) {
            return 0;
        }

        if (score > best) {
            best = score;
        }

        if (best > alpha) {
            alpha = best;
        }

        if (alpha >= beta) {
            break;
        }
    }

    return best;
}

static Move chooseMove(const Position *p, Move *moves, int moveCount)
{
    Move best, tempMoves[MAX_MOVES];
    int depth, i;

    for (i = 0; i < moveCount; i++) {
        Position nextPosition = *p;
        makeMove(&nextPosition, moves[i]);

        if (inCheck(&nextPosition, nextPosition.whiteToMove)
            && genMoves(&nextPosition, tempMoves) == 0) {
            return moves[i];
        }
    }

    best = moves[0];

    if (moveCount == 1) {
        return best;
    }

    searchStart = nowMs();
    searchAborted = 0;
    nodesSearched = 0;

    for (depth = 1; depth <= MAX_DEPTH; depth++) {
        int alpha = -INF_SCORE, iterationScore = -INF_SCORE;
        Move iterationBest = best;
        int found = 0;

        orderMoves(p, moves, moveCount, best);

        for (i = 0; i < moveCount; i++) {
            Position nextPosition = *p;
            int score;

            makeMove(&nextPosition, moves[i]);
            score = -search(&nextPosition, depth - 1, -INF_SCORE, -alpha, 1);

            if (searchAborted) {
                break;
            }

            if (score > iterationScore) {
                iterationScore = score;
                iterationBest = moves[i];
                found = 1;

                if (score > alpha) {
                    alpha = score;
                }
            }
        }

        if (found) {
            best = iterationBest;
        }

        if (searchAborted || iterationScore >= MATE_SCORE - 100
            || iterationScore <= -(MATE_SCORE - 100)) {
            break;
        }
    }

    return best;
}

int main(int argc, char **argv)
{
    char *line;

    (void)argc;
    (void)argv;

    while ((line = readLine(stdin)) != NULL) {
        if (strncmp(line, "result", 6) == 0) {
            free(line);
            break;
        }

        if (strncmp(line, "position ", 9) == 0) {
            Position pos;
            Move moves[MAX_MOVES];

            if (fenParse(&pos, line + 9) == 0) {
                int moveCount = genMoves(&pos, moves);

                if (moveCount > 0) {
                    char moveBuffer[8];
                    moveStr(chooseMove(&pos, moves, moveCount), moveBuffer);
                    printf("%s\n", moveBuffer);
                    fflush(stdout);
                }
            }
        }

        free(line);
    }

    return 0;
}
