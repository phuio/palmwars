/************************************************************************
 * File:     PalmwarsAI.c
 * Purpose:  Computer opponent ("Palm") levels 2-5 for Palmwars.
 *           #included by Palmwars.c (game) and test/selfplay.c (harness).
 *
 * Combat in Palmwars is practically deterministic: the bigger force
 * always wins, equal forces are a coin toss, only the number of
 * survivors is random (see tools/combat_tables.py). The AI uses the
 * exact expected values of the original combat routine.
 *
 * Levels
 *   1  original Mabwar logic (in Palmwars.c, not here)
 *   2  greedy, one move at a time, sees which of its stars the enemy
 *      can take next turn, but makes the odd slip
 *   3  as 2 without slips, also values attack chances and pushes
 *      idle armies to the front line
 *   4  plans both moves of the turn together
 *   5  as 4, then simulates every enemy's reply before deciding
 ************************************************************************/

#include "PalmwarsAITables.h"

#define AI_F_THREAT  1
#define AI_F_OPP     2
#define AI_F_FRONT   4
#define AI_MAXMV     400
#define AI_NB        (AI_MAXLINKS * 2)
#define AI_WIN       1000000L
#ifndef AI_SLIP
#define AI_SLIP      25          /* level 2: % of moves that are not the best */
#endif

static int           aiN;
static unsigned char aiAdj[AI_MAXS][AI_MAXLINKS];  /* moves allowed f -> t   */
static unsigned char aiDeg[AI_MAXS];
static unsigned char aiIn[AI_MAXS][AI_NB];         /* who can move into me   */
static unsigned char aiInDeg[AI_MAXS];
static unsigned char aiNb[AI_MAXS][AI_NB];         /* undirected neighbours  */
static unsigned char aiNbDeg[AI_MAXS];

/* level-5 tuning: weight of the simulated reply (of 4), plans examined,
 * whether the reply model assumes the enemy wins coin tosses */
static int           aiL5W = 2, aiL5K = 12, aiL5Pess = 1, aiL5Flags = AI_F_THREAT | AI_F_OPP | AI_F_FRONT;

static AiMove        aiMv1[AI_MAXMV];
static AiMove        aiMv2[AI_MAXMV];
static AiMove        aiMv3[AI_MAXMV];
static long          aiSc1[AI_MAXMV];
static long          aiVal[AI_MAXS];
static unsigned char aiDist[AI_MAXS];
static unsigned char aiQueue[AI_MAXS];


/*----------------------------------------------------------------------*
 * Map                                                                  *
 *----------------------------------------------------------------------*/
static void AiAddUnique(unsigned char *list, unsigned char *deg, int max, int v)
{
    int k;
    for (k = 0; k < *deg; k++)
        if (list[k] == v) return;
    if (*deg < max) list[(*deg)++] = (unsigned char)v;
}

static void AiSetMap(int numStars, const char *links, int stride)
{
    int i, j, t;
    const char *p;

    if (numStars > AI_MAXS) numStars = AI_MAXS;
    aiN = numStars;
    for (i = 0; i < aiN; i++) aiDeg[i] = aiInDeg[i] = aiNbDeg[i] = 0;

    for (i = 0; i < aiN; i++)
    {
        p = links + i * stride;
        for (j = 0; p[j] != 0 && j < AI_MAXLINKS; j++)
        {
            t = p[j] - 'A';
            if (t < 0 || t >= aiN || t == i) continue;
            AiAddUnique(aiAdj[i], &aiDeg[i], AI_MAXLINKS, t);
            AiAddUnique(aiIn[t], &aiInDeg[t], AI_NB, i);
            AiAddUnique(aiNb[i], &aiNbDeg[i], AI_NB, t);
            AiAddUnique(aiNb[t], &aiNbDeg[t], AI_NB, i);
        }
    }
}


/*----------------------------------------------------------------------*
 * Rules                                                                *
 *----------------------------------------------------------------------*/
static int AiArm(const AiState *s, int i)
{
    int a = s->arm[i];
    return a > 9 ? 9 : a;
}

static int AiOwnLinks(const AiState *s, int i, int who)
{
    int k, c = 0;
    for (k = 0; k < aiDeg[i]; k++)
        if (s->occ[aiAdj[i][k]] == who) c++;
    return c;
}

/* +1 army at the start of the owner's turn? (PalmwarsReinforce) */
static int AiReinf(const AiState *s, int i)
{
    return (s->arm[i] < 9 && AiOwnLinks(s, i, s->occ[i]) > 1) ? 1 : 0;
}

static void AiReinforceAll(AiState *s, int who)
{
    unsigned char add[AI_MAXS];
    int i;
    for (i = 0; i < aiN; i++)
        add[i] = (s->occ[i] == who && AiOwnLinks(s, i, who) > 1) ? 1 : 0;
    for (i = 0; i < aiN; i++)
        if (add[i] && s->arm[i] < 9) s->arm[i]++;
}

static int AiIsEnemy(int occ, int me)
{
    return occ != me && occ != AI_NONE;
}

static int AiIsTie(const AiState *s, int me, const AiMove *m)
{
    return m->n > 0 && AiIsEnemy(s->occ[m->t], me) && s->arm[m->t] > 0 &&
           m->n == AiArm(s, m->t);
}

/* Expected result of a move; tieWin selects the branch of a 50/50 fight */
static void AiApply(AiState *s, int me, const AiMove *m, int tieWin)
{
    int f = m->f, t = m->t, n = m->n, a, v;

    if (n == 0) return;
    a = AiArm(s, t);

    if (!AiIsEnemy(s->occ[t], me) || a == 0)
    {
        s->occ[t] = (unsigned char)me;
        v = s->arm[t] + n;
        s->arm[t] = (unsigned char)(v > 9 ? 9 : v);
    }
    else if (n > a || (n == a && tieWin))
    {
        v = (aiWinSurvivors10[n][a] + 5) / 10;
        s->arm[t] = (unsigned char)(v < 1 ? 1 : v);
        s->occ[t] = (unsigned char)me;
    }
    else
    {
        v = (aiLossLeft10[n][a] + 5) / 10;
        s->arm[t] = (unsigned char)(v < 1 ? 1 : v);
    }

    s->arm[f] -= n;
    if (s->arm[f] == 0) s->occ[f] = AI_NONE;
}


/*----------------------------------------------------------------------*
 * Evaluation (from the point of view of 'me')                          *
 *----------------------------------------------------------------------*/
static long AiStarValue(const AiState *s, int i)
{
    return 40 + 10L * AiArm(s, i) + (AiOwnLinks(s, i, s->occ[i]) > 1 ? 15 : 0);
}

/* keep the 'max' largest values of a small list, return their sum */
static void AiTopInsert(long *top, int max, long v)
{
    int k;
    if (v <= top[max - 1]) return;
    for (k = max - 1; k > 0 && top[k - 1] < v; k--) top[k] = top[k - 1];
    top[k] = v;
}

static long AiEval(const AiState *s, int me, int flags)
{
    int  cnt[AI_PLAYERS + 1];
    long top[8];
    long score = 0, v, best;
    int  i, k, j, enemies = 0, att, head, tail, d, numTop;

    for (i = 0; i <= AI_PLAYERS; i++) cnt[i] = 0;

    for (i = 0; i < aiN; i++)
    {
        if (s->occ[i] == AI_NONE) continue;
        cnt[s->occ[i]]++;
        aiVal[i] = AiStarValue(s, i);
        if (s->occ[i] == me) score += aiVal[i];
        else                 score -= aiVal[i];
    }

    if (cnt[me] == 0) return -AI_WIN;
    for (i = 0; i < AI_PLAYERS; i++)
        if (i != me && cnt[i] > 0) enemies++;
    if (enemies == 0) return AI_WIN;

    if (flags & AI_F_FRONT)
    {
        /* armies far from any enemy are idle: penalise by distance */
        head = tail = 0;
        for (i = 0; i < aiN; i++)
        {
            aiDist[i] = 255;
            if (AiIsEnemy(s->occ[i], me)) { aiDist[i] = 0; aiQueue[tail++] = (unsigned char)i; }
        }
        while (head < tail)
        {
            i = aiQueue[head++];
            for (k = 0; k < aiNbDeg[i]; k++)
            {
                j = aiNb[i][k];
                if (aiDist[j] == 255) { aiDist[j] = aiDist[i] + 1; aiQueue[tail++] = (unsigned char)j; }
            }
        }
        for (i = 0; i < aiN; i++)
            if (s->occ[i] == me && aiDist[i] > 1)
            {
                d = aiDist[i] > 6 ? 6 : aiDist[i];
                score -= 2L * AiArm(s, i) * (d - 1);
            }
    }

    if (flags & AI_F_THREAT)
    {
        /* each enemy has two moves: the worst 2*enemies losses count */
        numTop = enemies * 2;
        if (numTop > 8) numTop = 8;
        for (k = 0; k < numTop; k++) top[k] = 0;
        for (i = 0; i < aiN; i++)
        {
            if (s->occ[i] != me) continue;
            best = 0;
            for (k = 0; k < aiInDeg[i]; k++)
            {
                j = aiIn[i][k];
                if (!AiIsEnemy(s->occ[j], me)) continue;
                att = AiArm(s, j) + AiReinf(s, j);
                if (att > AiArm(s, i))       v = aiVal[i] + 40;
                else if (att == AiArm(s, i)) v = (aiVal[i] + 40) / 2;
                else                         v = 0;
                if (v > best) best = v;
            }
            AiTopInsert(top, numTop, best);
        }
        for (k = 0; k < numTop; k++) score -= top[k] * 3 / 4;
    }

    if (flags & AI_F_OPP)
    {
        /* stars we can take next turn */
        top[0] = top[1] = 0;
        for (i = 0; i < aiN; i++)
        {
            if (!AiIsEnemy(s->occ[i], me)) continue;
            best = 0;
            for (k = 0; k < aiInDeg[i]; k++)
            {
                j = aiIn[i][k];
                if (s->occ[j] != me) continue;
                att = AiArm(s, j) + AiReinf(s, j);
                if (att > AiArm(s, i))       v = aiVal[i] + 40;
                else if (att == AiArm(s, i)) v = (aiVal[i] + 40) / 2;
                else                         v = 0;
                if (v > best) best = v;
            }
            AiTopInsert(top, 2, best);
        }
        score += (top[0] + top[1]) / 3;
    }

    return score;
}

static long AiExpEval(const AiState *s, int me, const AiMove *m, int flags)
{
    AiState t;
    long    e;

    t = *s;
    AiApply(&t, me, m, 1);
    e = AiEval(&t, me, flags);
    if (AiIsTie(s, me, m))
    {
        t = *s;
        AiApply(&t, me, m, 0);
        e = (e + AiEval(&t, me, flags)) / 2;
    }
    return e;
}


/*----------------------------------------------------------------------*
 * Move generation                                                      *
 *----------------------------------------------------------------------*/
static int AiPush(AiMove *mv, int cnt, int f, int t, int n, int max)
{
    int k;
    if (cnt >= max) return cnt;
    for (k = cnt - 1; k >= 0 && mv[k].f == f && mv[k].t == t; k--)
        if (mv[k].n == n) return cnt;
    mv[cnt].f = (unsigned char)f;
    mv[cnt].t = (unsigned char)t;
    mv[cnt].n = (unsigned char)n;
    return cnt + 1;
}

static int AiGenMoves(const AiState *s, int me, AiMove *mv)
{
    int cnt = 0, f, k, t, have, a, c, i;
    int cand[6];

    mv[cnt].f = mv[cnt].t = mv[cnt].n = 0;      /* pass */
    cnt++;

    for (f = 0; f < aiN; f++)
    {
        if (s->occ[f] != me || s->arm[f] == 0) continue;
        have = AiArm(s, f);
        for (k = 0; k < aiDeg[f]; k++)
        {
            t = aiAdj[f][k];
            a = AiArm(s, t);
            c = 0;
            if (!AiIsEnemy(s->occ[t], me) || a == 0)
            {
                if (s->occ[t] == me && a >= 9) continue;
                cand[c++] = 1;
                cand[c++] = have;
                cand[c++] = have - 1;
                cand[c++] = (have + 1) / 2;
                cand[c++] = 9 - a;
            }
            else
            {
                if (have < a) continue;
                cand[c++] = a;                    /* coin toss  */
                if (have > a)
                {
                    cand[c++] = a + 1;            /* just enough */
                    cand[c++] = have;             /* everything  */
                    cand[c++] = have - 1;
                    cand[c++] = (a + 1 + have) / 2;
                }
            }
            for (i = 0; i < c; i++)
                if (cand[i] >= 1 && cand[i] <= have)
                    cnt = AiPush(mv, cnt, f, t, cand[i], AI_MAXMV);
        }
    }
    return cnt;
}

/* best single move by expected evaluation; returns its score */
static long AiBestSingle(const AiState *s, int me, int flags, AiMove *mv, AiMove *best)
{
    int  n, i;
    long sc, bestSc = -AI_WIN * 2;

    n = AiGenMoves(s, me, mv);
    *best = mv[0];
    for (i = 0; i < n; i++)
    {
        sc = AiExpEval(s, me, &mv[i], flags) * 4 + AiRand(4);
        if (sc > bestSc) { bestSc = sc; *best = mv[i]; }
    }
    return bestSc / 4;
}


/*----------------------------------------------------------------------*
 * Level 5: simulate every enemy's reply                                *
 *----------------------------------------------------------------------*/
static long AiResponse(const AiState *s, int me, int flags)
{
    AiState st = *s;
    AiMove  m;
    int     p, k, alive, i;

    for (p = 0; p < AI_PLAYERS; p++)
    {
        if (p == me) continue;
        alive = 0;
        for (i = 0; i < aiN; i++) if (st.occ[i] == p) { alive = 1; break; }
        if (!alive) continue;

        AiReinforceAll(&st, p);
        for (k = 0; k < 2; k++)
        {
            AiBestSingle(&st, p, AI_F_THREAT, aiMv3, &m);
            AiApply(&st, p, &m, aiL5Pess);
        }
    }
    AiReinforceAll(&st, me);
    return AiEval(&st, me, flags);
}


/*----------------------------------------------------------------------*
 * Public                                                               *
 *----------------------------------------------------------------------*/
static int AiChooseStart(const AiState *s, int me, int level)
{
    int  i, k, j, head = 0, tail = 0, best = -1, near, d;
    long sc, bestSc = -1;

    /* distance from every occupied star */
    for (i = 0; i < aiN; i++)
    {
        aiDist[i] = 255;
        if (s->occ[i] != AI_NONE) { aiDist[i] = 0; aiQueue[tail++] = (unsigned char)i; }
    }
    while (head < tail)
    {
        i = aiQueue[head++];
        for (k = 0; k < aiNbDeg[i]; k++)
        {
            j = aiNb[i][k];
            if (aiDist[j] == 255) { aiDist[j] = aiDist[i] + 1; aiQueue[tail++] = (unsigned char)j; }
        }
    }

    for (i = 0; i < aiN; i++)
    {
        if (s->occ[i] != AI_NONE) continue;
        d = aiDist[i] > 6 ? 6 : aiDist[i];

        if (level < 3)
        {
            /* random star, but never within reach of a first-turn kill */
            sc = AiRand(100) + (d >= 3 ? 1000 : d * 100);
        }
        else
        {
            near = 0;
            for (k = 0; k < aiNbDeg[i]; k++)
            {
                j = aiNb[i][k];
                if (s->occ[j] == AI_NONE) near++;
            }
            sc = (d >= 3 ? 1000 : d * 100) + d * 10 + aiDeg[i] * 8 + near * 6 + AiRand(5);
        }
        if (sc > bestSc) { bestSc = sc; best = i; }
    }
    return best;
}

static int AiChooseMove(const AiState *s, int me, int level, int movesLeft, AiMove *m)
{
    int     n1, i, j, k, b, flags, topK, ties;
    int     topIdx[16];
    long    sc, tot, bestSc, resp;
    AiMove  m2;
    AiState st;

    m->f = m->t = m->n = 0;

    if (level <= 2)
    {
        /* greedy, threat aware, with the odd slip */
        n1 = AiGenMoves(s, me, aiMv1);
        for (i = 0; i < n1; i++)
            aiSc1[i] = AiExpEval(s, me, &aiMv1[i], AI_F_THREAT) * 4 + AiRand(4);
        for (k = 0; k < 3; k++)
        {
            b = -1;
            for (i = 0; i < n1; i++)
                if (b < 0 || aiSc1[i] > aiSc1[b]) b = i;
            if (b < 0) break;
            topIdx[k] = b;
            aiSc1[b] = -AI_WIN * 8;
        }
        if (k == 0) return 0;
        b = topIdx[0];
        if (k > 1 && AiRand(100) < AI_SLIP) b = topIdx[1 + AiRand(k - 1)];
        *m = aiMv1[b];
        return m->n > 0;
    }

    flags = AI_F_THREAT | AI_F_OPP | AI_F_FRONT;

    if (level == 3)
    {
        AiBestSingle(s, me, flags, aiMv1, m);
        return m->n > 0;
    }

    /* levels 4-5: rank first moves, then look at the follow-up */
    n1 = AiGenMoves(s, me, aiMv1);
    for (i = 0; i < n1; i++)
        aiSc1[i] = AiExpEval(s, me, &aiMv1[i], flags) * 4 + AiRand(4);

    topK = (movesLeft >= 2) ? 8 : 6;
    if (level >= 5) topK = aiL5K > 16 ? 16 : aiL5K;
    if (topK > n1) topK = n1;
    for (k = 0; k < topK; k++)
    {
        b = -1;
        for (i = 0; i < n1; i++)
        {
            for (j = 0; j < k; j++) if (topIdx[j] == i) break;
            if (j < k) continue;
            if (b < 0 || aiSc1[i] > aiSc1[b]) b = i;
        }
        topIdx[k] = b;
    }

    bestSc = -AI_WIN * 4;
    *m = aiMv1[topIdx[0]];

    for (k = 0; k < topK; k++)
    {
        const AiMove *mv = &aiMv1[topIdx[k]];
        ties = AiIsTie(s, me, mv) ? 2 : 1;
        tot = 0;
        for (b = 0; b < ties; b++)
        {
            st = *s;
            AiApply(&st, me, mv, b == 0);
            if (movesLeft >= 2)
            {
                sc = AiBestSingle(&st, me, flags, aiMv2, &m2);
                if (level >= 5)
                {
                    AiApply(&st, me, &m2, 1);
                    resp = AiResponse(&st, me, aiL5Flags);
                    sc = (sc * (4 - aiL5W) + resp * aiL5W) / 4;
                }
            }
            else
            {
                sc = AiEval(&st, me, flags);
                if (level >= 5)
                {
                    resp = AiResponse(&st, me, aiL5Flags);
                    sc = (sc * (4 - aiL5W) + resp * aiL5W) / 4;
                }
            }
            tot += sc;
        }
        tot = tot / ties;
        if (tot > bestSc) { bestSc = tot; *m = *mv; }
    }

    return m->n > 0;
}
