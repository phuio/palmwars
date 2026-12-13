/*
 * Renders the real game screen (Src/Palmwars.c drawing code) into a
 * 160x160 framebuffer for each screen depth and theme, to check contrast
 * without a device:  ./render out.ppm   (6 screens side by side)
 * Greyscale follows PalmOS: index 0 = white ... max = black.
 */
#include "stub/PalmOS.h"

int  stubDialogResult, stubDialogArmies;
unsigned char stubMaps[16384];
IndexedColorType stubFore, stubBack, stubText;
UInt32 stubDepths;

static int mode;                 /* 0 = 2bpp grey, 1 = 4bpp grey, 2 = 8bpp colour */
static unsigned char fb[160][160];
static unsigned char pal[256][3];
static int npal;

void StubText(const char *s) {}
void StubDelay(void) {}

static void Put(int x, int y, int c) { if (x >= 0 && x < 160 && y >= 0 && y < 160) fb[y][x] = c; }

void StubPixel(int x, int y) { Put(x, y, stubFore); }
void StubLine(int x0, int y0, int x1, int y1)
{
    int n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0), i;
    if (!n) n = 1;
    for (i = 0; i <= n; i++) Put(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, stubFore);
}
void StubRect(RectangleType *r, int corner, int erase)
{
    int x, y, c = erase ? 0 : stubFore;
    double cx = r->topLeft.x + (r->extent.x - 1) / 2.0, cy = r->topLeft.y + (r->extent.y - 1) / 2.0;
    double rr = r->extent.x / 2.0;
    for (y = r->topLeft.y; y < r->topLeft.y + r->extent.y; y++)
        for (x = r->topLeft.x; x < r->topLeft.x + r->extent.x; x++)
            if (!corner || (x - cx) * (x - cx) + (y - cy) * (y - cy) <= rr * rr + 0.5)
                Put(x, y, c);
}
/* crude glyphs: 5x11 cell in back colour with a 3x7 bar of text colour */
void StubChars(const char *s, int n, int x, int y)
{
    int i, a, b;
    for (i = 0; i < n; i++)
        for (b = 0; b < 11; b++)
            for (a = 0; a < 5; a++)
                Put(x + i * 5 + a, y + b, (s[i] != ' ' && a >= 1 && a <= 3 && b >= 2 && b <= 8) ? stubText : stubBack);
}
IndexedColorType StubRGB(RGBColorType *c)
{
    double lum = 0.3 * c->r + 0.59 * c->g + 0.11 * c->b;
    int i;
    if (mode == 0) return 3 - (int)(lum / 85 + 0.5);
    if (mode == 1) return 15 - (int)(lum / 17 + 0.5);
    for (i = 1; i < npal; i++)
        if (pal[i][0] == c->r && pal[i][1] == c->g && pal[i][2] == c->b) return i;
    pal[npal][0] = c->r; pal[npal][1] = c->g; pal[npal][2] = c->b;
    return npal++;
}
static void Rgb(int idx, unsigned char *o)
{
    int v;
    if (mode == 0) { v = 255 - idx * 85; o[0] = o[1] = o[2] = v; }
    else if (mode == 1) { v = 255 - idx * 17; o[0] = o[1] = o[2] = v; }
    else { o[0] = pal[idx][0]; o[1] = pal[idx][1]; o[2] = pal[idx][2]; }
}

#include "../Src/Palmwars.c"

static inline UInt16 FrmGetControlGroupSelection(FormPtr f, UInt8 g) { return g == 2 ? Armies0 + stubDialogArmies : 0; }

static void Setup(int depthMode, int theme)
{
    int i;
    AiState st; AiMove mv;

    mode = depthMode;
    npal = 1; pal[0][0] = pal[0][1] = pal[0][2] = 255;
    stubDepths = mode == 0 ? 0x03 : mode == 1 ? 0x0b : 0x8b;
    srand(7);
    PalmwarsInitialiseAppPrefs(&gd);
    THEME = theme;
    gd.numPlayers = 4; gd.withMabs = true; PALM_LEVEL = 3;
    for (i = 1; i <= 4; i++) PLAYER_TYPE(i) = 3;
    gd.currentSystem = 1;
    PalmwarsInitialise(); PalmwarsNewGameInitialise();
    PalmwarsSetScreenMode();
    PalmwarsSetupGameDrawParameters();
    PalmwarsDrawMap();
    gd.selectedStar = 255; gd.gameState = GAMESTATE_PLAYERINIT; gd.currentPlayer = 1; gd.gameOn = true;
    /* let the computer play a few turns */
    while (gd.gameState != GAMESTATE_FINISHED && gd.turn < 5) PalmwarsCpuStep();
    for (i = 0; i < gd.numStars; i++) if (gd.occupier[i] == 1) { gd.selectedStar = i; break; }
    for (i = 0; i < 4; i++) if (gd.turnOrder[i] == 1) gd.currentPlayer = i;
    memset(fb, 0, sizeof fb);
    PalmwarsDrawMap();
    PalmwarsTurnPrompt();
}

int main(int argc, char **argv)
{
    FILE *fp = fopen("../Rsc/palmwarsmaps.bin", "rb");
    static unsigned char img[160][6 * 164][3];
    int v, x, y, modes[6] = {0, 0, 1, 1, 2, 2}, themes[6] = {2, 1, 2, 1, 1, 2};
    fread(stubMaps, 1, sizeof stubMaps, fp); fclose(fp);
    memset(img, 128, sizeof img);
    for (v = 0; v < 6; v++)
    {
        Setup(modes[v], themes[v]);
        for (y = 0; y < 160; y++) for (x = 0; x < 160; x++) Rgb(fb[y][x], img[y][v * 164 + x]);
    }
    fp = fopen(argc > 1 ? argv[1] : "render.ppm", "wb");
    fprintf(fp, "P6 %d 160 255\n", 6 * 164);
    fwrite(img, 1, sizeof img, fp);
    fclose(fp);
    return 0;
}
