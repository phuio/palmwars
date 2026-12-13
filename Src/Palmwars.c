/************************************************************************ 
 * File:     palmwars.c
 * Purpose:  Mabwars for the Palm
 * Author:   Richard Leggett
 * Language: C
 * History:  04-Jul-01: RML: Created
 *
 * (c)2001 Richard Leggett
 *
 * Still to do:
 *   - It hung when playing a one player vs Mabs game at one point
 *
 * Palmwars2 (2026): 12 extra sectors (O..Z), Palm levels 1-5 (level 1 =
 * the original Mabs logic, 2-5 in PalmwarsAI.c), own creator ID 'RML2'
 * so it installs next to the original Palmwars.
 ************************************************************************/

#include <PalmOS.h>
#include "PalmwarsRsc.h"
#include "palmwars.h"
#include "palmwarsmaps.h"


/************************************************************************ 
 *
 * Globals
 *
 ************************************************************************/

// General globals
IndexedColorType  playerColoursB[MAX_PLAYERS+2];
IndexedColorType  playerColoursF[MAX_PLAYERS+2];
IndexedColorType  littleStarColour;
IndexedColorType  littleStarColourB;
IndexedColorType  backgroundColour;
IndexedColorType  starOutlineColour;
IndexedColorType  playerRing[MAX_PLAYERS+2];     /* star ring colour         */
UInt8             playerRingW[MAX_PLAYERS+2];    /* ring width 1 or 2 pixels */
IndexedColorType  starTextColour;
IndexedColorType  starSelectedColour;
IndexedColorType  bottomBackgroundColour;
IndexedColorType  bottomTextColour;
IndexedColorType  joiningLinesColour;
UInt8             sx[MAX_STARS];
UInt8             sy[MAX_STARS];
char              cs[MAX_STARS][MAX_LINKS+1];
char              listItemsText[50][10];
UInt32            gOldDepth = 0;
Boolean           useColour = false;
PWGAMESTATE       gd;
PWMAPDRAW         md;


/************************************************************************ 
 *
 * Function prototypes
 *
 ************************************************************************/
static double squareroot(UInt8 n);
static Boolean PalmwarsStartFormHandleEvent(EventPtr event);
static Boolean PalmwarsGameFormHandleEvent(EventPtr event);
static Boolean PalmwarsSectorFormHandleEvent(EventPtr event);
static Boolean ApplicationHandleEvent(EventPtr event);
static void SystemListDraw(UInt16 itemNum, RectangleType *bounds, Char **itemsText);
static void PalmwarsSetStartFormUsable(FormPtr frm);
static UInt16 RandomNum(UInt16 n);
static UInt16 NonZeroRandomNum(UInt16 n);
static UInt8 MakeColourIndex(UInt8 r, UInt8 g, UInt8 b);
static void PalmwarsDrawStar(UInt8 star);
static Err StartApplication(void);
static void StopApplication(void);
static void EventLoop(void);
static void PalmwarsInitialise(void);
static void PalmwarsNewGameInitialise(void);
static void PalmwarsInitialiseBlackAndWhite(void);
static void PalmwarsInitialiseColour(void);
static void PalmwarsSetScreenMode(void);
static void PalmwarsDrawLine(UInt8 startStar, UInt8 endStar);
static void PalmwarsWriteStatusText(char *string, UInt8 x, UInt8 y);
static void PalmwarsWriteText(char *string, UInt8 x, UInt8 y, IndexedColorType foregroundColour, IndexedColorType backgroundColour, FontID font);
static void PalmwarsCentreText(char *string, UInt8 y, IndexedColorType foregroundColour, IndexedColorType backgroundColour, FontID font);
static void PalmwarsWriteInStar(UInt8 star, char* string);
static void PalmwarsDrawMap(void);
static void PalmwarsStartStarRequest(void);
static UInt8 PalmwarsReturnStarTap(UInt8 x, UInt8 y);
static void PalmwarsMarkStartStar(UInt8 star);
static void PalmwarsMabsInit(void);
static void PalmwarsStartTurn(void);
static void PalmwarsGameOverPrompt(void);
static void PalmwarsProcessTurn(UInt8 tappedStar);
static void PalmwarsTurnPrompt(void);
static void PalmwarsNextStage(void);
static void PalmwarsClearTextArea(void);
static void PalmwarsMabsTurn(void);
static void PalmwarsMabAttack(UInt8 me);
static void PalmwarsMabCombat(int f, int t, UInt8 me);
static UInt8 PalmwarsShowArmiesForm(UInt8 fromStar);
static void PalmwarsReinforce(UInt8 player);
static void PalmwarsCombat(UInt8 from, UInt8 to, UInt8 numArmies);
static void PalmwarsCheckForWinner(void);
static void PalmwarsSaveState(void);
static void PalmwarsLoadState(void);
static void PalmwarsInitialiseAppPrefs(PWGAMESTATE* state);
static void PalmwarsResetState(void);
static void PalmwarsSetupGameDrawParameters(void);
static void PalmwarsSetupPreviewDrawParameters(void);
static UInt8 PalmwarsPalmLevel(void);
static UInt16 RandomNum(UInt16 n);
#include "PalmwarsAI.h"
static void PalmwarsAiTurn(UInt8 level);
static void PalmwarsExecuteAiMove(UInt8 player, AiMove *mv);
static void PalmwarsPickStart(UInt8 star);
static UInt8 PalmwarsCpuLevel(UInt8 player);
static Boolean PalmwarsCpuToMove(void);
static void PalmwarsCpuStep(void);
static void PalmwarsDrawMapSystem(UInt8 system);
static void PalmwarsDrawSectorScreen(void);
static void PalmwarsChangeSector(Int16 delta);
static void PalmwarsSetupThumbDrawParameters(int x0);
static void PalmwarsSetPopup(FormPtr frm, UInt16 trigger, UInt16 list, Int16 sel);
static Int16 PalmwarsGetPopup(FormPtr frm, UInt16 list);
static Boolean PalmwarsReadStartForm(FormPtr frm);
static Boolean PalmwarsThemeMenu(UInt16 itemID, UInt16 formID);


/************************************************************************
 *
 * Computer opponent levels 2-5 (shared with the test harness)
 *
 ************************************************************************/
static unsigned int AiRand(unsigned int n)
{
    return RandomNum((UInt16)n);
}

#include "PalmwarsAI.c"

#define PALM_LEVEL     gd.reserved[0]      /* 0 (old prefs) = level 1             */
#define PLAYER_TYPE(p) gd.reserved[p]      /* players 1..4: 0 human, 1..5 CPU level */
#define START_ARMIES   gd.reserved[5]      /* players' start armies 1..9, 0 = 5     */
#define THEME          gd.reserved[6]      /* 0 auto, 1 dark, 2 light               */
#define THEME_DARK     1
#define THEME_LIGHT    2

static UInt8 PalmwarsTheme(void)
{
    if (THEME == THEME_DARK || THEME == THEME_LIGHT) return THEME;
    return useColour ? THEME_DARK : THEME_LIGHT;   // grey screens read better light
}

static UInt8 PalmwarsStartArmies(void)
{
    return (START_ARMIES >= 1 && START_ARMIES <= 9) ? START_ARMIES : 5;
}

#define THUMB_Y      114
#define THUMB_W      44
#define THUMB_H      24
#define THUMB_PREV_X 2
#define THUMB_NEXT_X 114

static Boolean gGameFormActive = false;

static const char *sectorNames[] =
{
    "Classic", "Classic", "Classic", "Classic", "Classic", "Classic", "Classic",
    "Classic", "Classic", "Classic", "Classic", "Classic", "Classic", "Classic",
    "Ring", "Twin Galaxies", "Grid", "Spiral", "Hub", "Archipelago",
    "River", "Honeycomb", "Duel", "Fortress", "Diamond", "Constellation"
};


/************************************************************************ 
 *
 * Square root code
 *
 ************************************************************************/

double root[82] = {0.000000, 1.000000, 1.414214, 1.732051, 2.000000,
                  2.236068, 2.449490, 2.645751, 2.828427, 3.000000,
                  3.162278, 3.316625, 3.464102, 3.605551, 3.741657,
                  3.872983, 4.000000, 4.123106, 4.242641, 4.358899,
                  4.472136, 4.582576, 4.690416, 4.795832, 4.898979,
                  5.000000, 5.099020, 5.196152, 5.291503, 5.385165,
                  5.477226, 5.567764, 5.656854, 5.744563, 5.830952,
                  5.916080, 6.000000, 6.082763, 6.164414, 6.244998,
                  6.324555, 6.403124, 6.480741, 6.557439, 6.633250,
                  6.708204, 6.782330, 6.855655, 6.928203, 7.000000,
                  7.071068, 7.141428, 7.211103, 7.280110, 7.348469,
                  7.416198, 7.483315, 7.549834, 7.615773, 7.681146,
                  7.745967, 7.810250, 7.874008, 7.937254, 8.000000,
                  8.062258, 8.124038, 8.185353, 8.246211, 8.306624,
                  8.366600, 8.426150, 8.485281, 8.544004, 8.602325,
                  8.660254, 8.717798, 8.774964, 8.831761, 8.888194,
                  8.944272, 9.000000};

double squareroot(UInt8 n)
{
    if (n > 81) n = 81;
    return root[n];
}


/************************************************************************ 
 *
 * FUNCTION:    PilotMain
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Err err = 0;        
    
    if (cmd == sysAppLaunchCmdNormalLaunch)
    {
        if ((err = StartApplication()) == 0)
        {
            EventLoop();
            
            StopApplication();
        }
    }
    else if (cmd == sysAppLaunchCmdSystemReset)
    {
        PalmwarsResetState();
    }

    return err;
}


/************************************************************************ 
 *
 * FUNCTION:    EventLoop
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
static void EventLoop(void)
{
    EventType event;
    UInt16    error;
    
    do
    {
        // Computer players move on nilEvents, so the UI stays alive
        EvtGetEvent(&event, (gGameFormActive && PalmwarsCpuToMove()) ?
                            (Int32)SysTicksPerSecond() / 2 : evtWaitForever);
        if (! SysHandleEvent(&event))
            if (! MenuHandleEvent(0, &event, &error))
                if (! ApplicationHandleEvent(&event))
                    FrmDispatchEvent(&event);
    }
    while (event.eType != appStopEvent);
}


/************************************************************************ 
 *
 * FUNCTION:    ApplicationHandleEvent
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
static Boolean ApplicationHandleEvent(EventPtr event)
{
    FormPtr frm;
    Int16   formId;
    Boolean handled = false;

    if (event->eType == frmLoadEvent)
    {
        // Load the form resource specified in the event then activate the form
        formId = event->data.frmLoad.formID;
        frm = FrmInitForm(formId);
        FrmSetActiveForm(frm);

        // Set the event handler for the form. The handler of the currently
        // active form is called by FrmDispatchEvent each time it receives an event
        switch (formId)
        {
            case PalmwarsStartForm:
                FrmSetEventHandler(frm, PalmwarsStartFormHandleEvent);
                break;
            case PalmwarsGameForm:
                FrmSetEventHandler(frm, PalmwarsGameFormHandleEvent);
                break;
            case PalmwarsSectorForm:
                FrmSetEventHandler(frm, PalmwarsSectorFormHandleEvent);
                break;
        }
        handled = true;
    }
    
    return handled;
}


/************************************************************************ 
 *
 * FUNCTION:    StartApplication
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
static Err StartApplication(void)
{
    SysRandom(TimGetTicks());

    PalmwarsLoadState();

    if (gd.gameOn)
        FrmGotoForm(PalmwarsGameForm);
    else
        FrmGotoForm(PalmwarsStartForm);
    
    return 0;
}


/************************************************************************
 *
 * FUNCTION:    StopApplication
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
static void StopApplication(void)
{
    // Save game state
    PalmwarsSaveState();

	// Restore the original screen depth
	if (gOldDepth)
	{
    	WinScreenMode(winScreenModeSet, NULL, NULL, &gOldDepth, NULL);
    	gOldDepth = 0;
    }
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsStartFormHandleEvent
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
static Boolean PalmwarsStartFormHandleEvent(EventPtr event)
{
    FormPtr      frm = FrmGetActiveForm();
    FormType    *form;
    ControlType *ctl;
    FieldPtr     fld;
    Boolean      handled = false;
    UInt16       objID;
    UInt8        i;

    switch (event->eType)
    {
        case menuEvent:     
            if (PalmwarsThemeMenu(event->data.menu.itemID, FrmGetActiveFormID()))
            {
                handled = true;
                break;
            }
            switch(event->data.menu.itemID)
            {
                case About:
                    form = FrmInitForm(PalmwarsAboutForm);
                    FrmDoDialog(form);
                    FrmDeleteForm(form);
                    handled = true;
                    break;
            }
            break;

        case ctlSelectEvent:
            switch(event->data.ctlSelect.controlID)
            {
                case NumPlayers1:
                case NumPlayers2:
                case NumPlayers3:
                case NumPlayers4:
                    objID = FrmGetObjectId(frm, FrmGetControlGroupSelection(frm, 1));
                    gd.numPlayers = objID - NumPlayers1 + 1;
                    PalmwarsSetStartFormUsable(frm);
                    break;
                    
                case BeginButton:
                    if (PalmwarsReadStartForm(frm))
                        FrmGotoForm(PalmwarsSectorForm);
                    handled = true;
                    break;
            }
            break;
    
        case frmOpenEvent:
            // Initialise
            PalmwarsInitialise();
            PalmwarsNewGameInitialise();

            // Set number of players
            ctl = FrmGetObjectPtr(frm, FrmGetObjectIndex(frm, NumPlayers1 + gd.numPlayers - 1));
            CtlSetValue(ctl, 1);
            
            // Player names and types (all four rows keep their values)
            for (i=1; i<=MAX_PLAYERS; i++)
            {
                fld = FrmGetObjectPtr(frm, FrmGetObjectIndex(frm, Player1Name + i - 1));
                FldInsert(fld, gd.playerNames[i], StrLen(gd.playerNames[i]));
                PalmwarsSetPopup(frm, Player1Type + i - 1, Player1TypeList + i - 1,
                                 PalmwarsCpuLevel(i));
            }

            // Palm opponent: Off or level 1-5; players' start armies 1-9
            PalmwarsSetPopup(frm, PalmTrigger, PalmList, gd.withMabs ? PalmwarsPalmLevel() : 0);
            PalmwarsSetPopup(frm, ArmiesTrigger, ArmiesList, PalmwarsStartArmies() - 1);

            PalmwarsSetStartFormUsable(frm);
            FrmDrawForm(frm);
            handled = true;
            break;
    }

    return(handled);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsReadStartForm
 *
 * DESCRIPTION: Store the start form settings in gd; false if not valid
 *
 ************************************************************************/
static Boolean PalmwarsReadStartForm(FormPtr frm)
{
    FieldPtr fld;
    Char    *string;
    Int16    level;
    UInt8    i;

    gd.numPlayers = FrmGetObjectId(frm, FrmGetControlGroupSelection(frm, 1)) - NumPlayers1 + 1;

    START_ARMIES = (UInt8)(PalmwarsGetPopup(frm, ArmiesList) + 1);

    level = PalmwarsGetPopup(frm, PalmList);
    gd.withMabs = (level > 0);
    if (level > 0) PALM_LEVEL = (UInt8)level;

    for (i = 1; i <= gd.numPlayers; i++)
    {
        PLAYER_TYPE(i) = (UInt8)PalmwarsGetPopup(frm, Player1TypeList + i - 1);

        fld = FrmGetObjectPtr(frm, FrmGetObjectIndex(frm, Player1Name + i - 1));
        string = FldGetTextPtr(fld);
        if (string && *string)
            StrCopy(gd.playerNames[i], string);
        else if (PLAYER_TYPE(i))
            StrPrintF(gd.playerNames[i], "CPU %d", i);
        else
        {
            FrmAlert(PlayerNamesAlert);
            return false;
        }
    }

    if ((gd.numPlayers == 1) && (!gd.withMabs))
    {
        FrmAlert(InsufficientPlayersAlert);
        return false;
    }
    return true;
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsSetPopup / PalmwarsGetPopup
 *
 ************************************************************************/
static void PalmwarsSetPopup(FormPtr frm, UInt16 trigger, UInt16 list, Int16 sel)
{
    void *lst = FrmGetObjectPtr(frm, FrmGetObjectIndex(frm, list));

    LstSetSelection(lst, sel);
    CtlSetLabel(FrmGetObjectPtr(frm, FrmGetObjectIndex(frm, trigger)),
                LstGetSelectionText(lst, sel));
}

static Int16 PalmwarsGetPopup(FormPtr frm, UInt16 list)
{
    Int16 sel = LstGetSelection(FrmGetObjectPtr(frm, FrmGetObjectIndex(frm, list)));

    return (sel < 0) ? 0 : sel;
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsGameFormHandleEvent
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
static Boolean PalmwarsGameFormHandleEvent(EventPtr event)
{
    FormType *form;
    Boolean   handled;
    UInt8     tappedStar;

    handled = false;

    switch (event->eType)
    {    
        case frmOpenEvent:
            PalmwarsSetScreenMode();
            FrmDrawForm(FrmGetActiveForm());
            PalmwarsSetupGameDrawParameters();
            PalmwarsDrawMap();
            if (gd.gameOn)
            {
                switch(gd.gameState)
                {
                    case GAMESTATE_FINISHED:
                        PalmwarsGameOverPrompt();
                        break;
                    case GAMESTATE_PLAYERINIT:
                        PalmwarsStartStarRequest();
                        break;
                    default:
                        PalmwarsTurnPrompt();
                        break;
                }
            }
            else
            {
                gd.gameState = GAMESTATE_PLAYERINIT;
                gd.currentPlayer = 1;
                PalmwarsStartStarRequest();
                gd.gameOn = true;
            }
            gGameFormActive = true;

            handled = true;
            break;

        case frmCloseEvent:
            gGameFormActive = false;
            break;

        case nilEvent:
            // Computer-controlled players: one move per wake-up
            if (gGameFormActive && PalmwarsCpuToMove())
            {
                PalmwarsCpuStep();
                handled = true;
            }
            break;
        
        case menuEvent:     
            if (PalmwarsThemeMenu(event->data.menu.itemID, FrmGetActiveFormID()))
            {
                handled = true;
                break;
            }
            switch(event->data.menu.itemID)
            {
                case NewGame:
                    FrmGotoForm(PalmwarsStartForm);
                    handled = true;
                    break;
                case About:
                    form = FrmInitForm(PalmwarsAboutForm);
                    FrmDoDialog(form);
                    FrmDeleteForm(form);
                    handled = true;
                    break;
            }
            break;
        
        case penDownEvent:
            // Taps are ignored while a computer player is on the move
            if (PalmwarsCpuToMove())
            {
                handled = true;
                break;
            }

            tappedStar = PalmwarsReturnStarTap(event->screenX, event->screenY);
            if (tappedStar > 0)
            {
                tappedStar--;

                // We have a small pen tap state machine
                switch(gd.gameState)
                {
                    case GAMESTATE_PLAYERINIT:
                        PalmwarsPickStart(tappedStar);
                        break;

                    case GAMESTATE_TURN:
                        PalmwarsProcessTurn(tappedStar);
                        break;
                }
                handled = true;
            }
            break;
    }

    return(handled);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsPickStart
 *
 * DESCRIPTION: Current player (human tap or computer) takes a start star
 *
 ************************************************************************/
static void PalmwarsPickStart(UInt8 star)
{
    if (star >= gd.numStars || gd.occupier[star] != PLAYER_NONE)
        return;

    PalmwarsMarkStartStar(star);
    gd.currentPlayer++;
    if (gd.currentPlayer <= gd.numPlayers)
    {
        PalmwarsStartStarRequest();
    }
    else
    {
        if (gd.withMabs) PalmwarsMabsInit();
        // state first: the Palm may already win in its first turn
        gd.gameState = GAMESTATE_TURN;
        PalmwarsStartTurn();
    }
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsSectorFormHandleEvent
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
static Boolean PalmwarsSectorFormHandleEvent(EventPtr event)
{
    FormType*    form;
    Boolean      handled = false;
    RectangleType r;
    WChar        chr;

    switch (event->eType)
    {    
        case frmOpenEvent:
            PalmwarsSetScreenMode();
            FrmDrawForm(FrmGetActiveForm());
            PalmwarsDrawSectorScreen();
            handled = true;
            break;
            
        case menuEvent:     
            if (PalmwarsThemeMenu(event->data.menu.itemID, FrmGetActiveFormID()))
            {
                handled = true;
                break;
            }
            switch(event->data.menu.itemID)
            {
                case About:
                    form = FrmInitForm(PalmwarsAboutForm);
                    FrmDoDialog(form);
                    FrmDeleteForm(form);
                    handled = true;
                    break;
            }
            break;
            
        case ctlSelectEvent:
            switch(event->data.ctlSelect.controlID)
            {
                case BeginButton:
                    FrmGotoForm(PalmwarsGameForm);
                    handled = true;                                   
                    break;
                case BackButton:
                    FrmGotoForm(PalmwarsStartForm);
                    handled = true;
                    break;
                case LeftArrowButton:
                    PalmwarsChangeSector(-1);
                    handled = true;
                    break;
                case RightArrowButton:
                    PalmwarsChangeSector(1);
                    handled = true;                  
                    break;
            }
            break;

        case penDownEvent:
            // Tap a neighbour thumbnail to move to it
            RctSetRectangle(&r, THUMB_PREV_X, THUMB_Y, THUMB_W, THUMB_H);
            if (RctPtInRectangle(event->screenX, event->screenY, &r))
            {
                PalmwarsChangeSector(-1);
                handled = true;
            }
            RctSetRectangle(&r, THUMB_NEXT_X, THUMB_Y, THUMB_W, THUMB_H);
            if (RctPtInRectangle(event->screenX, event->screenY, &r))
            {
                PalmwarsChangeSector(1);
                handled = true;
            }
            break;

        case keyDownEvent:
            // Scroll buttons, Treo/Tungsten 5-way left/right
            chr = event->data.keyDown.chr;
            if (chr == 0x000B || chr == 0x001C || chr == 0x0134)        // page up, left
            {
                PalmwarsChangeSector(-1);
                handled = true;
            }
            else if (chr == 0x000C || chr == 0x001D || chr == 0x0135)   // page down, right
            {
                PalmwarsChangeSector(1);
                handled = true;
            }
            break;
    }
        
    return(handled);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsChangeSector / PalmwarsDrawSectorScreen
 *
 * DESCRIPTION: Sector chooser: big preview of the current sector, its
 *              name, "n/total" and thumbnails of the previous and next.
 *
 ************************************************************************/
static void PalmwarsChangeSector(Int16 delta)
{
    Int16 n = gd.numSystems;

    gd.currentSystem = (UInt8)((gd.currentSystem + n + delta) % n);
    PalmwarsDrawSectorScreen();
}

static void PalmwarsDrawSectorScreen(void)
{
    UInt8            cur  = gd.currentSystem;
    UInt8            prev = cur ? cur - 1 : gd.numSystems - 1;
    UInt8            next = (cur + 1) % gd.numSystems;
    IndexedColorType fg = UIColorGetTableEntryIndex(UIObjectForeground);
    IndexedColorType bg = UIColorGetTableEntryIndex(UIFormFill);
    RectangleType    r;
    char             string[40];

    PalmwarsSetupThumbDrawParameters(THUMB_PREV_X);
    PalmwarsDrawMapSystem(prev);
    PalmwarsSetupThumbDrawParameters(THUMB_NEXT_X);
    PalmwarsDrawMapSystem(next);
    PalmwarsSetupPreviewDrawParameters();
    PalmwarsDrawMapSystem(cur);              // last: leaves 'cur' loaded

    RctSetRectangle(&r, 0, 86, 160, 26);
    WinEraseRectangle(&r, 0);
    RctSetRectangle(&r, 60, THUMB_Y, 40, THUMB_H + 2);
    WinEraseRectangle(&r, 0);

    StrPrintF(string, "Sector %c", 'A' + cur);
    PalmwarsCentreText(string, 87, fg, bg, boldFont);
    PalmwarsCentreText((char *)(cur < sizeof(sectorNames) / sizeof(sectorNames[0]) ?
                                sectorNames[cur] : ""), 99, fg, bg, stdFont);
    StrPrintF(string, "%d/%d", cur + 1, gd.numSystems);
    PalmwarsCentreText(string, THUMB_Y + 1, fg, bg, boldFont);
    StrPrintF(string, "%d stars", gd.numStars);
    PalmwarsCentreText(string, THUMB_Y + 13, fg, bg, stdFont);
}


/************************************************************************
 *
 * FUNCTION:    SystemListDraw
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
static void SystemListDraw(UInt16 itemNum, RectangleType *bounds, Char **itemsText)
{
    WinDrawChars(listItemsText[itemNum], StrLen(listItemsText[itemNum]),
                 bounds->topLeft.x, bounds->topLeft.y);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsSetStartFormUsable
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsSetStartFormUsable(FormPtr frm)
{
    UInt16 i;
    UInt16 obj[3];
    UInt16 k;

    for (i=1; i<=MAX_PLAYERS; i++)
    {
        obj[0] = Player1Name + i - 1;
        obj[1] = Player1Label + i - 1;
        obj[2] = Player1Type + i - 1;
        for (k = 0; k < 3; k++)
        {
            if (i <= gd.numPlayers) FrmShowObject(frm, FrmGetObjectIndex(frm, obj[k]));
            else                    FrmHideObject(frm, FrmGetObjectIndex(frm, obj[k]));
        }
    }
}


/************************************************************************
 *
 * FUNCTION:    RandomNum
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
UInt16 RandomNum(UInt16 n)
{
    if (n <= 0) return 0;

    return (SysRandom(0) % n);
}


/************************************************************************
 *
 * FUNCTION:    NonZeroRandomNum
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
UInt16 NonZeroRandomNum(UInt16 n)
{
    UInt16 r;

    if (n <= 0) return 0;

    r = RandomNum(n) + 1;

    return r;
}


/************************************************************************
 *
 * FUNCTION:    MakeColourIndex
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
UInt8 MakeColourIndex(UInt8 r, UInt8 g, UInt8 b)
{
    RGBColorType rgb;

    rgb.r = r;
    rgb.g = g;
    rgb.b = b;

    return WinRGBToIndex(&rgb);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsInitialise
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsInitialise(void)
{
    PWMAPHEADER *mapHeader;
    MemHandle    resourceHandle;
    UInt8        i;

    // Locate map data
    resourceHandle = DmGetResource('maps', MapData);
    mapHeader = (PWMAPHEADER*)MemHandleLock(resourceHandle);
    gd.numSystems = mapHeader->numSystems;
    MemHandleUnlock(resourceHandle);
    DmReleaseResource(resourceHandle);

    // Make sector menu items
    for (i=0; i<26; i++)
        StrPrintF(listItemsText[i], "%c", 65 + i);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsNewGameInitialise
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsNewGameInitialise(void)
{
    UInt8 i;

    for (i=0; i<MAX_STARS; i++)
    {
        gd.armies[i] = 0;
        gd.occupier[i] = PLAYER_NONE;
    }

    gd.gameOn = false;
    gd.turn = 1;
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsInitialiseBlackAndWhite
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsInitialiseBlackAndWhite(void)
{
    // Greyscale (16 or 4 shades), mapped with WinRGBToIndex in the current
    // screen mode. Grey LCDs show mid greys darker than nominal, so player 1
    // (the usual human vs the Palm) is hollow on light and light grey on
    // dark. With four shades the sides are told apart by fill AND ring.
    //     index 0 = Palm, 1-4 = players, 5 = empty star
    //                           Palm   P1   P2   P3   P4  empty
    static const UInt8 lFill[6] = {  0, 255,  85, 170, 170, 255 };
    static const UInt8 lText[6] = {255,   0, 255,   0,   0,   0 };
    static const UInt8 lRing[6] = {  0,   0,   0,   0,   0, 170 };
    static const UInt8 lRingW[6]= {  1,   1,   1,   1,   2,   1 };
    static const UInt8 dFill[6] = {  0, 255, 170, 170,  85,  85 };
    static const UInt8 dText[6] = {255,   0,   0,   0, 255,   0 };
    static const UInt8 dRing[6] = {255, 255, 255, 255, 255, 255 };
    static const UInt8 dRingW[6]= {  2,   1,   1,   2,   2,   1 };
    Boolean      dark = (PalmwarsTheme() == THEME_DARK);
    const UInt8 *fill = dark ? dFill : lFill;
    const UInt8 *text = dark ? dText : lText;
    const UInt8 *ring = dark ? dRing : lRing;
    const UInt8 *rw   = dark ? dRingW : lRingW;
    UInt8        ink  = dark ? 255 : 0;
    UInt8        back = dark ? 0 : 255;
    UInt8        i;

    for (i = 0; i < MAX_PLAYERS + 2; i++)
    {
        playerColoursB[i] = MakeColourIndex(fill[i], fill[i], fill[i]);
        playerColoursF[i] = MakeColourIndex(text[i], text[i], text[i]);
        playerRing[i]     = MakeColourIndex(ring[i], ring[i], ring[i]);
        playerRingW[i]    = rw[i];
    }

    backgroundColour   = MakeColourIndex(back, back, back);
    littleStarColour   = dark ? MakeColourIndex(255, 255, 255) : MakeColourIndex(85, 85, 85);
    littleStarColourB  = MakeColourIndex(170, 170, 170);
    starOutlineColour  = MakeColourIndex(ink, ink, ink);
    joiningLinesColour = dark ? MakeColourIndex(255, 255, 255)   // like the star rings
                              : MakeColourIndex(170, 170, 170);
    starTextColour     = MakeColourIndex(ink, ink, ink);
    starSelectedColour = MakeColourIndex(ink, ink, ink);
    bottomTextColour   = MakeColourIndex(ink, ink, ink);
    bottomBackgroundColour = backgroundColour;
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsInitialiseColour
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsInitialiseColour(void)
{
    // Colour screens. Dark = the original Palmwars look.
    //     0 = Palm, 1-4 = players, 5 = empty star
    Boolean dark = (PalmwarsTheme() == THEME_DARK);
    UInt8   i;

    playerColoursB[0] = MakeColourIndex(255, 0, 255);
    playerColoursB[1] = MakeColourIndex(255, 0, 0);
    playerColoursB[2] = MakeColourIndex(0, 255, 0);
    playerColoursB[3] = MakeColourIndex(255, 255, 0);
    playerColoursB[4] = MakeColourIndex(0, 255, 255);
    if (!dark)
    {
        // pure green/yellow/cyan vanish on white: use deeper shades
        playerColoursB[2] = MakeColourIndex(0, 170, 0);
        playerColoursB[3] = MakeColourIndex(230, 170, 0);
        playerColoursB[4] = MakeColourIndex(0, 150, 220);
    }
    playerColoursB[5] = dark ? MakeColourIndex(180, 180, 180) : MakeColourIndex(225, 225, 225);

    for (i = 0; i < MAX_PLAYERS + 2; i++)
    {
        playerColoursF[i] = MakeColourIndex(0, 0, 0);
        playerRing[i]     = dark ? playerColoursB[i] : MakeColourIndex(60, 60, 60);
        playerRingW[i]    = 1;
    }

    if (dark)
    {
        littleStarColour   = MakeColourIndex(255, 255, 255);
        littleStarColourB  = MakeColourIndex(128, 128, 128);
        backgroundColour   = MakeColourIndex(0, 0, 0);
        starOutlineColour  = MakeColourIndex(180, 180, 180);
        joiningLinesColour = MakeColourIndex(200, 200, 200);
        starSelectedColour = MakeColourIndex(255, 255, 255);
        bottomTextColour   = MakeColourIndex(255, 255, 255);
    }
    else
    {
        littleStarColour   = MakeColourIndex(120, 120, 160);
        littleStarColourB  = MakeColourIndex(210, 210, 230);
        backgroundColour   = MakeColourIndex(255, 255, 255);
        starOutlineColour  = MakeColourIndex(60, 60, 60);
        joiningLinesColour = MakeColourIndex(120, 120, 120);
        starSelectedColour = MakeColourIndex(0, 0, 0);
        bottomTextColour   = MakeColourIndex(0, 0, 0);
    }
    starTextColour = MakeColourIndex(0, 0, 0);
    bottomBackgroundColour = backgroundColour;
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsSetScreenMode
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsSetScreenMode(void)
{
    UInt32 gSupportedDepths;
    UInt32 depth = 4;

    // Store current screen mode, to restore on exit
    if (gOldDepth == 0)
    	WinScreenMode(winScreenModeGet, NULL, NULL, &gOldDepth, NULL);

    // Get support colour depths
    WinScreenMode(winScreenModeGetSupportedDepths, NULL, NULL, &gSupportedDepths, NULL);
    
    // Choose the depth first: WinRGBToIndex must map into the final palette
    if (gSupportedDepths & 0x80) // 8bpp colour
    {
        useColour = true;
        depth = 8;
        WinScreenMode(winScreenModeSet, NULL, NULL, &depth, NULL);
        PalmwarsInitialiseColour();
    }
    else if (gSupportedDepths & 0x08) // 4bpp greyscale (16 shades)
    {
        useColour = false;
        depth = 4;
        WinScreenMode(winScreenModeSet, NULL, NULL, &depth, NULL);
        PalmwarsInitialiseBlackAndWhite();
    }
    else if (gSupportedDepths & 0x02) // 2bpp greyscale (4 shades)
    {
        useColour = false;
        depth = 2;
        WinScreenMode(winScreenModeSet, NULL, NULL, &depth, NULL);
        PalmwarsInitialiseBlackAndWhite();
    }
    else
    {
        useColour = false;
        PalmwarsInitialiseBlackAndWhite();
    }
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsDrawLine
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsDrawLine(UInt8 startStar, UInt8 endStar)
{
    WinDrawLine(md.mapXOff + (sx[startStar] * md.mapXMult), md.mapYOff + (sy[startStar] * md.mapXMult),
                md.mapXOff + (sx[endStar] * md.mapYMult), md.mapYOff + (sy[endStar] * md.mapYMult));
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsWriteStatusText
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsWriteStatusText(char *string, UInt8 x, UInt8 y)
{
    FontID           oldFont;
    IndexedColorType oldForeColour;
    IndexedColorType oldBackColour;

    // Select pen, remembering current one
    oldFont= FntSetFont(stdFont);
    oldBackColour = WinSetBackColor(bottomBackgroundColour);
    oldForeColour = WinSetTextColor(bottomTextColour);

    WinDrawChars(string, StrLen(string), x, y);
 
    // Set pen back to what it was before we started
    WinSetTextColor(oldForeColour);
    WinSetBackColor(oldBackColour);
    FntSetFont(oldFont);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsWriteText
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsWriteText(char *string, UInt8 x, UInt8 y,
                       IndexedColorType foregroundColour, 
                       IndexedColorType backgroundColour,
                       FontID font)
{
    FontID           oldFont;
    IndexedColorType oldForeColour;
    IndexedColorType oldBackColour;

    // Select pen, remembering current one
    oldFont= FntSetFont(font);
    oldBackColour = WinSetBackColor(backgroundColour);
    oldForeColour = WinSetTextColor(foregroundColour);

    WinDrawChars(string, StrLen(string), x, y);

    // Set pen back to what it was before we started
    WinSetTextColor(oldForeColour);
    WinSetBackColor(oldBackColour);
    FntSetFont(oldFont);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsWriteText
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsCentreText(char *string, UInt8 y,
                       IndexedColorType foregroundColour, 
                       IndexedColorType backgroundColour,
                       FontID font)
{
    FontID           oldFont;
    IndexedColorType oldForeColour;
    IndexedColorType oldBackColour;
    UInt8            x;

    // Select pen, remembering current one
    oldFont= FntSetFont(font);
    oldBackColour = WinSetBackColor(backgroundColour);
    oldForeColour = WinSetTextColor(foregroundColour);

    x = (160 - FntLineWidth(string, StrLen(string))) / 2;
    WinDrawChars(string, StrLen(string), x, y);

    // Set pen back to what it was before we started
    WinSetTextColor(oldForeColour);
    WinSetBackColor(oldBackColour);
    FntSetFont(oldFont);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsDrawStar
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
static void PalmwarsDisc(Int16 x, Int16 y, Int16 d, IndexedColorType colour)
{
    RectangleType rect;

    if (d < 1) return;
    WinSetForeColor(colour);
    rect.topLeft.x = x - (d/2);
    rect.topLeft.y = y - (d/2);
    rect.extent.x = d;
    rect.extent.y = d;
    WinDrawRectangle(&rect, d/2);
}

void PalmwarsDrawStar(UInt8 star)
{
    IndexedColorType oldColour;
    Int16            d = md.starRadius;         // diameter in pixels
    Int16            x = md.mapXOff + (sx[star] * md.mapXMult);
    Int16            y = md.mapYOff + (sy[star] * md.mapYMult);
    UInt8            o = gd.occupier[star];
    char             string[8];

#ifdef DEBUG
    printf("%c. %d (%d)\n", star+64, gd.occupier[star], gd.armies[star]);
#else
    if (o > MAX_PLAYERS + 1) o = PLAYER_NONE;
    oldColour = WinSetForeColor(starOutlineColour);

    if (d < 8)
    {
        // thumbnails: a dot; empty stars on a same-colour background use the ring colour
        PalmwarsDisc(x, y, d, (playerColoursB[o] == backgroundColour) ? playerRing[o] : playerColoursB[o]);
    }
    else
    {
        // Selected: outer ring, background gap, then the (smaller) star
        if (gd.selectedStar == star)
        {
            PalmwarsDisc(x, y, d, starSelectedColour);
            PalmwarsDisc(x, y, d - 2, backgroundColour);
            d -= 4;
        }
        PalmwarsDisc(x, y, d, playerRing[o]);
        PalmwarsDisc(x, y, d - 2 * playerRingW[o], playerColoursB[o]);
    }

    WinSetForeColor(oldColour);

    // If the star has armies in it, label it
    if (gd.armies[star] > 0)
    {
        oldColour = WinSetTextColor(playerColoursF[o]);
        StrPrintF(string, "%d", gd.armies[star]);
        PalmwarsWriteInStar(star, string);
        WinSetTextColor(oldColour);
    }
#endif
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsWriteInStar
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsWriteInStar(UInt8 star, char* string)
{
    FontID           oldFont;
    IndexedColorType oldBackColour;
    IndexedColorType oldForeColour;

    oldFont= FntSetFont(stdFont);

    oldBackColour = WinSetBackColor(playerColoursB[gd.occupier[star]]);
    oldForeColour = WinSetForeColor(starTextColour);

    WinDrawChars(string,
                 1,
                 md.mapXOff + (sx[star] * md.mapXMult) - 2,
                 md.mapYOff + (sy[star] * md.mapYMult) - (md.starRadius/2) + 1);

    FntSetFont(oldFont);
    WinSetBackColor(oldBackColour);
    WinSetForeColor(oldForeColour);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsDrawMap
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsDrawMap(void)
{
    PalmwarsDrawMapSystem(gd.currentSystem);
}

void PalmwarsDrawMapSystem(UInt8 system)
{
    PWMAPHEADER      *mapHeader;
    PWSYSTEMDATA     *mapData;
    MemHandle         resourceHandle;
    IndexedColorType  oldColour;
    RectangleType     rect;
    UInt8             star;
    UInt8             connection;
    UInt8             x;
    UInt8             y;
    UInt8             i;

    // Locate map data
    resourceHandle = DmGetResource('maps', MapData);
    mapHeader = (PWMAPHEADER*)MemHandleLock(resourceHandle);

    // Locate specified map
    mapData = (PWSYSTEMDATA*)( (char*)mapHeader + sizeof(PWMAPHEADER) );
    for (i=0; i<system; i++)
    {
        mapData = (PWSYSTEMDATA*) ( (char*)mapData +
                                    sizeof(PWSYSTEMDATA) +
                                    ((mapData->numStars - 1) * sizeof(PWSTARPOS)) );
    }

    // Copy data to local array
    gd.numStars = mapData->numStars;
    for (i=0; i<gd.numStars; i++)
    {
        sx[i] = mapData->s[i].x;
        sy[i] = mapData->s[i].y;
        StrCopy(cs[i], mapData->s[i].linkedStars);
    }

    // Release data
    MemHandleUnlock(resourceHandle);
    DmReleaseResource(resourceHandle);

    // Centre the sector: the grid is 1..37 x 1..18 but not every map
    // uses all of it (e.g. sector C starts at x = 2)
    {
        UInt8 minX = 255, maxX = 0, minY = 255, maxY = 0;

        for (i=0; i<gd.numStars; i++)
        {
            if (sx[i] < minX) minX = sx[i];
            if (sx[i] > maxX) maxX = sx[i];
            if (sy[i] < minY) minY = sy[i];
            if (sy[i] > maxY) maxY = sy[i];
        }
        md.mapXOff = md.mapXBase + ((38 - (Int16)minX - (Int16)maxX) * md.mapXMult) / 2;
        md.mapYOff = md.mapYBase + ((19 - (Int16)minY - (Int16)maxY) * md.mapYMult) / 2;
    }

    // Select black pen, remembering current one
    oldColour = WinSetForeColor(backgroundColour);    

    // Blank screen
    rect.topLeft.x = md.backXOff;
    rect.topLeft.y = md.backYOff;
    rect.extent.x = md.mapXSize;
    rect.extent.y = md.mapYSize;
    WinDrawRectangle(&rect, 0);

    for (star = 0; star < md.numStars; star++)
    {
        x = RandomNum(md.starXSize) + 1 + md.mapXOff;
        y = RandomNum(md.starYSize) + 1 + md.mapYOff;
        WinSetForeColor(littleStarColour);
        WinDrawPixel(x, y);
        WinSetForeColor(littleStarColourB);
        WinDrawPixel(x - 1, y);
        WinDrawPixel(x + 1, y);
        WinDrawPixel(x, y - 1);
        WinDrawPixel(x, y + 1);
    }

    WinSetForeColor(joiningLinesColour);

    for (star = 0; star < gd.numStars; star++)
    {
        connection = 0;

        while (cs[star][connection] != 0)
        {
            PalmwarsDrawLine(star, (UInt8)(cs[star][connection++] - 'A'));
        }
    }

    for (star = 0; star<gd.numStars; star++)
        PalmwarsDrawStar(star);

    // Set pen back to what it was before we started
    WinSetForeColor(oldColour);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsStartStarRequest
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsStartStarRequest(void)
{
    char string[256];

    PalmwarsClearTextArea();

    StrPrintF(string," %s ", gd.playerNames[gd.currentPlayer]);

    PalmwarsCentreText(string, //gd.playerNames[gd.currentPlayer],
                       md.textYOff,
                       playerColoursF[gd.currentPlayer],
                       playerColoursB[gd.currentPlayer],
                       stdFont);    
    
    if (PalmwarsCpuLevel(gd.currentPlayer))
        StrPrintF(string, "(computer) is choosing a star");
    else
        StrPrintF(string, "which start star do you want?");
    PalmwarsCentreText(string,
                       md.textYOff + 12,
                       bottomTextColour,
                       bottomBackgroundColour,
                       stdFont);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsReturnStarTap
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
UInt8 PalmwarsReturnStarTap(UInt8 x, UInt8 y)
{
    RectangleType rect;
    UInt8         tappedStar = 0;
    UInt8         star;

    for (star=0; star<gd.numStars; star++)
    {
        rect.topLeft.x = md.mapXOff + (sx[star] * md.mapXMult) - (md.starRadius / 2);
        rect.topLeft.y = md.mapYOff + (sy[star] * md.mapYMult) - (md.starRadius / 2);
        rect.extent.x = md.starRadius;
        rect.extent.y = md.starRadius;

        //WinDrawGrayRectangleFrame(simpleFrame, &rect);

        if (RctPtInRectangle(x, y, &rect))
        {
            tappedStar = star+1;
            break;
        }
    }

    return tappedStar;
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsMarkStartStar
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsMarkStartStar(UInt8 star)
{
    char string[4];

    gd.occupier[star] = gd.currentPlayer;
    gd.armies[star] = PalmwarsStartArmies();

    StrPrintF(string, "%d", gd.armies[star]);
    PalmwarsDrawStar(star);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsMabsInit
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsMabsInit(void)
{
    UInt8   mabsStar;
    AiState st;
    UInt8   level = PalmwarsPalmLevel();

    if (level >= 2)
    {
        MemMove(st.occ, gd.occupier, AI_MAXS);
        MemMove(st.arm, gd.armies, AI_MAXS);
        AiSetMap(gd.numStars, &cs[0][0], MAX_LINKS + 1);
        mabsStar = (UInt8)AiChooseStart(&st, PLAYER_MABS, level);
    }
    else
    do
    {
        mabsStar = RandomNum(gd.numStars);
    }
    while (gd.occupier[mabsStar] != PLAYER_NONE);

    gd.occupier[mabsStar] = PLAYER_MABS;
    gd.armies[mabsStar] = 9;
    PalmwarsDrawStar(mabsStar);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsStartTurn
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsStartTurn(void)
{
    UInt8 player;
    UInt8 i;

    player = RandomNum(gd.numPlayers) + 1;
    
    for (i = 0; i<gd.numPlayers; i++)
    {
        gd.turnOrder[i] = player++;
        if (player > gd.numPlayers) player = 1;
    }

    PalmwarsMabsTurn();

    gd.currentPlayer = 0;
    gd.playerMove = 1;
    gd.subMove = 1;
    if (gd.gameState == GAMESTATE_FINISHED) return;   // Palm won: keep the game over text

    // A player knocked out by the Palm just now must not get the turn
    if (gd.starsOccupied[gd.turnOrder[gd.currentPlayer]] == 0)
    {
        PalmwarsNextStage();
        if (gd.gameState == GAMESTATE_FINISHED) return;
    }

    PalmwarsTurnPrompt();
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsTurnPrompt
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsTurnPrompt(void)
{
    char string[256];

    PalmwarsClearTextArea();

    StrPrintF(string, "Turn %d  ", gd.turn);
    PalmwarsCentreText(string,
                       2,
                       bottomTextColour,
                       bottomBackgroundColour,
                       boldFont);

    StrPrintF(string, "Your move");
    PalmwarsCentreText(string,
                       md.textYOff,
                       bottomTextColour,
                       bottomBackgroundColour,
                       stdFont);

    StrPrintF(string, " %s ", gd.playerNames[gd.turnOrder[gd.currentPlayer]]);
    PalmwarsCentreText(string,
                       md.textYOff + 12,
                       playerColoursF[gd.turnOrder[gd.currentPlayer]],
                       playerColoursB[gd.turnOrder[gd.currentPlayer]],
                       stdFont);

    if (PalmwarsCpuLevel(gd.turnOrder[gd.currentPlayer]))
        StrPrintF(string, "Computer move %d/2...", gd.playerMove);
    else if (gd.subMove == 1)
        StrPrintF(string, "Select star to move from...");
    else
        StrPrintF(string, "Select star to move to...");

    PalmwarsCentreText(string,
                       md.textYOff + 24,
                       bottomTextColour,
                       bottomBackgroundColour,
                       stdFont);
}


/************************************************************************
 * 
 * FUNCTION:    PalmwarsGameOverPrompt
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsGameOverPrompt(void)
{
    char string[256];
    
    PalmwarsClearTextArea();
    StrPrintF(string, "Game over - %s wins!", gd.playerNames[gd.winningPlayer]);
    PalmwarsWriteStatusText(string, 4, md.textYOff);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsProcessTurn
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsProcessTurn(UInt8 tappedStar)
{
    static  UInt8 fromStar = 0;
    static  UInt8 toStar = 0;
    static  UInt8 numArmies = 1;
    Boolean skipNextStage = false;

    // This function is called when a tap event has happened.    
    // If we're getting the from star, then assuming it is one of
    // the current player's stars, record it as the from star.     
    if (gd.subMove == 1)
    {
        if (gd.occupier[tappedStar] != gd.turnOrder[gd.currentPlayer])
            return;
        else
        {
            fromStar = tappedStar;
            gd.selectedStar = tappedStar;
            PalmwarsDrawStar(fromStar);
            gd.selectedStar = 255;
        }
    }
   
    // Otherwise, we've just been given a 'to' star. Assuming this
    // is okay, we pop up the dialog box asking how many armies to
    // move.                                                      
    else if (gd.subMove == 2)
    {
        // Check if tapped star is linked to from star
        if (!StrChr(cs[fromStar], (char)(tappedStar + 'A')))
            return;

        numArmies = PalmwarsShowArmiesForm(fromStar);

        if (numArmies == 255)
        {
            PalmwarsDrawStar(fromStar);
            gd.subMove = 1;
            skipNextStage = true;
        }
        else if (numArmies > 0)
        {
            // Is the star we're moving to occupied?
            if ((gd.occupier[tappedStar] != PLAYER_NONE) &&
                (gd.occupier[tappedStar] != gd.turnOrder[gd.currentPlayer]))
            {
                PalmwarsCombat(fromStar, tappedStar, numArmies);
            }
            else
            {
                // Not occupied - move in
                gd.occupier[tappedStar] = gd.turnOrder[gd.currentPlayer];
                gd.armies[tappedStar] += numArmies;
                gd.armies[fromStar] -= numArmies;
                if (gd.armies[fromStar] == 0) gd.occupier[fromStar] = PLAYER_NONE;
                if (gd.armies[tappedStar] > 9) gd.armies[tappedStar] = 9;
                PalmwarsDrawStar(fromStar);
                PalmwarsDrawStar(tappedStar);
            }
        }
        else
        {
            PalmwarsDrawStar(fromStar);
        }
    }

    if (!skipNextStage)
    {
        // Move to next stage of the game
        PalmwarsNextStage();

        // Is the game over yet?
        if (gd.gameState == GAMESTATE_FINISHED) return;

        // Reinforcements yet?
        if ((gd.subMove == 1) && (gd.playerMove == 1) && (gd.turn > 1))
        {
            PalmwarsReinforce(gd.turnOrder[gd.currentPlayer]);
        }
    }

    // Prompt for next turn
    PalmwarsTurnPrompt();
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsNextStage
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsNextStage(void)
{
    PalmwarsCheckForWinner();

    if (gd.gameState == GAMESTATE_FINISHED) return;

    gd.subMove++;

    if (gd.subMove > 2)
    {
        gd.subMove = 1;
        gd.playerMove++;

        if (gd.playerMove > 2)
        {
            gd.playerMove = 1;
            gd.currentPlayer++;
        
            if (gd.currentPlayer == gd.numPlayers)
            {
                gd.turn++;
                PalmwarsStartTurn();
                if (gd.gameState == GAMESTATE_FINISHED) return;
            }
        }
    }

    if (gd.starsOccupied[gd.turnOrder[gd.currentPlayer]] == 0) PalmwarsNextStage();
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsClearTextArea
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsClearTextArea(void)
{
    RectangleType    rect;
    IndexedColorType oldColour;

    // Select black pen, remembering current one
    oldColour = WinSetForeColor(bottomBackgroundColour);    

    rect.topLeft.x = 0;
    rect.topLeft.y = md.textYOff;
    rect.extent.x = 160;
    rect.extent.y = 160-md.textYOff;
    WinDrawRectangle(&rect, 0);

    // Set pen back to what it was before we started
    WinSetForeColor(oldColour);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsMabsTurn
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsMabsTurn(void)
{
    char string[256];

    PalmwarsClearTextArea();

    StrPrintF(string, "Turn %d  ", gd.turn);
    PalmwarsWriteStatusText(string, 4, md.textYOff);

    StrPrintF(string, "Palm turn (level %d)", PalmwarsPalmLevel());
    PalmwarsWriteStatusText(string, 4, md.textYOff + 12);

    if (gd.turn > 2) PalmwarsReinforce(PLAYER_MABS);

    if (gd.withMabs && PalmwarsPalmLevel() >= 2)
    {
        PalmwarsAiTurn(PalmwarsPalmLevel());
        return;
    }

    PalmwarsMabAttack(PLAYER_MABS);
    PalmwarsMabAttack(PLAYER_MABS);
    PalmwarsCheckForWinner();
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsAiTurn
 *
 * DESCRIPTION: Two moves by the level 2-5 computer opponent. Moves are
 *              executed with the same code as a human move.
 *
 ************************************************************************/
void PalmwarsAiTurn(UInt8 level)
{
    AiState st;
    AiMove  mv;
    UInt8   k;
    UInt8   i;
    char    string[40];

    if (gd.turn > 2)
    {
        PalmwarsWriteStatusText("Palm reinforces", 4, md.textYOff + 24);
        SysTaskDelay(SysTicksPerSecond() / 3);
    }

    for (k = 1; k <= 2; k++)
    {
        // Palm is out of the game?
        for (i = 0; i < gd.numStars; i++)
            if (gd.occupier[i] == PLAYER_MABS) break;
        if (i == gd.numStars) break;

        PalmwarsClearTextArea();
        StrPrintF(string, "Turn %d  ", gd.turn);
        PalmwarsWriteStatusText(string, 4, md.textYOff);
        StrPrintF(string, "Palm turn (level %d)", level);
        PalmwarsWriteStatusText(string, 4, md.textYOff + 12);
        StrPrintF(string, "Palm move %d/2%s", k, level >= 4 ? ": thinking..." : "");
        PalmwarsWriteStatusText(string, 4, md.textYOff + 24);

        MemMove(st.occ, gd.occupier, AI_MAXS);
        MemMove(st.arm, gd.armies, AI_MAXS);
        AiSetMap(gd.numStars, &cs[0][0], MAX_LINKS + 1);
        AiChooseMove(&st, PLAYER_MABS, level, 3 - k, &mv);

        PalmwarsClearTextArea();
        StrPrintF(string, "Turn %d  ", gd.turn);
        PalmwarsWriteStatusText(string, 4, md.textYOff);
        StrPrintF(string, "Palm turn (level %d)", level);
        PalmwarsWriteStatusText(string, 4, md.textYOff + 12);
        if (mv.n == 0)
            StrPrintF(string, "Palm move %d/2: holds", k);
        else
            StrPrintF(string, "Palm move %d/2: sends %d", k, mv.n);
        PalmwarsWriteStatusText(string, 4, md.textYOff + 24);

        PalmwarsExecuteAiMove(PLAYER_MABS, &mv);

        PalmwarsCheckForWinner();
        if (gd.gameState == GAMESTATE_FINISHED) return;
    }

    PalmwarsCheckForWinner();
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsExecuteAiMove
 *
 * DESCRIPTION: Carry out a computer move with the same rules as a
 *              human move (from the "How many armies?" dialog).
 *
 ************************************************************************/
static void PalmwarsExecuteAiMove(UInt8 player, AiMove *mv)
{
    if (mv->n == 0 || mv->f >= gd.numStars || mv->t >= gd.numStars ||
        gd.occupier[mv->f] != player || mv->n > gd.armies[mv->f] ||
        !StrChr(cs[mv->f], (char)(mv->t + 'A')))
    {
        SysTaskDelay(SysTicksPerSecond() / 4);
        return;
    }

    // Show where the move comes from
    gd.selectedStar = mv->f;
    PalmwarsDrawStar(mv->f);
    SysTaskDelay(SysTicksPerSecond() / 3);
    gd.selectedStar = 255;

    if ((gd.occupier[mv->t] != PLAYER_NONE) && (gd.occupier[mv->t] != player))
    {
        PalmwarsCombat(mv->f, mv->t, mv->n);
    }
    else
    {
        gd.occupier[mv->t] = player;
        gd.armies[mv->t] += mv->n;
        gd.armies[mv->f] -= mv->n;
        if (gd.armies[mv->f] == 0) gd.occupier[mv->f] = PLAYER_NONE;
        if (gd.armies[mv->t] > 9) gd.armies[mv->t] = 9;
    }
    PalmwarsDrawStar(mv->f);
    PalmwarsDrawStar(mv->t);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsCpuLevel / PalmwarsCpuToMove / PalmwarsCpuStep
 *
 * DESCRIPTION: Players 1-4 may be computer controlled (level 1-5).
 *              PalmwarsCpuStep makes one move per nilEvent, driving the
 *              same state machine as the human taps.
 *
 ************************************************************************/
static UInt8 PalmwarsCpuLevel(UInt8 player)
{
    if (player < 1 || player > MAX_PLAYERS) return 0;
    return (PLAYER_TYPE(player) <= AI_MAXLEVEL) ? PLAYER_TYPE(player) : 0;
}

static Boolean PalmwarsCpuToMove(void)
{
    if (!gd.gameOn) return false;
    if (gd.gameState == GAMESTATE_PLAYERINIT)
        return gd.currentPlayer >= 1 && gd.currentPlayer <= gd.numPlayers &&
               PalmwarsCpuLevel(gd.currentPlayer) != 0;
    if (gd.gameState == GAMESTATE_TURN)
        return gd.subMove == 1 && PalmwarsCpuLevel(gd.turnOrder[gd.currentPlayer]) != 0;
    return false;
}

static void PalmwarsCpuStep(void)
{
    AiState st;
    AiMove  mv;
    UInt8   player;
    UInt8   level;

    MemMove(st.occ, gd.occupier, AI_MAXS);
    MemMove(st.arm, gd.armies, AI_MAXS);
    AiSetMap(gd.numStars, &cs[0][0], MAX_LINKS + 1);

    if (gd.gameState == GAMESTATE_PLAYERINIT)
    {
        level = PalmwarsCpuLevel(gd.currentPlayer);
        PalmwarsPickStart((UInt8)AiChooseStart(&st, gd.currentPlayer, level < 3 ? 3 : level));
        return;
    }

    player = gd.turnOrder[gd.currentPlayer];
    level  = PalmwarsCpuLevel(player);

    if (level == 1)
    {
        PalmwarsMabAttack(player);              // the original logic
    }
    else
    {
        AiChooseMove(&st, player, level, 3 - gd.playerMove, &mv);
        PalmwarsExecuteAiMove(player, &mv);
    }

    // Same bookkeeping as the second tap of a human move
    gd.subMove = 2;
    PalmwarsNextStage();
    if (gd.gameState == GAMESTATE_FINISHED) return;
    if ((gd.subMove == 1) && (gd.playerMove == 1) && (gd.turn > 1))
        PalmwarsReinforce(gd.turnOrder[gd.currentPlayer]);
    PalmwarsTurnPrompt();
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsPalmLevel
 *
 ************************************************************************/
UInt8 PalmwarsPalmLevel(void)
{
    UInt8 level = PALM_LEVEL;

    if (level < 1 || level > AI_MAXLEVEL) level = 1;
    return level;
}



/************************************************************************
 *
 * FUNCTION:    PalmwarsMabAttack
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsMabAttack(UInt8 me)
{
    UInt8 m;
    UInt8 n;
    UInt8 o;
    UInt8 frn;
    UInt8 ds;
    UInt8 dif;
    UInt8 target;
    UInt8 g;
    UInt8 en;
    char  ast0[16];
    char  ast1[16];
    
    StrPrintF(ast0, "!");
    StrPrintF(ast1, "!");

    // Analyse all systems
    for (m=0; m<gd.numStars; m++)
    {
        if (gd.occupier[m] == me)
        {
            // Analyse all targets from system
            for (n=0; n<StrLen(cs[m]); n++)
            {
                target = cs[m][n] - 'A';
                dif = gd.armies[m] - gd.armies[target] + 75;
                ds = 75 - gd.armies[target];
                frn = 65;
                if (gd.occupier[target] != me)
                {
                    // Determine strength of Mabs systems next to target
                    for (o=0; o<StrLen(cs[target]); o++)
                    {
                        g = cs[target][o] - 'A';
                        if (gd.occupier[g] == me) frn = frn + gd.armies[g];
                    }
                    // Determine strength of unfriendly systems next to m
                    en = 75;
                    for (o=0; o<StrLen(cs[m]); o++)
                    {
                        g = cs[m][o] - 'A';
                        if (gd.occupier[g] == me) en = en - gd.armies[g];
                    }

                    StrPrintF(ast1, "%c%c%c%cXX%c%c", dif, ds, frn, en, m+65, target+65);

                    if (StrCompare(ast0, ast1) < 0) StrCopy(ast0, ast1);
                }
            }
        }
    }

    if (StrCompare(ast0, "!") != 0)
    {
        m = ast0[6] - 'A';
        target = ast0[7] - 'A';
        PalmwarsMabCombat(m, target, me);
    }
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsMabCombat
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsMabCombat(int f, int t, UInt8 me)
{
    UInt8 as;
    char  string[256];

    if (me == PLAYER_MABS)
    {
        StrPrintF(string, "From %d to %d", f, t);
        PalmwarsWriteStatusText(string, 4, md.textYOff + 24);
    }

    // Calculate Mab attack strength
    if ((gd.occupier[t] == me) || (gd.occupier[t] == PLAYER_NONE))
    {
        as = (gd.armies[f] - gd.armies[t]) / 2;
        //if ((as == 0) && (gd.armies[f] > 1)) as = 1;
        gd.armies[f] -= as;
        gd.armies[t] += as;
        if (gd.armies[t] > 0) gd.occupier[t] = me;
    }
    else
    {
        as = gd.armies[f] - 1;
        PalmwarsCombat(f, t, as);
    }

    if (gd.armies[f] == 0) gd.occupier[f] = PLAYER_NONE;
    PalmwarsDrawStar(f);
    PalmwarsDrawStar(t);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsShowArmiesForm
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
UInt8 PalmwarsShowArmiesForm(UInt8 fromStar)
{
    FormType    *form;
    ControlType *ctl;
    UInt16       objectID;
    UInt16       resourceID;
    UInt8        i;
    UInt8        numArmies;
    
    // Initialise the armies form
    form = FrmInitForm(PalmwarsNumArmiesForm);

    // Set 1 as the default number to move
    ctl = FrmGetObjectPtr(form, FrmGetObjectIndex(form, Armies1));
    CtlSetValue(ctl, 1);

    // Hide any invalid options
    for (i = gd.armies[fromStar]; i<9; i++)
        FrmHideObject(form, FrmGetObjectIndex(form, Armies1 + i));

    // Show form
    resourceID = FrmDoDialog(form);

    // Find number of items selected
    objectID = FrmGetObjectId(form, FrmGetControlGroupSelection(form, 2));
    numArmies = objectID - Armies0;

    if (resourceID == CancelButton)
        numArmies = 255;
    else if (resourceID == PassButton)
        numArmies = 0;

    // Delete instance from memory
    FrmDeleteForm(form);

    return numArmies;
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsReinforce
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsReinforce(UInt8 player)
{
    UInt8 star;
    UInt8 neighbour;
    UInt8 numNeighbours;
    UInt8 neighbourStar;

    // Go through all stars checking for ones owned by this player
    for (star=0; star<gd.numStars; star++)
    {
        if (gd.occupier[star] == player)
        {
            // Now count occupied neighbours
            numNeighbours = 0;
            for (neighbour=0; neighbour < StrLen(cs[star]); neighbour++)
            {
                neighbourStar = cs[star][neighbour] - 'A';
                if (gd.occupier[neighbourStar] == player) numNeighbours++;
            }

            // If neighbours greater than 1, we gain an army
            if (numNeighbours > 1)
            {
                gd.armies[star]++;
                if (gd.armies[star] > 9) gd.armies[star] = 9;
                PalmwarsDrawStar(star);
            }
        }
    }
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsCombat
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsCombat(UInt8 from, UInt8 to, UInt8 numArmies)
{
    double n = 0;
    double s_d = 0;
    double a_d = 0;
    double m_d = 0;
    double r_d = 0;
    double s1;
    double d1;
    UInt8  l;
    UInt8  s = numArmies;
    UInt16 m;
    UInt8  i;
    UInt16 r;

    if (numArmies == 0) return;

    for (i=0; i<s; i++) s_d++;              // Make a double of s
    for (i=0; i<gd.armies[to]; i++) a_d++;     // Make a double of armies[to]

    n = (s_d * s_d) / (a_d * a_d);
    m = NonZeroRandomNum((UInt16)9);        // 9 for 'true to original'

    for (i=0; i<m; i++) m_d++;              // Make a double of m

    n = n * (0.75 + m_d / 20.00);

    if (n >= 1)
    {
        s1 = squareroot(s * gd.armies[to]);
        d1 = a_d;
    }
    else
    {
        d1 = (double)squareroot((UInt8)(gd.armies[to] * s));
        s1 = s_d;
    }

    do
    {
        r = NonZeroRandomNum((UInt16)(d1 + s1));
        r_d = 0;
        for (i=0; i<r; i++) r_d++;

        if ( r_d > d1 )
        {
            l = 0;
            s1 = s1 - 1;
        }
        else
        {
            l = 1;
            d1 = d1 - 1;
        }


        if (l == 0)
        {
            gd.armies[to]--;
            a_d--;
            // Attacker won
        }
        else
        {
            s--;
            s_d--;
            gd.armies[from]--;
            // Defender won
        }

        PalmwarsDrawStar(from);
        PalmwarsDrawStar(to);
    }
    while((s > 0) && (gd.armies[to] > 0));

    if (gd.armies[to] == 0)
    {
        // Atacker won
        gd.armies[to] = s;
        gd.armies[from] -= s;
        gd.occupier[to] = gd.occupier[from];
    }
    else if (s == 0)
    {
        // Defender won
    }

    if (gd.armies[from] == 0)
        gd.occupier[from] = PLAYER_NONE;

    PalmwarsDrawStar(from);
    PalmwarsDrawStar(to);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsCheckForWinner
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsCheckForWinner(void)
{
    int  i;
    int  stillPlaying = 0;

    // Initialisation
    for (i=0; i<=MAX_PLAYERS; i++) gd.starsOccupied[i] = 0;

    // Work out how many stars each player owns
    for (i=0; i<gd.numStars; i++)
    {
        if (gd.occupier[i] <= MAX_PLAYERS)
            gd.starsOccupied[gd.occupier[i]]++;
    }

    // Count number of players still in the game
    for (i = 0; i<=gd.numPlayers; i++)
    {
        if (gd.starsOccupied[i] > 0)
        {
            stillPlaying++;
            gd.winningPlayer = i;
        }
    }

    // If only one left, declare a winner
    if (stillPlaying == 1)
    {
        gd.gameState = GAMESTATE_FINISHED;
        PalmwarsGameOverPrompt();
    }
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsSaveState
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsSaveState(void)
{
    PrefSetAppPreferences(RML_CREATOR_ID, 1, 1, &gd, sizeof(PWGAMESTATE), false);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsLoadState
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsLoadState(void)
{
    UInt16 prefsize = sizeof(PWGAMESTATE);

    if (PrefGetAppPreferences(RML_CREATOR_ID, 1, &gd, &prefsize, false) != 1)
    	PalmwarsInitialiseAppPrefs(&gd);

    if (gd.gameOn)
        PalmwarsInitialise();
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsInitialiseAppPrefs
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsInitialiseAppPrefs(PWGAMESTATE* state)
{
    int i;

	MemSet(state, sizeof(PWGAMESTATE), 0);
	state->selectedStar = 255;
	state->winningPlayer = 0;
	state->gameOn = false;
	state->numPlayers = 4;
	state->currentSystem = 0;
    StrPrintF(state->playerNames[0], "Palm");
	state->withMabs = true;

    for (i=1; i<=MAX_PLAYERS; i++)
        StrPrintF(state->playerNames[i], "Player%d", i);

}


/************************************************************************
 *
 * FUNCTION:    PalmwarsResetState
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsResetState(void)
{
    PWGAMESTATE state;

    PalmwarsInitialiseAppPrefs(&state);
    PrefSetAppPreferences(RML_CREATOR_ID, 1, 1, &state, sizeof(PWGAMESTATE), false);
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsSetupGameDrawParameters
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsSetupGameDrawParameters(void)
{
    md.mapXMult = 4;
    md.mapYMult = 4;
    md.mapXSize = 160;
    md.mapYSize = 160;
    md.mapXOff = 4;
    md.mapYOff = 20;
    md.backXOff = 0;
    md.backYOff = 0;
    md.textYOff = 110;
    md.starXSize = md.mapXSize;
    md.starYSize = md.textYOff - 2;
    md.starRadius = 13;
    md.numStars = 40;
    md.mapXBase = md.mapXOff;
    md.mapYBase = md.mapYOff;
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsSetupPreviewDrawParameters
 *
 * DESCRIPTION:
 *
 * PARAMETERS:
 *
 * RETURNED:
 *
 ************************************************************************/
void PalmwarsSetupPreviewDrawParameters(void)
{
    // big preview on the sector screen: 124 x 68, scale 3
    md.mapXMult = 3;
    md.mapYMult = 3;
    md.mapXSize = 124;
    md.mapYSize = 68;
    md.backXOff = 18;
    md.backYOff = 17;
    md.mapXOff = 23;
    md.mapYOff = 22;
    md.textYOff = 86;
    md.starXSize = md.mapXSize - 10;
    md.starYSize = md.mapYSize - 10;
    md.starRadius = 8;
    md.numStars = 24;
    md.mapXBase = md.mapXOff;
    md.mapYBase = md.mapYOff;
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsSetupThumbDrawParameters
 *
 * DESCRIPTION: Small previous/next sector thumbnail, scale 1
 *
 ************************************************************************/
void PalmwarsSetupThumbDrawParameters(int x0)
{
    md.mapXMult = 1;
    md.mapYMult = 1;
    md.mapXSize = THUMB_W;
    md.mapYSize = THUMB_H;
    md.backXOff = x0;
    md.backYOff = THUMB_Y;
    md.mapXOff = x0 + 3;
    md.mapYOff = THUMB_Y + 2;
    md.textYOff = THUMB_Y;
    md.starXSize = THUMB_W - 6;
    md.starYSize = THUMB_H - 4;
    md.starRadius = 3;
    md.numStars = 4;
    md.mapXBase = md.mapXOff;
    md.mapYBase = md.mapYOff;
}


/************************************************************************
 *
 * FUNCTION:    PalmwarsThemeMenu
 *
 * DESCRIPTION: Options > Dark theme / Light theme. Re-opens map screens
 *              so they redraw with the new palette.
 *
 ************************************************************************/
static Boolean PalmwarsThemeMenu(UInt16 itemID, UInt16 formID)
{
    if (itemID != DarkTheme && itemID != LightTheme) return false;

    THEME = (itemID == DarkTheme) ? THEME_DARK : THEME_LIGHT;
    if (useColour) PalmwarsInitialiseColour();
    else           PalmwarsInitialiseBlackAndWhite();

    if (formID == PalmwarsGameForm || formID == PalmwarsSectorForm)
        FrmGotoForm(formID);
    return true;
}
