/* Minimal PalmOS stand-in so Src/Palmwars.c compiles natively for the
 * flow test (test/flowtest.c). Drawing is a no-op; dialogs are scripted. */
#ifndef STUB_PALMOS_H
#define STUB_PALMOS_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

typedef unsigned char  UInt8;
typedef signed char    Int8;
typedef unsigned short UInt16;
typedef short          Int16;
typedef unsigned int   UInt32;
typedef int            Int32;
typedef unsigned char  Boolean;
typedef char           Char;
typedef UInt16         Err;
typedef UInt16         WChar;
typedef UInt8          IndexedColorType;
typedef UInt8          FontID;
typedef void          *MemPtr;
typedef void          *MemHandle;
typedef struct { Int16 x, y; } PointType;
typedef struct { PointType topLeft, extent; } RectangleType;
typedef struct { UInt8 index, r, g, b; } RGBColorType;
typedef struct FormStub { int id; } FormType, *FormPtr;
typedef struct ControlStub { int v; } ControlType;
typedef struct FieldStub { char *t; } FieldType, *FieldPtr;
typedef Boolean (*FormEventHandlerType)(struct EventStub *);

enum { nilEvent, penDownEvent, ctlSelectEvent, frmOpenEvent, frmLoadEvent, menuEvent, appStopEvent,
       keyDownEvent, frmCloseEvent, popSelectEvent };
typedef struct EventStub
{
    int eType;
    Int16 screenX, screenY;
    union {
        struct { UInt16 formID; } frmLoad;
        struct { UInt16 itemID; } menu;
        struct { UInt16 controlID; } ctlSelect;
        struct { UInt16 chr; UInt16 keyCode; UInt16 modifiers; } keyDown;
        struct { UInt16 controlID; Int16 selection; Int16 priorSelection; } popSelect;
    } data;
} EventType, *EventPtr;

#define stdFont  0
#define boldFont 1
#define sysAppLaunchCmdNormalLaunch 0
#define sysAppLaunchCmdSystemReset  1
#define evtWaitForever (-1)
#define winScreenModeGet 0
#define winScreenModeSet 1
#define winScreenModeGetSupportedDepths 2
#define simpleFrame 0
#define true  1
#define false 0
#define noListSelection (-1)

/* hooks implemented by the test */
extern int  stubDialogResult, stubDialogArmies;
extern void StubText(const char *s);
extern void StubDelay(void);

extern void StubChars(const char *, int, int, int);
static inline void WinDrawChars(const char *s, Int16 n, Int16 x, Int16 y) { char b[256]; memcpy(b, s, n); b[n] = 0; StubText(b); StubChars(b, n, x, y); }
extern void StubLine(int, int, int, int);
static inline void WinDrawLine(int a, int b, int c, int d) { StubLine(a, b, c, d); }
extern void StubPixel(int, int);
static inline void WinDrawPixel(int a, int b) { StubPixel(a, b); }
extern void StubRect(RectangleType *, int, int);
static inline void WinDrawRectangle(RectangleType *r, int c) { StubRect(r, c, 0); }
static inline void WinEraseRectangle(RectangleType *r, int c) { StubRect(r, c, 1); }
static inline void WinDrawGrayRectangleFrame(int f, RectangleType *r) {}
extern IndexedColorType stubFore, stubBack, stubText;
static inline IndexedColorType WinSetForeColor(IndexedColorType c) { IndexedColorType o = stubFore; stubFore = c; return o; }
static inline IndexedColorType WinSetBackColor(IndexedColorType c) { IndexedColorType o = stubBack; stubBack = c; return o; }
static inline IndexedColorType WinSetTextColor(IndexedColorType c) { IndexedColorType o = stubText; stubText = c; return o; }
extern IndexedColorType StubRGB(RGBColorType *);
static inline IndexedColorType WinRGBToIndex(RGBColorType *c) { return StubRGB(c); }
extern UInt32 stubDepths;
static inline Err WinScreenMode(int op, void *a, void *b, UInt32 *d, void *e) { if (op == winScreenModeGetSupportedDepths && d) *d = stubDepths; else if (op == winScreenModeGet && d) *d = 1; return 0; }
static inline FontID FntSetFont(FontID f) { return 0; }
static inline Int16 FntLineWidth(const char *s, Int16 n) { return n * 5; }
static inline Boolean RctPtInRectangle(Int16 x, Int16 y, RectangleType *r)
{ return x >= r->topLeft.x && x < r->topLeft.x + r->extent.x && y >= r->topLeft.y && y < r->topLeft.y + r->extent.y; }
static inline void RctSetRectangle(RectangleType *r, Int16 x, Int16 y, Int16 w, Int16 h)
{ r->topLeft.x = x; r->topLeft.y = y; r->extent.x = w; r->extent.y = h; }

#define StrPrintF sprintf
#define StrLen(s) ((UInt16)strlen(s))
#define StrCopy strcpy
#define StrChr strchr
#define StrCompare strcmp
static inline void MemSet(void *p, UInt32 n, UInt8 v) { memset(p, v, n); }
static inline void MemMove(void *d, const void *s, UInt32 n) { memmove(d, s, n); }

extern unsigned char stubMaps[];
static inline MemHandle DmGetResource(UInt32 t, UInt16 id) { return stubMaps; }
static inline void DmReleaseResource(MemHandle h) {}
static inline MemPtr MemHandleLock(MemHandle h) { return h; }
static inline void MemHandleUnlock(MemHandle h) {}
static inline Int16 PrefGetAppPreferences(UInt32 c, UInt16 id, void *p, UInt16 *sz, Boolean s) { return -1; }
static inline void PrefSetAppPreferences(UInt32 c, UInt16 id, Int16 v, const void *p, UInt16 sz, Boolean s) {}

static inline Int16 SysRandom(Int32 seed) { if (seed) srand(seed); return rand() & 0x7fff; }
static inline UInt32 TimGetTicks(void) { return 1; }
static inline UInt16 SysTicksPerSecond(void) { return 100; }
static inline void SysTaskDelay(Int32 t) { StubDelay(); }
static inline Boolean SysHandleEvent(EventPtr e) { return false; }
static inline Boolean MenuHandleEvent(void *m, EventPtr e, UInt16 *err) { return false; }
static inline void EvtGetEvent(EventPtr e, Int32 t) { e->eType = appStopEvent; }

/* forms: only what the game form flow needs */
static FormType stubForm;
static ControlType stubCtl;
static inline FormPtr FrmGetActiveForm(void) { return &stubForm; }
static inline UInt16 FrmGetActiveFormID(void) { return 0; }
static inline FormPtr FrmInitForm(UInt16 id) { return &stubForm; }
static inline void FrmSetActiveForm(FormPtr f) {}
static inline void FrmSetEventHandler(FormPtr f, void *h) {}
static inline void FrmDrawForm(FormPtr f) {}
static inline void FrmDeleteForm(FormPtr f) {}
static inline void FrmGotoForm(UInt16 id) {}
static inline Boolean FrmDispatchEvent(EventPtr e) { return false; }
static inline UInt16 FrmAlert(UInt16 id) { return 0; }
static inline UInt16 FrmDoDialog(FormPtr f) { return stubDialogResult; }
static inline UInt16 FrmGetObjectIndex(FormPtr f, UInt16 id) { return id; }
static inline void *FrmGetObjectPtr(FormPtr f, UInt16 idx) { return &stubCtl; }
static inline UInt16 FrmGetObjectId(FormPtr f, UInt16 idx) { return idx; }
static inline void FrmShowObject(FormPtr f, UInt16 i) {}
static inline void FrmHideObject(FormPtr f, UInt16 i) {}
static inline void FrmCopyLabel(FormPtr f, UInt16 id, const char *s) {}
static inline UInt16 FrmGetControlGroupSelection(FormPtr f, UInt8 g);
static inline void CtlSetValue(ControlType *c, Int16 v) {}
static inline Int16 CtlGetValue(ControlType *c) { return 0; }
static inline void CtlSetLabel(ControlType *c, const char *s) {}
static inline char *FldGetTextPtr(FieldPtr f) { return 0; }
static inline void FldInsert(FieldPtr f, const char *s, UInt16 n) {}
static inline Int16 LstGetSelection(void *l) { return 0; }
static inline void LstSetSelection(void *l, Int16 i) {}
static inline char *LstGetSelectionText(void *l, Int16 i) { return ""; }
static inline IndexedColorType UIColorGetTableEntryIndex(int which) { return 0; }
#define UIObjectForeground 0
#define UIFormFill 1
#endif
