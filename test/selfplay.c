/*
 * Palmwars self-play harness: Palm (player 0) at level L vs 1..4 bot
 * "humans". Re-implements the game rules of Src/Palmwars.c 1:1 (turn
 * order, reinforcement timing, PalmwarsCombat, level-1 PalmwarsMabAttack
 * with its UInt8 arithmetic) and uses Src/PalmwarsAI.c unchanged.
 *
 *   ./selfplay [games-per-map] [humans] [human-bot-level] [maps.bin]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../Src/PalmwarsAI.h"

static unsigned int AiRand(unsigned int n) { return n ? (unsigned)(rand() % n) : 0; }
#include "../Src/PalmwarsAI.c"

#define MAXS 100
#define NONE 5

typedef struct { int n; unsigned char x[MAXS], y[MAXS]; char cs[MAXS][16]; } Map;
static Map maps[64];
static int numMaps;

static unsigned char occ[MAXS], arm[MAXS];
static int nS;
static char cs[MAXS][16];

static void LoadMaps(const char *fn)
{
    FILE *fp = fopen(fn, "rb");
    unsigned char b[65536];
    int len, off = 2, i, j;
    if (!fp) { perror(fn); exit(1); }
    len = fread(b, 1, sizeof b, fp);
    fclose(fp);
    numMaps = b[0];
    for (i = 0; i < numMaps; i++)
    {
        maps[i].n = b[off]; off += 2;
        for (j = 0; j < maps[i].n; j++)
        {
            maps[i].x[j] = b[off]; maps[i].y[j] = b[off + 1];
            memcpy(maps[i].cs[j], b + off + 2, 16);
            off += 18;
        }
    }
    if (off != len) fprintf(stderr, "warning: %d bytes parsed of %d\n", off, len);
}

static int R(int n) { return n > 0 ? rand() % n : 0; }

/* ---- PalmwarsCombat, verbatim logic ---- */
static double root[82];
static void Combat(int from, int to, int numArmies)
{
    double n, s_d, a_d, m_d, s1, d1, r_d;
    unsigned char s = numArmies;
    int m, r, l;
    if (numArmies == 0) return;
    s_d = s; a_d = arm[to];
    n = (s_d * s_d) / (a_d * a_d);
    m = R(9) + 1; m_d = m;
    n = n * (0.75 + m_d / 20.00);
    if (n >= 1) { int q = s * arm[to]; s1 = root[q > 81 ? 81 : q]; d1 = a_d; }
    else        { int q = (unsigned char)(arm[to] * s); d1 = root[q > 81 ? 81 : q]; s1 = s_d; }
    do
    {
        int N = (int)(unsigned short)(d1 + s1);
        r = N > 0 ? R(N) + 1 : 0;
        r_d = r;
        if (r_d > d1) { l = 0; s1 -= 1; } else { l = 1; d1 -= 1; }
        if (l == 0) arm[to]--; else { s--; arm[from]--; }
    } while (s > 0 && arm[to] > 0);
    if (arm[to] == 0) { arm[to] = s; arm[from] -= s; occ[to] = occ[from]; }
    if (arm[from] == 0) occ[from] = NONE;
}

static void Reinforce(int p)
{
    int i, k, c;
    for (i = 0; i < nS; i++)
        if (occ[i] == p)
        {
            c = 0;
            for (k = 0; cs[i][k]; k++) if (occ[cs[i][k] - 'A'] == p) c++;
            if (c > 1) { arm[i]++; if (arm[i] > 9) arm[i] = 9; }
        }
}

/* ---- level 1: PalmwarsMabAttack / PalmwarsMabCombat ---- */
static void MabCombat(int f, int t)
{
    unsigned char as;
    if (occ[t] == 0 || occ[t] == NONE)
    {
        as = (unsigned char)((arm[f] - arm[t]) / 2);
        arm[f] -= as; arm[t] += as;
        if (arm[t] > 0) occ[t] = 0;
    }
    else { as = arm[f] - 1; Combat(f, t, as); }
    if (arm[f] == 0) occ[f] = NONE;
}

static void MabAttack(void)
{
    unsigned char m, n, o, frn, ds, dif, target, g, en;
    unsigned char a0[9] = "!", a1[9];
    int have = 0;
    for (m = 0; m < nS; m++)
    {
        if (occ[m] != 0) continue;
        for (n = 0; n < strlen(cs[m]); n++)
        {
            target = cs[m][n] - 'A';
            dif = arm[m] - arm[target] + 75;
            ds = 75 - arm[target];
            frn = 65;
            if (occ[target] != 0)
            {
                for (o = 0; o < strlen(cs[target]); o++) { g = cs[target][o] - 'A'; if (occ[g] == 0) frn += arm[g]; }
                en = 75;
                for (o = 0; o < strlen(cs[m]); o++) { g = cs[m][o] - 'A'; if (occ[g] == 0) en -= arm[g]; }
                a1[0] = dif; a1[1] = ds; a1[2] = frn; a1[3] = en; a1[4] = 'X'; a1[5] = 'X';
                a1[6] = m + 65; a1[7] = target + 65; a1[8] = 0;
                if (!have || memcmp(a0, a1, 8) < 0) { memcpy(a0, a1, 9); have = 1; }
            }
        }
    }
    if (have) MabCombat(a0[6] - 'A', a0[7] - 'A');
}

/* ---- generic move execution (human form / AI) ---- */
static void DoMove(int p, int f, int t, int n)
{
    if (n == 0) return;
    if (occ[t] != NONE && occ[t] != p) Combat(f, t, n);
    else
    {
        occ[t] = p; arm[t] += n; arm[f] -= n;
        if (arm[f] == 0) occ[f] = NONE;
        if (arm[t] > 9) arm[t] = 9;
    }
}

static void ToState(AiState *s)
{
    int i;
    for (i = 0; i < nS && i < AI_MAXS; i++) { s->occ[i] = occ[i]; s->arm[i] = arm[i]; }
}

#include <time.h>
static double tSum[6], tMax[6]; static long tCnt[6];
static void AiMoveFor(int p, int level, int movesLeft)
{
    AiState s; AiMove m; clock_t c0; double dt;
    ToState(&s);
    c0 = clock();
    AiChooseMove(&s, p, level, movesLeft, &m);
    if (p == 0)
    {
        dt = (double)(clock() - c0) / CLOCKS_PER_SEC;
        tSum[level] += dt; tCnt[level]++; if (dt > tMax[level]) tMax[level] = dt;
    }
    if (m.n > arm[m.f]) { fprintf(stderr, "bad move\n"); exit(2); }
    DoMove(p, m.f, m.t, m.n);
}

/* returns winner, or -1 for a draw */
static int Winner(int numPlayers)
{
    int c[6] = {0}, i, alive = 0, w = -1;
    for (i = 0; i < nS; i++) if (occ[i] <= 4) c[occ[i]]++;
    for (i = 0; i <= numPlayers; i++) if (c[i]) { alive++; w = i; }
    return alive == 1 ? w : -2;
}

static int PlayGame(int mapIdx, int palmLevel, int humans, int humanLevel)
{
    Map *mp = &maps[mapIdx];
    AiState s;
    int i, p, turn, order[4], w, idx, mv, first;

    nS = mp->n;
    memcpy(cs, mp->cs, sizeof cs);
    AiSetMap(nS, &cs[0][0], 16);
    for (i = 0; i < MAXS; i++) { occ[i] = NONE; arm[i] = 0; }

    for (p = 1; p <= humans; p++)
    {
        ToState(&s);
        i = AiChooseStart(&s, p, 3);
        occ[i] = p; arm[i] = 5;
    }
    if (palmLevel <= 1)
    {
        do i = R(nS); while (occ[i] != NONE);
    }
    else
    {
        ToState(&s);
        i = AiChooseStart(&s, 0, palmLevel);
    }
    occ[i] = 0; arm[i] = 9;

    for (turn = 1; turn <= 150; turn++)
    {
        first = R(humans) + 1;
        for (i = 0; i < humans; i++) { order[i] = first++; if (first > humans) first = 1; }

        /* Palm turn (PalmwarsMabsTurn) */
        if (turn > 2) Reinforce(0);
        for (mv = 2; mv >= 1; mv--)
        {
            if (palmLevel <= 1) MabAttack();
            else AiMoveFor(0, palmLevel, mv);
        }
        if ((w = Winner(humans)) >= 0) return w;

        for (idx = 0; idx < humans; idx++)
        {
            p = order[idx];
            for (i = 0; i < nS; i++) if (occ[i] == p) break;
            if (i == nS) continue;
            if (turn > 1) Reinforce(p);
            for (mv = 2; mv >= 1; mv--)
            {
                AiMoveFor(p, humanLevel, mv);
                if ((w = Winner(humans)) >= 0) return w;
            }
        }
    }
    return -1;
}

int main(int argc, char **argv)
{
    int games = argc > 1 ? atoi(argv[1]) : 20;
    int humans = argc > 2 ? atoi(argv[2]) : 1;
    int hl = argc > 3 ? atoi(argv[3]) : 3;
    const char *fn = argc > 4 ? argv[4] : "../Rsc/palmwarsmaps.bin";
    int L, mi, g, w, lmin = 1;

    if (getenv("L5W")) aiL5W = atoi(getenv("L5W"));
    if (getenv("L5K")) aiL5K = atoi(getenv("L5K"));
    if (getenv("L5P")) aiL5Pess = atoi(getenv("L5P"));
    if (getenv("L5F")) aiL5Flags = atoi(getenv("L5F"));
    if (getenv("LMIN")) lmin = atoi(getenv("LMIN"));
    for (w = 0; w < 82; w++) root[w] = floor(sqrt(w) * 1e6 + 0.5) / 1e6;
    srand(getenv("SEED") ? atoi(getenv("SEED")) : 12345);
    LoadMaps(fn);
    printf("%d maps, %d games/map, Palm vs %d bot(s) of level %d\n", numMaps, games, humans, hl);
    printf("lvl  palm-win  human-win  draw   per-map palm wins\n");
    for (L = lmin; L <= 5; L++)
    {
        int pw = 0, hw = 0, dr = 0;
        char per[256] = "";
        for (mi = 0; mi < numMaps; mi++)
        {
            int mw = 0;
            if (maps[mi].n < humans + 1 + 2) continue;
            for (g = 0; g < games; g++)
            {
                w = PlayGame(mi, L, humans, hl);
                if (w == 0) { pw++; mw++; } else if (w > 0) hw++; else dr++;
            }
            sprintf(per + strlen(per), "%c%d ", 'A' + mi, mw);
        }
        printf("L%d   %5.1f%%    %5.1f%%   %4.1f%%  %s\n", L,
               100.0 * pw / (pw + hw + dr), 100.0 * hw / (pw + hw + dr), 100.0 * dr / (pw + hw + dr), per);
        if (tCnt[L]) printf("     think: avg %.2f ms, max %.2f ms per Palm move\n", 1000 * tSum[L] / tCnt[L], 1000 * tMax[L]);
        fflush(stdout);
    }
    return 0;
}
