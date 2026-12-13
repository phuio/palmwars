/************************************************************************
 * File:     PalmwarsAI.h
 * Purpose:  Computer opponent ("Palm") levels 2-5 for Palmwars.
 *           Level 1 is the original Mabwar logic in Palmwars.c.
 *
 * The module is platform independent (no PalmOS calls) so the very
 * same code runs in the game and in the self-play harness (test/).
 * It is compiled by #including PalmwarsAI.c into the user's unit.
 ************************************************************************/
#ifndef PALMWARS_AI_H
#define PALMWARS_AI_H

#define AI_MAXS      64     /* max stars on a map handled by the AI   */
#define AI_MAXLINKS  16
#define AI_PLAYERS   5      /* 0 = Palm, 1..4 = humans                 */
#define AI_NONE      5      /* == PLAYER_NONE                          */
#define AI_MAXLEVEL  5

typedef struct
{
    unsigned char occ[AI_MAXS];   /* occupier, AI_NONE = empty */
    unsigned char arm[AI_MAXS];   /* armies 0..9               */
} AiState;

typedef struct
{
    unsigned char f;   /* from star                         */
    unsigned char t;   /* to star                           */
    unsigned char n;   /* armies to send, 0 = pass the move */
} AiMove;

/* Must be supplied by the includer: uniform random 0..n-1 */
static unsigned int AiRand(unsigned int n);

/* links: numStars strings of linked star letters ('A' = star 0),
 * each 'stride' bytes apart (the game's cs[][] array). */
static void AiSetMap(int numStars, const char *links, int stride);

/* Pick the start star for player 'me' (levels >= 3 choose cleverly). */
static int  AiChooseStart(const AiState *s, int me, int level);

/* Choose the next move for 'me'. movesLeft = moves remaining this turn
 * (2 or 1). Returns 0 and m->n == 0 to pass. */
static int  AiChooseMove(const AiState *s, int me, int level, int movesLeft, AiMove *m);

#endif
