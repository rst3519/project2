
/**
 * @file chess.c
 * @brief Chess engine implementation.
 * @author Rohit Tripathi
 * @course CSCI-243 Project 2
 */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "chess.h"

static const int knightFileOffsets[8] = {1, 2, 2, 1, -1, -2, -2, -1};
static const int knightRankOffsets[8] = {2, 1, -1, -2, -2, -1, 1, 2};
static const int directionFileOffsets[8] = {1, -1, 0, 0, 1, 1, -1, -1};
static const int directionRankOffsets[8] = {0, 0, 1, -1, 1, -1, 1, -1};

/* Helper functions */

static int isWhitePiece(char piece)
{
    return isupper((unsigned char)piece) ? 1 : 0;
}

static int onBoard(int file, int rank)
{
    return file >= 0 && file < 8 && rank >= 0 && rank < 8;
}

static int parseUint(const char **s, int *out)
{
    int value = 0;
    int digits = 0;

    while (**s >= '0' && **s <= '9') {
        if (value < 1000000) {
            value = value * 10 + (**s - '0');
        }

        (*s)++;
        digits++;
    }

    *out = value;
    return digits > 0 ? 0 : -1;
}

/* FEN handling */

int fenParse(Position *p, const char *fen)
{
    const char *s = fen;
    int rank = 7;
    int file = 0;

    memset(p, 0, sizeof *p);
    p->ep = -1;

    while (*s && *s != ' ') {
        char c = *s;

        if (c == '/') {
            if (file != 8 || rank == 0) {
                return -1;
            }

            rank--;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';

            if (file > 8) {
                return -1;
            }
        } else if (strchr("KQRBNPkqrbnp", c)) {
            if (file >= 8) {
                return -1;
            }

            p->board[rank * 8 + file] = c;
            file++;
        } else {
            return -1;
        }

        s++;
    }

    if (rank != 0 || file != 8 || *s != ' ') {
        return -1;
    }

    s++;

    if (*s == 'w') {
        p->whiteToMove = 1;
    } else if (*s == 'b') {
        p->whiteToMove = 0;
    } else {
        return -1;
    }

    s++;

    if (*s != ' ') {
        return -1;
    }

    s++;

    if (*s == '-') {
        s++;
    } else {
        int any = 0;

        while (*s && *s != ' ') {
            if (*s == 'K') {
                p->castle |= CASTLE_WK;
            } else if (*s == 'Q') {
                p->castle |= CASTLE_WQ;
            } else if (*s == 'k') {
                p->castle |= CASTLE_BK;
            } else if (*s == 'q') {
                p->castle |= CASTLE_BQ;
            } else {
                return -1;
            }

            any = 1;
            s++;
        }

        if (!any) {
            return -1;
        }
    }

    if (*s != ' ') {
        return -1;
    }

    s++;

    if (*s == '-') {
        s++;
    } else {
        int wantedRank = p->whiteToMove ? '6' : '3';

        if (*s < 'a' || *s > 'h' || s[1] != wantedRank) {
            return -1;
        }

        p->ep = (s[1] - '1') * 8 + (s[0] - 'a');
        s += 2;
    }

    if (*s != ' ') {
        return -1;
    }

    s++;

    if (parseUint(&s, &p->halfmove) != 0 || *s != ' ') {
        return -1;
    }

    s++;

    if (parseUint(&s, &p->fullmove) != 0 || p->fullmove < 1) {
        return -1;
    }

    while (*s == ' ' || *s == '\t' || *s == '\r') {
        s++;
    }

    return *s == '\0' ? 0 : -1;
}

static int epCapturable(const Position *p)
{
    Move moves[MAX_MOVES];
    int count;
    int i;

    if (p->ep < 0) {
        return 0;
    }

    count = genMoves(p, moves);

    for (i = 0; i < count; i++) {
        char piece = p->board[moves[i].from];

        if ((piece == 'P' || piece == 'p')
            && moves[i].to == p->ep
            && p->board[moves[i].to] == 0
            && (moves[i].from & 7) != (moves[i].to & 7)) {
            return 1;
        }
    }

    return 0;
}

void positionKey(const Position *p, char *buf)
{
    int rank;
    int file;
    int emptyRun;
    int len = 0;

    for (rank = 7; rank >= 0; rank--) {
        emptyRun = 0;

        for (file = 0; file < 8; file++) {
            char piece = p->board[rank * 8 + file];

            if (piece == 0) {
                emptyRun++;
            } else {
                if (emptyRun > 0) {
                    buf[len++] = (char)('0' + emptyRun);
                    emptyRun = 0;
                }

                buf[len++] = piece;
            }
        }

        if (emptyRun > 0) {
            buf[len++] = (char)('0' + emptyRun);
        }

        if (rank > 0) {
            buf[len++] = '/';
        }
    }

    buf[len++] = ' ';
    buf[len++] = p->whiteToMove ? 'w' : 'b';
    buf[len++] = ' ';

    if (p->castle == 0) {
        buf[len++] = '-';
    } else {
        if (p->castle & CASTLE_WK) {
            buf[len++] = 'K';
        }

        if (p->castle & CASTLE_WQ) {
            buf[len++] = 'Q';
        }

        if (p->castle & CASTLE_BK) {
            buf[len++] = 'k';
        }

        if (p->castle & CASTLE_BQ) {
            buf[len++] = 'q';
        }
    }

    buf[len++] = ' ';

    if (epCapturable(p)) {
        buf[len++] = (char)('a' + (p->ep & 7));
        buf[len++] = (char)('1' + (p->ep >> 3));
    } else {
        buf[len++] = '-';
    }

    buf[len] = '\0';
}

void fenWrite(const Position *p, char *buf)
{
    positionKey(p, buf);
    sprintf(buf + strlen(buf), " %d %d", p->halfmove, p->fullmove);
}

/* Check detection */

int squareAttacked(const Position *p, int sq, int byWhite)
{
    int file = sq & 7;
    int rank = sq >> 3;
    int i;

    char pawn = byWhite ? 'P' : 'p';
    char knight = byWhite ? 'N' : 'n';
    char king = byWhite ? 'K' : 'k';
    char rook = byWhite ? 'R' : 'r';
    char bishop = byWhite ? 'B' : 'b';
    char queen = byWhite ? 'Q' : 'q';

    int pawnRank = byWhite ? rank - 1 : rank + 1;

    if (pawnRank >= 0 && pawnRank < 8) {
        if (file > 0 && p->board[pawnRank * 8 + file - 1] == pawn) {
            return 1;
        }

        if (file < 7 && p->board[pawnRank * 8 + file + 1] == pawn) {
            return 1;
        }
    }

    for (i = 0; i < 8; i++) {
        int nextFile = file + knightFileOffsets[i];
        int nextRank = rank + knightRankOffsets[i];

        if (onBoard(nextFile, nextRank)
            && p->board[nextRank * 8 + nextFile] == knight) {
            return 1;
        }

        nextFile = file + directionFileOffsets[i];
        nextRank = rank + directionRankOffsets[i];

        if (onBoard(nextFile, nextRank)
            && p->board[nextRank * 8 + nextFile] == king) {
            return 1;
        }
    }

    for (i = 0; i < 8; i++) {
        int nextFile = file + directionFileOffsets[i];
        int nextRank = rank + directionRankOffsets[i];
        char slider = i < 4 ? rook : bishop;

        while (onBoard(nextFile, nextRank)) {
            char piece = p->board[nextRank * 8 + nextFile];

            if (piece) {
                if (piece == slider || piece == queen) {
                    return 1;
                }

                break;
            }

            nextFile += directionFileOffsets[i];
            nextRank += directionRankOffsets[i];
        }
    }

    return 0;
}

int kingSquare(const Position *p, int white)
{
    char king = white ? 'K' : 'k';
    int sq;

    for (sq = 0; sq < 64; sq++) {
        if (p->board[sq] == king) {
            return sq;
        }
    }

    return -1;
}

int inCheck(const Position *p, int white)
{
    int kingSq = kingSquare(p, white);

    if (kingSq < 0) {
        return 0;
    }

    return squareAttacked(p, kingSq, !white);
}

/* Move generation */

static void addMove(Move *out, int *count, int from, int to, char promo)
{
    out[*count].from = from;
    out[*count].to = to;
    out[*count].promo = promo;
    (*count)++;
}

static void addPawnMove(Move *out, int *count, int from, int to, int promotion)
{
    if (promotion) {
        addMove(out, count, from, to, 'q');
        addMove(out, count, from, to, 'r');
        addMove(out, count, from, to, 'b');
        addMove(out, count, from, to, 'n');
    } else {
        addMove(out, count, from, to, 0);
    }
}

static int genPseudo(const Position *p, Move *out)
{
    int count = 0;
    int sq;
    int white = p->whiteToMove;

    for (sq = 0; sq < 64; sq++) {
        char piece = p->board[sq];
        int file = sq & 7;
        int rank = sq >> 3;
        int i;
        char upper;

        if (!piece || isWhitePiece(piece) != white) {
            continue;
        }

        upper = (char)toupper((unsigned char)piece);

        if (upper == 'P') {
            int direction = white ? 1 : -1;
            int startRank = white ? 1 : 6;
            int lastRank = white ? 7 : 0;
            int nextRank = rank + direction;
            int fileOffset;

            if (nextRank < 0 || nextRank > 7) {
                continue;
            }

            if (!p->board[nextRank * 8 + file]) {
                addPawnMove(out, &count, sq, nextRank * 8 + file,
                            nextRank == lastRank);

                if (rank == startRank
                    && !p->board[(rank + 2 * direction) * 8 + file]) {
                    addMove(out, &count, sq,
                            (rank + 2 * direction) * 8 + file, 0);
                }
            }

            for (fileOffset = -1; fileOffset <= 1; fileOffset += 2) {
                int nextFile = file + fileOffset;
                int to;
                char target;

                if (nextFile < 0 || nextFile > 7) {
                    continue;
                }

                to = nextRank * 8 + nextFile;
                target = p->board[to];

                if (target && isWhitePiece(target) != white) {
                    addPawnMove(out, &count, sq, to, nextRank == lastRank);
                } else if (!target && to == p->ep
                           && p->board[to - direction * 8] == (white ? 'p' : 'P')) {
                    addMove(out, &count, sq, to, 0);
                }
            }
        } else if (upper == 'N' || upper == 'K') {
            for (i = 0; i < 8; i++) {
                int nextFile = file + (upper == 'N'
                                       ? knightFileOffsets[i]
                                       : directionFileOffsets[i]);
                int nextRank = rank + (upper == 'N'
                                       ? knightRankOffsets[i]
                                       : directionRankOffsets[i]);

                if (onBoard(nextFile, nextRank)) {
                    char target = p->board[nextRank * 8 + nextFile];

                    if (!target || isWhitePiece(target) != white) {
                        addMove(out, &count, sq, nextRank * 8 + nextFile, 0);
                    }
                }
            }

            if (piece == 'K' && sq == 4) {
                if ((p->castle & CASTLE_WK) && p->board[7] == 'R'
                    && !p->board[5] && !p->board[6]
                    && !squareAttacked(p, 4, 0)
                    && !squareAttacked(p, 5, 0)
                    && !squareAttacked(p, 6, 0)) {
                    addMove(out, &count, 4, 6, 0);
                }

                if ((p->castle & CASTLE_WQ) && p->board[0] == 'R'
                    && !p->board[1] && !p->board[2] && !p->board[3]
                    && !squareAttacked(p, 4, 0)
                    && !squareAttacked(p, 3, 0)
                    && !squareAttacked(p, 2, 0)) {
                    addMove(out, &count, 4, 2, 0);
                }
            } else if (piece == 'k' && sq == 60) {
                if ((p->castle & CASTLE_BK) && p->board[63] == 'r'
                    && !p->board[61] && !p->board[62]
                    && !squareAttacked(p, 60, 1)
                    && !squareAttacked(p, 61, 1)
                    && !squareAttacked(p, 62, 1)) {
                    addMove(out, &count, 60, 62, 0);
                }

                if ((p->castle & CASTLE_BQ) && p->board[56] == 'r'
                    && !p->board[57] && !p->board[58] && !p->board[59]
                    && !squareAttacked(p, 60, 1)
                    && !squareAttacked(p, 59, 1)
                    && !squareAttacked(p, 58, 1)) {
                    addMove(out, &count, 60, 58, 0);
                }
            }
        } else {
            int start = (upper == 'B') ? 4 : 0;
            int end = (upper == 'R') ? 4 : 8;

            for (i = start; i < end; i++) {
                int nextFile = file + directionFileOffsets[i];
                int nextRank = rank + directionRankOffsets[i];

                while (onBoard(nextFile, nextRank)) {
                    char target = p->board[nextRank * 8 + nextFile];

                    if (!target) {
                        addMove(out, &count, sq, nextRank * 8 + nextFile, 0);
                    } else {
                        if (isWhitePiece(target) != white) {
                            addMove(out, &count, sq, nextRank * 8 + nextFile, 0);
                        }

                        break;
                    }

                    nextFile += directionFileOffsets[i];
                    nextRank += directionRankOffsets[i];
                }
            }
        }
    }

    return count;
}

/* Move execution */

void makeMove(Position *p, Move m)
{
    char piece = p->board[m.from];
    char captured = p->board[m.to];

    int white = p->whiteToMove;
    int isPawn = (piece == 'P' || piece == 'p');
    int newEp = -1;

    if (isPawn && p->ep >= 0 && m.to == p->ep && captured == 0
        && (m.from & 7) != (m.to & 7)) {
        p->board[white ? m.to - 8 : m.to + 8] = 0;
        captured = 1;
    }

    p->board[m.to] = piece;
    p->board[m.from] = 0;

    if (m.promo) {
        p->board[m.to] = white
            ? (char)toupper((unsigned char)m.promo)
            : (char)tolower((unsigned char)m.promo);
    }

    if ((piece == 'K' || piece == 'k')
        && (m.to - m.from == 2 || m.from - m.to == 2)) {
        if (m.to > m.from) {
            p->board[m.from + 1] = p->board[m.from + 3];
            p->board[m.from + 3] = 0;
        } else {
            p->board[m.from - 1] = p->board[m.from - 4];
            p->board[m.from - 4] = 0;
        }
    }

    if (m.from == 0 || m.to == 0) {
        p->castle &= ~CASTLE_WQ;
    }

    if (m.from == 7 || m.to == 7) {
        p->castle &= ~CASTLE_WK;
    }

    if (m.from == 4) {
        p->castle &= ~(CASTLE_WK | CASTLE_WQ);
    }

    if (m.from == 56 || m.to == 56) {
        p->castle &= ~CASTLE_BQ;
    }

    if (m.from == 63 || m.to == 63) {
        p->castle &= ~CASTLE_BK;
    }

    if (m.from == 60) {
        p->castle &= ~(CASTLE_BK | CASTLE_BQ);
    }

    if (isPawn && (m.to - m.from == 16 || m.from - m.to == 16)) {
        newEp = (m.from + m.to) / 2;
    }

    if (isPawn || captured) {
        p->halfmove = 0;
    } else {
        p->halfmove++;
    }

    if (!white) {
        p->fullmove++;
    }

    p->whiteToMove = !white;
    p->ep = newEp;
}

int genMoves(const Position *p, Move *out)
{
    Move temp[MAX_MOVES];
    int count = genPseudo(p, temp);
    int i;
    int legalCount = 0;
    int white = p->whiteToMove;

    for (i = 0; i < count; i++) {
        Position next = *p;

        makeMove(&next, temp[i]);

        if (!inCheck(&next, white)) {
            out[legalCount++] = temp[i];
        }
    }

    return legalCount;
}

/* UCI move handling */

int moveParse(const char *s, Move *m)
{
    size_t len = strlen(s);

    if (len != 4 && len != 5) {
        return -1;
    }

    if (s[0] < 'a' || s[0] > 'h'
        || s[1] < '1' || s[1] > '8'
        || s[2] < 'a' || s[2] > 'h'
        || s[3] < '1' || s[3] > '8') {
        return -1;
    }

    m->promo = 0;

    if (len == 5) {
        if (!strchr("qrbn", s[4])) {
            return -1;
        }

        m->promo = s[4];
    }

    m->from = (s[1] - '1') * 8 + (s[0] - 'a');
    m->to = (s[3] - '1') * 8 + (s[2] - 'a');

    return 0;
}

void moveStr(Move m, char *buf)
{
    buf[0] = (char)('a' + (m.from & 7));
    buf[1] = (char)('1' + (m.from >> 3));
    buf[2] = (char)('a' + (m.to & 7));
    buf[3] = (char)('1' + (m.to >> 3));
    buf[4] = m.promo;
    buf[5] = '\0';

    if (!m.promo) {
        buf[4] = '\0';
    }
}

int moveFind(const Position *p, const char *s, Move *out)
{
    Move wanted;
    Move moves[MAX_MOVES];
    int count;
    int i;

    if (moveParse(s, &wanted) != 0) {
        return 0;
    }

    count = genMoves(p, moves);

    for (i = 0; i < count; i++) {
        if (moves[i].from == wanted.from
            && moves[i].to == wanted.to
            && moves[i].promo == wanted.promo) {
            *out = moves[i];
            return 1;
        }
    }

    return 0;
}

/* Position evaluation */

int insufficientMaterial(const Position *p)
{
    int knights = 0;
    int bishops = 0;
    int light = 0;
    int dark = 0;
    int sq;

    for (sq = 0; sq < 64; sq++) {
        char upper = (char)toupper((unsigned char)p->board[sq]);

        if (upper == 'P' || upper == 'R' || upper == 'Q') {
            return 0;
        }

        if (upper == 'N') {
            knights++;
        } else if (upper == 'B') {
            bishops++;

            if ((((sq & 7) + (sq >> 3)) & 1) == 0) {
                dark++;
            } else {
                light++;
            }
        }
    }

    if (knights == 0) {
        return dark == 0 || light == 0;
    }

    return knights == 1 && bishops == 0;
}

int positionValid(const Position *p)
{
    int whiteKings = 0;
    int blackKings = 0;
    int sq;

    for (sq = 0; sq < 64; sq++) {
        char piece = p->board[sq];

        if (piece == 'K') {
            whiteKings++;
        } else if (piece == 'k') {
            blackKings++;
        } else if ((piece == 'P' || piece == 'p')
                   && ((sq >> 3) == 0 || (sq >> 3) == 7)) {
            return 0;
        }
    }

    if (whiteKings != 1 || blackKings != 1) {
        return 0;
    }

    return !inCheck(p, !p->whiteToMove);
}

/* Perft */

unsigned long long perft(const Position *p, int depth)
{
    Move moves[MAX_MOVES];
    unsigned long long total = 0;
    int count;
    int i;

    if (depth <= 0) {
        return 1;
    }

    count = genMoves(p, moves);

    if (depth == 1) {
        return (unsigned long long)count;
    }

    for (i = 0; i < count; i++) {
        Position next = *p;

        makeMove(&next, moves[i]);
        total += perft(&next, depth - 1);
    }

    return total;
}

/* Input */

char *readLine(FILE *fp)
{
    size_t capacity = 128;
    size_t length = 0;
    char *buf = malloc(capacity);
    int c;

    if (!buf) {
        return NULL;
    }

    while ((c = fgetc(fp)) != EOF) {
        if (c == '\n') {
            buf[length] = '\0';
            return buf;
        }

        if (length + 1 >= capacity) {
            char *bigger;

            capacity *= 2;
            bigger = realloc(buf, capacity);

            if (!bigger) {
                free(buf);
                return NULL;
            }

            buf = bigger;
        }

        buf[length++] = (char)c;
    }

    if (length == 0) {
        free(buf);
        return NULL;
    }

    buf[length] = '\0';
    return buf;
}
