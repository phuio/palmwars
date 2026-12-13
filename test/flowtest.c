/*
 * Flow test: compiles the real Src/Palmwars.c against test/stub/PalmOS.h
 * and plays whole games through the game form's event handler (pen taps
 * + scripted "How many armies?" dialog). Counts the moves every side
 * makes per turn and reports any turn where someone gets more than two.
 *
 *   ./flowtest [games] [palm-level] [humans]
 */
#include "stub/PalmOS.h"

int  stubDialogResult, stubDialogArmies;
unsigned char stubMaps[16384];

static int palmMovesThisTurn, maxPalmMoves, badTurns, curTurn;
static long totalTurns;
static int verbose;

static int perTurn[256];
static int humanMoves[256][5], badHuman;
static int cpuTypes[5], noPalm;
#include "../Src/Palmwars.c"

void StubText(const char *s)
{
    if (!strncmp(s, "From ", 5) ||
        (!strncmp(s, "Palm move ", 10) && (strstr(s, ": sends") || strstr(s, ": holds"))))
        perTurn[gd.turn & 255]++;
    if (verbose > 1) printf("   [t%d p%d pm%d sm%d] %s\n", gd.turn, gd.currentPlayer, gd.playerMove, gd.subMove, s);
}
void StubDelay(void) {}
IndexedColorType stubFore, stubBack, stubText;
UInt32 stubDepths = 0x80;
void StubLine(int a, int b, int c, int d) {}
void StubPixel(int a, int b) {}
void StubRect(RectangleType *r, int c, int erase) {}
void StubChars(const char *s, int n, int x, int y) {}
IndexedColorType StubRGB(RGBColorType *c) { return 1; }

static inline UInt16 FrmGetControlGroupSelection(FormPtr f, UInt8 g)
{
    if (g == 2) return Armies0 + stubDialogArmies;
    return 0;
}

static void Tap(int star)
{
    EventType e;
    memset(&e, 0, sizeof e);
    e.eType = penDownEvent;
    e.screenX = md.mapXOff + sx[star] * md.mapXMult;
    e.screenY = md.mapYOff + sy[star] * md.mapYMult;
    PalmwarsGameFormHandleEvent(&e);
}

static void EndOfTurnCheck(void)
{
    int t;
    if (gd.gameState != GAMESTATE_FINISHED && gd.turn < 120) return;
    for (t = 1; t <= gd.turn && t < 256; t++)
    {
        if (perTurn[t] > 2)
        {
            badTurns++;
            if (verbose) printf("  turn %d: Palm made %d moves\n", t, perTurn[t]);
        }
        if (perTurn[t] > maxPalmMoves) maxPalmMoves = perTurn[t];
        totalTurns++;
    }
}

static int PlayOne(int map, int level, int humans)
{
    int p, i, guard = 0;
    AiState st;
    AiMove mv;

    PalmwarsInitialiseAppPrefs(&gd);
    gd.numPlayers = humans;
    gd.withMabs = !noPalm;
    PALM_LEVEL = level;
    gd.currentSystem = map;
    if (getenv("ARM")) START_ARMIES = atoi(getenv("ARM"));
    for (i = 1; i <= 4; i++) PLAYER_TYPE(i) = cpuTypes[i];
    PalmwarsInitialise();
    PalmwarsNewGameInitialise();
    PalmwarsSetupGameDrawParameters();
    PalmwarsDrawMap();
    if (gd.numStars < humans + 3) return 0;
    gd.selectedStar = 255;
    gd.gameState = GAMESTATE_PLAYERINIT;
    gd.currentPlayer = 1;
    gd.gameOn = true;
    memset(perTurn, 0, sizeof perTurn);
    memset(humanMoves, 0, sizeof humanMoves);

    while (gd.gameState == GAMESTATE_PLAYERINIT)
    {
        if (PalmwarsCpuToMove())
        {
            EventType e; memset(&e, 0, sizeof e); e.eType = nilEvent;
            gGameFormActive = true;
            PalmwarsGameFormHandleEvent(&e);
            continue;
        }
        for (i = 0; i < gd.numStars; i++) if (gd.occupier[i] == PLAYER_NONE) break;
        Tap(RandomNum(2) ? i : (UInt8)(gd.numStars - 1 - RandomNum(3)));
        if (++guard > 50) { printf("stuck in init\n"); exit(3); }
    }

    while (gd.gameState == GAMESTATE_TURN && gd.turn < 120)
    {
        p = gd.turnOrder[gd.currentPlayer];
        if (PalmwarsCpuToMove())
        {
            EventType e; memset(&e, 0, sizeof e); e.eType = nilEvent;
            if (++humanMoves[gd.turn & 255][p] > 2) { badHuman++; if (verbose) printf("  turn %d: cpu %d move %d\n", gd.turn, p, humanMoves[gd.turn & 255][p]); }
            gGameFormActive = true;
            PalmwarsGameFormHandleEvent(&e);
            EndOfTurnCheck();
            if (++guard > 5000) { printf("stuck cpu\n"); return 1; }
            continue;
        }
        MemMove(st.occ, gd.occupier, AI_MAXS);
        MemMove(st.arm, gd.armies, AI_MAXS);
        AiSetMap(gd.numStars, &cs[0][0], MAX_LINKS + 1);
        AiChooseMove(&st, p, 3, 3 - gd.playerMove, &mv);
        if (gd.subMove != 1) { printf("unexpected subMove %d: map %c turn %d player %d\n", gd.subMove, 'A' + map, gd.turn, p); return 1; }
        if (mv.n == 0)
        {
            /* pass: tap any own star, then a linked star, press Pass */
            for (i = 0; i < gd.numStars; i++) if (gd.occupier[i] == p) break;
            mv.f = i; mv.t = cs[i][0] - 'A';
            stubDialogResult = PassButton;
        }
        else
            stubDialogResult = MoveButton;
        stubDialogArmies = mv.n;
        if (++humanMoves[gd.turn & 255][p] > 2)
        {
            badHuman++;
            if (verbose) printf("  turn %d: player %d makes move %d\n", gd.turn, p, humanMoves[gd.turn & 255][p]);
        }
        Tap(mv.f);
        Tap(mv.t);
        EndOfTurnCheck();
        if (++guard > 5000) { printf("stuck: map %c turn %d cur %d pm %d sm %d state %d\n", 'A' + map, gd.turn, gd.currentPlayer, gd.playerMove, gd.subMove, gd.gameState); return 1; }
    }
    EndOfTurnCheck();
    return 1;
}

int main(int argc, char **argv)
{
    int games = argc > 1 ? atoi(argv[1]) : 5;
    int level = argc > 2 ? atoi(argv[2]) : 5;
    int humans = argc > 3 ? atoi(argv[3]) : 1;
    FILE *fp = fopen("../Rsc/palmwarsmaps.bin", "rb");
    int m, g, played = 0;

    verbose = getenv("V") ? atoi(getenv("V")) : 0;
    if (getenv("CPU")) sscanf(getenv("CPU"), "%d,%d,%d,%d", &cpuTypes[1], &cpuTypes[2], &cpuTypes[3], &cpuTypes[4]);
    if (getenv("NOPALM")) noPalm = 1;
    fread(stubMaps, 1, sizeof stubMaps, fp);
    fclose(fp);
    srand(99);
    for (m = 0; m < stubMaps[0]; m++)
        for (g = 0; g < games; g++)
        {
            if (verbose) printf("map %c game %d\n", 'A' + m, g);
            played += PlayOne(m, level, humans);
        }
    printf("level %d, %d human(s): %d games, %ld turns, max Palm moves/turn %d, Palm >2: %d, human >2: %d\n",
           level, humans, played, totalTurns, maxPalmMoves, badTurns, badHuman);
    return badTurns + badHuman != 0;
}
