/**
 * @file chess.h
 * @brief Chess engine interface.
 * @author Rohit Tripath
 * @course CSCI-243 Project 2
 */

#ifndef CHESS_H
#define CHESS_H

#include <stdio.h>

#define MAX_MOVES 512
#define FEN_MAX 128

#define CASTLE_WK 1
#define CASTLE_WQ 2
#define CASTLE_BK 4
#define CASTLE_BQ 8

#define START_FEN "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"

typedef struct {
    int from;
    int to;
    char promo;
} Move;

typedef struct {
    char board[64];
    int whiteToMove;
    int castle;
    int ep;
    int halfmove;
    int fullmove;
} Position;

/* FEN handling */
int fenParse(Position *p, const char *fen);
void positionKey(const Position *p, char *buf);
void fenWrite(const Position *p, char *buf);

/* Check detection */
int squareAttacked(const Position *p, int sq, int byWhite);
int kingSquare(const Position *p, int white);
int inCheck(const Position *p, int white);

/* Move generation and execution */
int genMoves(const Position *p, Move *out);
void makeMove(Position *p, Move m);
int moveParse(const char *s, Move *m);
void moveStr(Move m, char *buf);
int moveFind(const Position *p, const char *s, Move *out);

/* Position evaluation */
int insufficientMaterial(const Position *p);
int positionValid(const Position *p);
unsigned long long perft(const Position *p, int depth);

/* Input */
char *readLine(FILE *fp);

#endif
