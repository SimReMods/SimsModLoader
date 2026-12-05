// mod_options.cpp - mods\mod_options_*.dll: a "Mods" button in the game's Options panel that opens a popup with every
// option the mods registered with the loader (SimsLoaderApi::RegisterOption), grouped under each mod's name. A check box
// per on / off option, "- value +" for a number, the choice's name between the same two buttons for a choice. OK saves
// what changed (SimsLoaderApi::SetOption: mods\options.ini, and the mod's change callback), Cancel drops it. All the
// options on one screen, one mod below another.
//
// Everything on screen is the game's own: the popup is drawn and built as the game's message boxes are, with the
// dialog frame art and the standard labels and push buttons the game's control manager makes for its dialogs; the
// on / off options use the Options panel's own check box art, the number / choice steps the previous /
// next arrows of the game's clothing dialog. The Mods button is a caption button like the Options panel's own option
// names. Two windows are the mod's: a cTSWin holding the Mods button (it receives the button's click, so the Options
// panel's own command handler is not involved) and the popup, a cTSWin whose vtable is a copy of cTSWin's with the
// paint, command, mouse and destructor slots replaced; its paint draws the frame art as the message box's does.
//
// Builds: the Legacy Collection from Steam (default), from the EA app (GAME_EA=1: the Steam code relinked at other
// addresses, game_addr_ea.h generated from game_addr.h by tools/port_addrs.py; the class layouts are the same) and the
// Complete Collection (GAME_CC=1). GA_O(legacy, cc) picks a
// class offset or vtable slot where the 2003 layout differs. 2003: the windows paint in software into 16-bit buffers,
// and the buttons repaint over a captured background. Legacy: the message box's own paint function draws the frame,
// with the popup holding the frame art where the message box holds it.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include <utility>
#include "simsmod.h"

#ifndef GAME_CC
#define GAME_CC 0
#endif
#ifndef GAME_EA
#define GAME_EA 0
#endif
#if GAME_CC
#define GA_O(legacy, cc) (cc)
#define GA_ADDR_FILE "game_addr_cc.h"
#define GA_SIGS_FILE "gen_sigs_cc.h"
#elif GAME_EA
#define GA_O(legacy, cc) (legacy)
#define GA_ADDR_FILE "game_addr_ea.h"
#define GA_SIGS_FILE "gen_sigs_ea.h"
#else
#define GA_O(legacy, cc) (legacy)
#define GA_ADDR_FILE "game_addr.h"
#define GA_SIGS_FILE "gen_sigs.h"
#endif

namespace A
{
    enum : unsigned
    {
#define GA_FN(n, va) n = va,
#define GA_DATA(n, va) n = va,
#include GA_ADDR_FILE
#undef GA_FN
#undef GA_DATA
    };
}

#include GA_SIGS_FILE

extern "C" __declspec(dllexport) const unsigned SimsMod_Games =
    GAME_CC ? SIMSMOD_GAME_COMPLETE : GAME_EA ? SIMSMOD_GAME_LEGACY_EA : SIMSMOD_GAME_LEGACY;

static const SimsLoaderApi *s_api;
static unsigned s_exeBase;

static void Log(const char *fmt, ...)
{
    char sz[512];
    va_list va;
    va_start(va, fmt);
    _vsnprintf_s(sz, sizeof sz, _TRUNCATE, fmt, va);
    va_end(va);
    if (s_api)
        s_api->Log("[mod_options] %s", sz);
}

// ---- calling into the exe ------------------------------------------------------------------------------------------

static void *Va(unsigned va) { return (void *)(va - 0x400000u + s_exeBase); }
template <class T> static T &Global(unsigned va) { return *(T *)Va(va); }
template <class R, class... T> static R Call(unsigned va, T... a) { return ((R(__cdecl *)(T...))Va(va))(a...); }
template <class R, class... T> static R ThisCall(unsigned va, const void *self, T... a)
{
    return ((R(__thiscall *)(const void *, T...))Va(va))(self, a...);
}
template <class R, class... T> static R VCall(const void *self, int slot, T... a)
{
    return ((R(__thiscall *)(const void *, T...))(*(void ***)self)[slot])(self, a...);
}
template <class T> static T &Field(const void *p, unsigned off) { return *(T *)((char *)p + off); }

struct cTSRect { long left, top, right, bottom; };

// the exe's std::string (cTSString arguments; Legacy 24 bytes, 2003 12 bytes), built and freed by the exe
struct ExeString
{
    void *m_a[GA_O(6, 3)];
    explicit ExeString(const char *psz) { ThisCall<void>(A::cTSString__cTSString, this, psz ? psz : ""); }
    ~ExeString() { ThisCall<void>(A::cTSString___cTSString, this); }
    ExeString(const ExeString &) = delete;
    ExeString &operator=(const ExeString &) = delete;
};

// ---- the window classes (only what the mod touches) ------------------------------------------------------------------
// cTSWin 0x128 bytes, 98 vtable slots (2003: 0xD4, 103); cTSWinBtn 0x1E0 (0x194); cTSWinCheck 0x138 (0xE8).

typedef void cTSWin;
typedef void cTSBuffer;
typedef void cITSFont;

namespace Win
{
    enum
    {
        kSize = GA_O(0x128, 0xD4), kSlotCount = GA_O(98, 103), kMaxSlotCount = 103,
        // vtable slots
        kSlotDtor = 5, kSlotChildAdd = 8, kSlotChildRemove = 9, kSlotPullToFront = 17, kSlotSetArea = 24,
        kSlotGetFlag = 35, kSlotShow = 37, kSlotHide = 38, kSlotSetCaption = 39,
        kSlotMouseDownL = GA_O(55, 57), kSlotMouseDownR = GA_O(56, 58), kSlotMouseDoubleL = GA_O(57, 59),
        kSlotMouseDoubleR = GA_O(58, 60), kSlotMouseUpL = GA_O(59, 61), kSlotMouseUpR = GA_O(60, 62),
        kSlotMouseMove = GA_O(61, 63), kSlotMouseWheel = GA_O(63, 65),
        kSlotCommand = GA_O(73, 75), kSlotPaint = GA_O(87, 89), kSlotInvalidate = GA_O(88, 90),
        kSlotInvalidateAll = GA_O(89, 91),
        // fields
        kOffWinId = 0x08, kOffDraw = 0x1C, kOffParent = GA_O(0x44, 0x40), kOffMsgTarget = GA_O(0x4C, 0x48),
        kOffArea = GA_O(0xD4, 0x7C),
#if GAME_CC
        kOffBuffer = 0x5C,                              // 2003: the buffer the window paints into
#endif
        kFlagVisible = 0x1,
    };
    inline cTSRect &Area(cTSWin *w) { return Field<cTSRect>(w, kOffArea); }
    inline cTSRect &Draw(cTSWin *w) { return Field<cTSRect>(w, kOffDraw); }
    inline cTSWin *Parent(cTSWin *w) { return Field<cTSWin *>(w, kOffParent); }
    inline long W(cTSWin *w) { return Area(w).right - Area(w).left; }
    inline long H(cTSWin *w) { return Area(w).bottom - Area(w).top; }
    inline bool ChildAdd(cTSWin *w, cTSWin *c) { return VCall<bool>(w, kSlotChildAdd, c); }
    inline bool ChildRemove(cTSWin *w, cTSWin *c) { return VCall<bool>(w, kSlotChildRemove, c); }
    inline void SetArea(cTSWin *w, long l, long t, long r, long b) { VCall<void>(w, kSlotSetArea, l, t, r, b); }
    inline void Move(cTSWin *w, long x, long y) { SetArea(w, x, y, x + W(w), y + H(w)); }
    inline bool Visible(cTSWin *w) { return VCall<bool>(w, kSlotGetFlag, (int)kFlagVisible); }
    inline void Show(cTSWin *w, bool b)
    {
        if (b != Visible(w))
            VCall<void>(w, b ? kSlotShow : kSlotHide);
    }
    inline void SetCaption(cTSWin *w, const char *psz)
    {
        ExeString s(psz);
        VCall<void>(w, kSlotSetCaption, &s);
    }
    inline void SetToolTip(cTSWin *w, const char *psz)
    {
        ExeString s(psz);
        ThisCall<void>(A::cTSWin__SetToolTipsText, w, &s);
    }
    inline void Invalidate(cTSWin *w) { VCall<void>(w, kSlotInvalidate); }
    inline void InvalidateAll(cTSWin *w) { VCall<void>(w, kSlotInvalidateAll); }
    inline cTSWin *Child(cTSWin *w, unsigned long nId) { return ThisCall<cTSWin *>(A::cTSWin__GetChildWindowFromID, w, nId); }
}

namespace Btn
{
    enum
    {
        kSize = GA_O(0x1E0, 0x194), kSlotSetImage = GA_O(98, 103), kOffCommandTrigger = GA_O(0x144, 0xF4),
        kOffMode = GA_O(0x148, 0xF8), kOff1BB = GA_O(0x1BB, 0x16B),
#if GAME_CC
        kOffUseCapture = 0x16D,
#endif
    };
}

namespace Check
{
    enum
    {
        kSize = GA_O(0x138, 0xE8),
#if GAME_CC
        kOffUseCapture = 0xE4,
#endif
    };
}

namespace Font
{
    inline cITSFont *BySize(int n)
    {
        cITSFont *p = Global<cITSFont *>(A::g_apFontBySize + 4 * n);
        return p ? p : Global<cITSFont *>(A::g_apFontBySize + 4 * 9);
    }
    inline long Height(cITSFont *f) { return f ? VCall<long>(f, 22) : 12; }
    inline long Width(cITSFont *f, const char *p) { return f && p ? VCall<long>(f, 26, p, (unsigned long)strlen(p)) : 0; }
}

#if GAME_CC
namespace Buf
{
    enum { kLockPixels = 0x40, kOffBounds = 0x14 };
    inline void SetColorKey(cTSBuffer *b, unsigned long n) { VCall<void>(b, 26, n); }
    inline bool Lock(cTSBuffer *b) { return VCall<bool>(b, 8, (int)kLockPixels); }
    inline void Unlock(cTSBuffer *b) { VCall<bool>(b, 9, (int)kLockPixels); }
    inline void *Bits(cTSBuffer *b) { return VCall<void *>(b, 51); }
    inline int Pitch(cTSBuffer *b) { return VCall<int>(b, 52); }
    inline unsigned short Color(cTSBuffer *b, int r, int g, int bl)
    {
        return ThisCall<unsigned short>(A::cTSBuffer__MakeNativeColor, b, r & 0xFF, g & 0xFF, bl & 0xFF);
    }
    inline const cTSRect &Bounds(cTSBuffer *b) { return Field<cTSRect>(b, kOffBounds); }
}
#endif

// an image passed to a function that takes a cTSBufferRef by value: Legacy, the caller's copy holds a reference the
// callee releases (ImageRes's count at +0x50); 2003, a plain pointer the callee does not own
static cTSBuffer *ImageArg(cTSBuffer *p)
{
#if !GAME_CC
    if (p)
        ++Field<long>(p, 0x50);
#endif
    return p;
}

// a caption button (no image: the caption drawn in the panel's text colours), as the Options panel's option names
static cTSWin *NewButton(cTSWin *pParent, const char *psz, cITSFont *pFont, long nAlign)
{
    void *p = Call<void *>(A::operator_new, (size_t)Btn::kSize);
    if (!p)
        return 0;
    ThisCall<void>(A::cTSWinBtn__cTSWinBtn, p);
    VCall<bool>(p, Btn::kSlotSetImage, (cTSBuffer *)0, 4L, 0L);
    Field<long>(p, Btn::kOffMode) = 0;
    Field<long>(p, Btn::kOffCommandTrigger) = 0;        // fires on release
#if GAME_CC
    Field<bool>(p, Btn::kOffUseCapture) = true;         // repaints over the background it covered
#endif
    ThisCall<bool>(A::cTSWinBtn__SetFont, p, pFont);
    ThisCall<void>(A::cTSWinBtn__SetTextAlignment, p, nAlign);
    Win::SetCaption(p, psz);
    Win::SetArea(p, 0, 0, Font::Width(pFont, psz) + 2, Font::Height(pFont));
    if (!Win::ChildAdd(pParent, p))
        return 0;
    return p;
}

// UI art by id (the game's image resources; 2003: colour-keyed as the game keys its button art); loaded once, the one
// reference kept for good
static cTSBuffer *UiImage(int nId)
{
    static int s_aIds[4];
    static cTSBuffer *s_apImages[4];
    for (int i = 0; i < 4; i++)
        if (s_aIds[i] == nId)
            return s_apImages[i];
    cTSBuffer *p = 0;
#if GAME_CC
    Call<void>(A::Image_LoadById, nId, &p, 4);
    if (p)
        Buf::SetColorKey(p, Global<unsigned long>(A::g_nTransparentColor));
#else
    Call<void *>(A::Image_LoadById, &p, nId, Va(A::g_ImageResDescriptor));     // fills the returned cTSBufferRef
#endif
    for (int i = 0; i < 4; i++)
        if (!s_aIds[i])
        {
            s_aIds[i] = nId;
            s_apImages[i] = p;
            break;
        }
    return p;
}

enum
{
    kImgOptionsCheckbox = 0x1359,                       // the Options panel's check box (6 frames)
    kImgOptionsRadio = 0x135A,                          // the Options panel's round option button (6 frames)
    kImgDialogPrevious = 0x12C,                         // the clothing / pet dialogs' previous / next arrows (4 frames)
    kImgDialogNext = 0x12D,
};

// a cTSWinCheck with the Options panel's art (its check box, or its round option button), drawn over a captured
// background as the panel's are
static cTSWin *NewOptionsCheck(cTSWin *pParent, int nImageId)
{
    cTSBuffer *pImage = UiImage(nImageId);
    if (!pImage)
        return 0;
    void *p = Call<void *>(A::operator_new, (size_t)Check::kSize);
    if (!p)
        return 0;
    ThisCall<void>(A::cTSWinCheck__cTSWinCheck, p);
    ThisCall<void>(A::cTSWinCheck__SetImage, p, ImageArg(pImage));
#if GAME_CC
    Field<bool>(p, Check::kOffUseCapture) = true;
#endif
    if (!Win::ChildAdd(pParent, p))                     // Init builds the toggle button from the art
        return 0;
    return p;
}

// a previous / next arrow button as the clothing dialog builds them (4-frame art, fires on press)
static cTSWin *NewArrowButton(cTSWin *pParent, int nImageId)
{
    cTSBuffer *pImage = UiImage(nImageId);
    if (!pImage)
        return 0;
    void *p = Call<void *>(A::operator_new, (size_t)Btn::kSize);
    if (!p)
        return 0;
    ThisCall<void>(A::cTSWinBtn__cTSWinBtn, p);
    VCall<bool>(p, Btn::kSlotSetImage, ImageArg(pImage), 4L, 1L);
    Field<bool>(p, Btn::kOff1BB) = true;
    Field<long>(p, Btn::kOffCommandTrigger) = 1;        // fires on press
#if GAME_CC
    Field<bool>(p, Btn::kOffUseCapture) = true;
#endif
    if (!Win::ChildAdd(pParent, p))
        return 0;
    return p;
}

// ---- the options being edited ------------------------------------------------------------------------------------

struct EditOpt
{
    std::string mod, key, label, help;
    int type, min, max, step;
    std::vector<std::string> choices;
    int orig, cur;
};
struct Row { int nOpt; std::string header; };   // nOpt -1: a mod's name

static std::vector<EditOpt> s_Opts;
static std::vector<std::vector<Row>> s_Pages;
static int s_nPage;
static std::string s_Title = "Mod options";     // the popup's title: a single mod's own title (SIMSMOD_OPT_TITLE), else this
static bool s_bHeaders = true;                  // rows of mod names (not with a single titled mod): options are indented

// Rows: every mod's options on one screen, one mod under another; the popup grows to the window's height and only
// pages (Back / Next) when even that cannot hold them all
static const int kRows = 16;                    // the most rows the popup has controls for
static const int kMinRows = 7;                  // rows per page at the least (a very low window)
static int s_nRowsPerPage = kMinRows;           // set from the window's height when the popup opens

static void LoadOptions()
{
    s_Opts.clear();
    s_Pages.clear();
    s_nPage = 0;
    int n = s_api->OptionCount();
    std::vector<std::pair<std::string, std::string>> titles;     // mod -> its title (SIMSMOD_OPT_TITLE: no row)
    for (int i = 0; i < n; i++)
    {
        int v = 0;
        const SimsModOption *d = s_api->OptionAt(i, &v);
        if (!d)
            continue;
        if (d->type == SIMSMOD_OPT_TITLE)
        {
            if (d->mod && d->label && d->label[0])
                titles.push_back(std::make_pair(std::string(d->mod), std::string(d->label)));
            continue;
        }
        EditOpt o;
        o.mod = d->mod ? d->mod : "";
        o.key = d->key ? d->key : "";
        o.label = d->label ? d->label : o.key;
        o.help = d->help ? d->help : "";
        o.type = d->type;
        o.min = d->min;
        o.max = d->max;
        o.step = d->step > 0 ? d->step : 1;
        for (int c = 0; d->type == SIMSMOD_OPT_CHOICE && d->choices && c < d->nChoices; c++)
            o.choices.push_back(d->choices[c] ? d->choices[c] : "");
        o.orig = o.cur = v;
        s_Opts.push_back(o);
    }
    // one mod only: its title (if it gave one) is the popup's title and its name row is left out; several
    // mods: "Mod options", each mod's rows under its title (else its name).
    bool bOneMod = !s_Opts.empty();
    for (size_t i = 1; i < s_Opts.size(); i++)
        if (_stricmp(s_Opts[i].mod.c_str(), s_Opts[0].mod.c_str()) != 0)
            bOneMod = false;
    const std::string *pOneTitle = 0;
    for (size_t t = 0; bOneMod && t < titles.size(); t++)
        if (!_stricmp(titles[t].first.c_str(), s_Opts[0].mod.c_str()))
            pOneTitle = &titles[t].second;
    s_Title = pOneTitle ? *pOneTitle : std::string("Mod options");
    s_bHeaders = !pOneTitle;
    // rows: each mod's name, then its options; a page never ends on a name, and a page that starts inside a mod
    // repeats its name
    std::vector<Row> page;
    std::string prevMod;
    for (int i = 0; i < (int)s_Opts.size(); i++)
    {
        bool bNewMod = s_bHeaders && (i == 0 || _stricmp(s_Opts[i].mod.c_str(), prevMod.c_str()) != 0);
        prevMod = s_Opts[i].mod;
        if ((int)page.size() >= s_nRowsPerPage - (bNewMod ? 1 : 0))
        {
            s_Pages.push_back(page);
            page.clear();
        }
        if (s_bHeaders && (bNewMod || page.empty()))
        {
            std::string header = s_Opts[i].mod;
            for (size_t t = 0; t < titles.size(); t++)
                if (!_stricmp(titles[t].first.c_str(), s_Opts[i].mod.c_str()))
                    header = titles[t].second;
            page.push_back(Row{ -1, header });
        }
        page.push_back(Row{ i, std::string() });
    }
    if (!page.empty() || s_Pages.empty())
        s_Pages.push_back(page);
}

static void ValueText(const EditOpt &o, char *psz, size_t n)
{
    if (o.type == SIMSMOD_OPT_CHOICE)
        _snprintf_s(psz, n, _TRUNCATE, "%s", o.cur >= 0 && o.cur < (int)o.choices.size() ? o.choices[o.cur].c_str() : "?");
    else
        _snprintf_s(psz, n, _TRUNCATE, "%d", o.cur);
}

static void Adjust(EditOpt &o, int nDir)
{
    if (o.type == SIMSMOD_OPT_BOOL)
        o.cur = o.cur ? 0 : 1;
    else if (o.type == SIMSMOD_OPT_INT)
    {
        long long v = (long long)o.cur + (long long)nDir * o.step;
        o.cur = (int)(v < o.min ? o.min : (v > o.max ? o.max : v));
    }
    else if (!o.choices.empty())
    {
        int n = (int)o.choices.size();
        o.cur = ((o.cur + nDir) % n + n) % n;
    }
}

// ---- the popup -----------------------------------------------------------------------------------------------------
// Built like the game's message boxes: the dialog frame art (the control manager's system bitmap 5, drawn as a
// nine-slice), the standard labels, push buttons and check boxes the control manager makes for every game dialog.

namespace Ctl
{
    enum
    {
        kSlotSystemBMP = 4, kSlotPushBtn = GA_O(8, 9), kSlotLabel = GA_O(9, 10),
        kBmpDialogFrame = 5,
        // cTSWinText's text interface, after its cTSWin part
        kOffTextIface = Win::kSize, kTextFit = 0, kTextSetFlag = 3, kFlagPassMouse = 1,
    };
    inline void *Mgr() { return Call<void *>(A::cTSFrameWork_CtrlMgr); }
#if GAME_CC
    inline cTSBuffer *DialogFrame() { return VCall<cTSBuffer *>(Mgr(), kSlotSystemBMP, (unsigned)kBmpDialogFrame); }
#else
    // Legacy: the control manager hands out its cTSBufferRef
    inline cTSBuffer *DialogFrame()
    {
        cTSBuffer **pp = VCall<cTSBuffer **>(Mgr(), kSlotSystemBMP, (unsigned)kBmpDialogFrame);
        return pp ? *pp : 0;
    }
#endif
}

// a standard dialog label (the message box's text), sized to its text; clicks pass to the popup
static cTSWin *NewLabel(cTSWin *pParent, const char *psz)
{
    ExeString s(psz);
    cTSWin *p = VCall<cTSWin *>(Ctl::Mgr(), Ctl::kSlotLabel, 0, &s);
    if (!p)
        return 0;
    void *t = (char *)p + Ctl::kOffTextIface;
    VCall<void>(t, Ctl::kTextSetFlag, (int)Ctl::kFlagPassMouse, true);
    if (!Win::ChildAdd(pParent, p))
        return 0;
    VCall<void>(t, Ctl::kTextFit);
    return p;
}

static void SetLabel(cTSWin *p, const char *psz)
{
    Win::SetCaption(p, psz);
    VCall<void>((char *)p + Ctl::kOffTextIface, Ctl::kTextFit);
}

// a standard dialog push button (the message box's OK / Cancel art), sized by the game to its caption in the
// buttons' full-size font
static cTSWin *NewPushButton(cTSWin *pParent, const char *psz)
{
    ExeString s(psz);
    cTSWin *p = VCall<cTSWin *>(Ctl::Mgr(), Ctl::kSlotPushBtn, 0, &s);
    if (!p)
        return 0;
    if (!Win::ChildAdd(pParent, p))
        return 0;
    return p;
}

// a pair of buttons made as wide as the wider one, as the message box does with its buttons (a narrower width would
// make the game draw the longer caption in a smaller font)
static long SameWidth(cTSWin *a, cTSWin *b)
{
    long w = 0;
    if (a && Win::W(a) > w)
        w = Win::W(a);
    if (b && Win::W(b) > w)
        w = Win::W(b);
    if (a)
        Win::SetArea(a, 0, 0, w, Win::H(a));
    if (b)
        Win::SetArea(b, 0, 0, w, Win::H(b));
    return w;
}

static const unsigned long kModsHolderId = 0x4D4F4401;  // the "Mods" button's holder in the Options panel
static const unsigned long kPopupId = 0x4D4F4402;

struct RowCtl { cTSWin *pLabel, *pCheck, *pLeft, *pValue, *pRight; };
struct Popup
{
    cTSWin *pWin;
    cTSWin *pTitle, *pEmpty, *pOk, *pCancel, *pBack, *pNext, *pPage;
    RowCtl rows[kRows];
    long nRowH, nTop, nCtlX, nFootY, nArrowW, nPageW, nOkW, nPushH;
};
static Popup s_Popup;

static const long kPopupW = 440, kMargin = 22, kArrowW = 44, kValueW = 64, kBtnGap = 8;

static void *s_aPopupVtbl[1 + Win::kMaxSlotCount];
static void *s_aHolderVtbl[1 + Win::kMaxSlotCount];
static void *s_pOrigDtor;

static void ClosePopup()
{
    cTSWin *w = s_Popup.pWin;
    if (!w || !Win::Visible(w))
        return;
    Win::Show(w, false);
    if (cTSWin *p = Win::Parent(w))
        Win::InvalidateAll(p);                          // the lot view paints over where the popup was
}

static void Refresh()
{
    Popup &P = s_Popup;
    if (!P.pWin)
        return;
    if (s_nPage >= (int)s_Pages.size())
        s_nPage = (int)s_Pages.size() - 1;
    if (s_nPage < 0)
        s_nPage = 0;
    static const std::vector<Row> s_NoRows;
    const std::vector<Row> &page = s_Pages.empty() ? s_NoRows : s_Pages[s_nPage];
    if (P.pTitle)
    {
        SetLabel(P.pTitle, s_Title.c_str());
        Win::Move(P.pTitle, (kPopupW - Win::W(P.pTitle)) / 2, 16);
    }
    for (int i = 0; i < kRows; i++)
    {
        RowCtl &c = P.rows[i];
        long y = P.nTop + i * P.nRowH;
        bool bRow = i < (int)page.size();
        const EditOpt *o = bRow && page[i].nOpt >= 0 ? &s_Opts[page[i].nOpt] : 0;
        if (c.pLabel)
        {
            Win::Show(c.pLabel, bRow);
            if (bRow)
            {
                SetLabel(c.pLabel, o ? o->label.c_str() : page[i].header.c_str());
                long x = kMargin + (o && s_bHeaders ? 16 : 0);
                long w = Win::W(c.pLabel);
                if (o && x + w > P.nCtlX - 6)
                    w = P.nCtlX - 6 - x;
                long h = Win::H(c.pLabel);
                Win::SetArea(c.pLabel, x, y + (P.nRowH - h) / 2, x + w, y + (P.nRowH - h) / 2 + h);
                Win::SetToolTip(c.pLabel, o ? o->help.c_str() : "");
            }
        }
        bool bCheck = o && o->type == SIMSMOD_OPT_BOOL;
        bool bValue = o && o->type != SIMSMOD_OPT_BOOL;
        if (c.pCheck)
        {
            Win::Show(c.pCheck, bCheck);
            if (bCheck)
            {
                Win::Move(c.pCheck, P.nCtlX + P.nArrowW + (kValueW - Win::W(c.pCheck)) / 2, y + (P.nRowH - Win::H(c.pCheck)) / 2);
                ThisCall<void>(A::cTSWinCheck__SetChecked, c.pCheck, o->cur != 0);
            }
        }
        if (c.pLeft)
        {
            Win::Show(c.pLeft, bValue);
            Win::Move(c.pLeft, P.nCtlX, y + (P.nRowH - Win::H(c.pLeft)) / 2);
        }
        if (c.pRight)
        {
            Win::Show(c.pRight, bValue);
            Win::Move(c.pRight, P.nCtlX + P.nArrowW + kValueW, y + (P.nRowH - Win::H(c.pRight)) / 2);
        }
        if (c.pValue)
        {
            Win::Show(c.pValue, bValue);
            if (bValue)
            {
                char sz[128];
                ValueText(*o, sz, sizeof sz);
                SetLabel(c.pValue, sz);
                long w = Win::W(c.pValue) < kValueW ? Win::W(c.pValue) : kValueW, h = Win::H(c.pValue);
                long x = P.nCtlX + P.nArrowW + (kValueW - w) / 2;
                Win::SetArea(c.pValue, x, y + (P.nRowH - h) / 2, x + w, y + (P.nRowH - h) / 2 + h);
            }
        }
    }
    bool bPages = s_Pages.size() > 1;
    if (P.pEmpty)
        Win::Show(P.pEmpty, s_Opts.empty());
    if (P.pBack)
        Win::Show(P.pBack, bPages && s_nPage > 0);
    if (P.pNext)
        Win::Show(P.pNext, bPages && s_nPage + 1 < (int)s_Pages.size());
    if (P.pPage)
    {
        Win::Show(P.pPage, bPages);
        char sz[32];
        _snprintf_s(sz, sizeof sz, _TRUNCATE, "%d / %d", s_nPage + 1, (int)s_Pages.size());
        SetLabel(P.pPage, sz);
        long x = kMargin + P.nPageW + (P.nPageW + 2 * kBtnGap - Win::W(P.pPage)) / 2;
        Win::Move(P.pPage, x, P.nFootY + 4);
    }
    Win::InvalidateAll(P.pWin);
}

static void ApplyAndClose()
{
    int nChanged = 0;
    for (const EditOpt &o : s_Opts)
        if (o.cur != o.orig)
        {
            bool b = s_api->SetOption(o.mod.c_str(), o.key.c_str(), o.cur);
            Log("OK: %s.%s %d -> %d%s", o.mod.c_str(), o.key.c_str(), o.orig, o.cur, b ? "" : " (not registered any more)");
            nChanged++;
        }
    Log("popup closed with OK, %d option(s) changed", nChanged);
    ClosePopup();
}

static bool __fastcall Popup_TSOnCommand(cTSWin *w, void *, unsigned long nCommand, unsigned long nParam)
{
    Popup &P = s_Popup;
    cTSWin *pSender = (cTSWin *)nParam;
    if (w != P.pWin || !pSender)
        return true;
    const std::vector<Row> *pPage = s_nPage < (int)s_Pages.size() ? &s_Pages[s_nPage] : 0;
    if (nCommand == 28)                                 // a check box toggled
    {
        for (int i = 0; pPage && i < kRows && i < (int)pPage->size(); i++)
            if (P.rows[i].pCheck == pSender && (*pPage)[i].nOpt >= 0)
                s_Opts[(*pPage)[i].nOpt].cur = ThisCall<bool>(A::cTSWinCheck__GetState, pSender) ? 1 : 0;
        return true;
    }
    if (nCommand != 1)                                  // anything but a click
        return true;
    if (pSender == P.pOk)
        ApplyAndClose();
    else if (pSender == P.pCancel)
    {
        Log("popup closed with Cancel");
        ClosePopup();
    }
    else if (pSender == P.pNext || pSender == P.pBack)
    {
        s_nPage += pSender == P.pNext ? 1 : -1;
        Refresh();
    }
    else
        for (int i = 0; pPage && i < kRows && i < (int)pPage->size(); i++)
        {
            RowCtl &c = P.rows[i];
            int nOpt = (*pPage)[i].nOpt;
            if (nOpt < 0 || (pSender != c.pLeft && pSender != c.pRight))
                continue;
            Adjust(s_Opts[nOpt], pSender == c.pLeft ? -1 : 1);
            Refresh();
            break;
        }
    return true;
}

// the popup takes every mouse event that reaches it (clicks between its controls do not fall through to the lot)
static bool __fastcall Popup_Mouse(cTSWin *, void *, long, long, unsigned long) { return true; }

#if !GAME_CC
// Legacy: the popup is allocated as large as a cTSWinMsgBox and holds the frame art where the message box keeps its
// m_hBackdropImage; the message box's own TSPaint, which reads only that and the draw rect, draws the frame
static const unsigned kPopupAllocSize = 0x188, kOffMsgBoxFrame = 0x174;
static bool __fastcall Popup_TSPaint(cTSWin *w, void *, bool bParentPainted)
{
    Field<cTSBuffer *>(w, kOffMsgBoxFrame) = Ctl::DialogFrame();
    if (!Field<cTSBuffer *>(w, kOffMsgBoxFrame))
        return true;
    return ThisCall<bool>(A::cTSWinMsgBox__TSPaint, w, bParentPainted);
}
#else
static const unsigned kPopupAllocSize = Win::kSize;
// the background: the dialog frame art as the message boxes draw it (corners a third of the art each, edges and middle
// stretched); a plain fill only if the art is missing
static bool __fastcall Popup_TSPaint(cTSWin *w, void *, bool)
{
    cTSBuffer *b = Field<cTSBuffer *>(w, Win::kOffBuffer);
    if (!b)
        return true;
    cTSBuffer *pFrame = Ctl::DialogFrame();
    if (pFrame)
    {
        if (VCall<bool>(b, 8, 0x10))
        {
            cTSRect rcCorner = Buf::Bounds(pFrame);
            rcCorner.right /= 3;
            rcCorner.bottom /= 3;
            VCall<bool>(b, 48, pFrame, &rcCorner, &Win::Draw(w), 1);       // BlitThreePart
            VCall<bool>(b, 9, 0x10);
        }
        return true;
    }
    if (!Buf::Lock(b))
        return true;
    unsigned short *pBits = (unsigned short *)Buf::Bits(b);
    if (pBits)
    {
        const cTSRect &rc = Win::Draw(w), &rb = Buf::Bounds(b);
        unsigned short c = Buf::Color(b, 40, 62, 112);
        int nPitch = Buf::Pitch(b) / 2;
        for (long y = rc.top > rb.top ? rc.top : rb.top; y < rc.bottom && y < rb.bottom; y++)
            for (long x = rc.left > rb.left ? rc.left : rb.left; x < rc.right && x < rb.right; x++)
                pBits[y * nPitch + x] = c;
    }
    Buf::Unlock(b);
    return true;
}
#endif

// the lot view (or whatever holds the popup) deleted it with its children
static void *__fastcall Popup_Dtor(cTSWin *w, void *, unsigned nFlags)
{
    if (w == s_Popup.pWin)
    {
        Log("popup window deleted by its parent");
        memset(&s_Popup, 0, sizeof s_Popup);
    }
    return ((void *(__thiscall *)(cTSWin *, unsigned))s_pOrigDtor)(w, nFlags);
}

// a new cTSWin from the exe's constructor and heap with vtable pVtbl (filled from cTSWin's on first use)
static cTSWin *NewWin(void **pVtbl, void (*fill)(void **), size_t nSize = Win::kSize)
{
    void *p = Call<void *>(A::operator_new, nSize);
    if (!p)
        return 0;
    memset(p, 0, nSize);
    ThisCall<void>(A::cTSWin__cTSWin, p);
    if (!pVtbl[1])
    {
        memcpy(pVtbl, *(void ***)p - 1, sizeof(void *) * (1 + Win::kSlotCount));   // the RTTI pointer too
        fill(pVtbl + 1);
    }
    *(void ***)p = pVtbl + 1;
    return p;
}

static void FillPopupVtbl(void **v)
{
    s_pOrigDtor = v[Win::kSlotDtor];
    v[Win::kSlotDtor] = (void *)&Popup_Dtor;
    v[Win::kSlotPaint] = (void *)&Popup_TSPaint;
    v[Win::kSlotCommand] = (void *)&Popup_TSOnCommand;
    const int aMouse[] = { Win::kSlotMouseDownL, Win::kSlotMouseDownR, Win::kSlotMouseDoubleL, Win::kSlotMouseDoubleR,
                           Win::kSlotMouseUpL, Win::kSlotMouseUpR, Win::kSlotMouseMove, Win::kSlotMouseWheel };
    for (int n : aMouse)
        v[n] = (void *)&Popup_Mouse;
}

// The popup is as tall as its fullest page needs (nRows rows, at least one for the empty message): the footer buttons
// sit under the last row
static void FitToRows(int nRows)
{
    Popup &P = s_Popup;
    if (nRows < 1)
        nRows = 1;
    if (nRows > kRows)
        nRows = kRows;
    P.nFootY = P.nTop + nRows * P.nRowH + 12;
    if (P.pBack)
        Win::Move(P.pBack, kMargin, P.nFootY);
    if (P.pNext)
        Win::Move(P.pNext, kMargin + 2 * P.nPageW + 2 * kBtnGap, P.nFootY);
    if (P.pCancel)
        Win::Move(P.pCancel, kPopupW - kMargin - P.nOkW, P.nFootY);
    if (P.pOk)
        Win::Move(P.pOk, kPopupW - kMargin - 2 * P.nOkW - kBtnGap, P.nFootY);
    Win::SetArea(P.pWin, Win::Area(P.pWin).left, Win::Area(P.pWin).top, Win::Area(P.pWin).left + kPopupW,
                 Win::Area(P.pWin).top + P.nFootY + P.nPushH + 18);
}

static bool BuildPopup(cTSWin *pParent)
{
    Popup &P = s_Popup;
    memset(&P, 0, sizeof P);
    cTSWin *w = NewWin(s_aPopupVtbl, FillPopupVtbl, kPopupAllocSize);
    if (!w)
        return false;
    Field<unsigned long>(w, Win::kOffWinId) = kPopupId;
    P.pWin = w;
    Win::SetArea(w, 0, 0, kPopupW, 200);
    Win::Show(w, false);
    if (!Win::ChildAdd(pParent, w))
    {
        Log("could not add the popup to its parent window");
        P.pWin = 0;
        return false;
    }
    P.pTitle = NewLabel(w, "Mod options");
    long nTitleH = P.pTitle ? Win::H(P.pTitle) : 14;
    if (P.pTitle)
        Win::Move(P.pTitle, (kPopupW - Win::W(P.pTitle)) / 2, 16);
    long nLabelH = 14, nCheckH = 16, nBtnH = 22, nArrowW = kArrowW;
    for (int i = 0; i < kRows; i++)
    {
        RowCtl &c = P.rows[i];
        c.pLabel = NewLabel(w, "Xy");
        if (c.pLabel)
            nLabelH = Win::H(c.pLabel);
        c.pCheck = NewOptionsCheck(w, kImgOptionsCheckbox);
        if (c.pCheck)
            nCheckH = Win::H(c.pCheck);
        c.pLeft = NewArrowButton(w, kImgDialogPrevious);
        if (c.pLeft)
            nBtnH = Win::H(c.pLeft), nArrowW = Win::W(c.pLeft);
        c.pValue = NewLabel(w, "0");
        c.pRight = NewArrowButton(w, kImgDialogNext);
    }
    P.nRowH = (nLabelH > nCheckH ? nLabelH : nCheckH);
    if (nBtnH > P.nRowH)
        P.nRowH = nBtnH;
    P.nRowH += 4;
    P.nTop = 16 + nTitleH + 12;
    P.nArrowW = nArrowW;
    P.nCtlX = kPopupW - kMargin - (2 * nArrowW + kValueW);
    P.pEmpty = NewLabel(w, "No mod has options to set.");
    if (P.pEmpty)
        Win::Move(P.pEmpty, (kPopupW - Win::W(P.pEmpty)) / 2, P.nTop + P.nRowH);
    // Back [page] Next on the left, OK Cancel on the right; each pair as wide as its wider caption needs
    P.pBack = NewPushButton(w, "Back");
    P.pNext = NewPushButton(w, "Next");
    P.pOk = NewPushButton(w, "OK");
    P.pCancel = NewPushButton(w, "Cancel");
    P.pPage = NewLabel(w, "1 / 1");
    P.nPushH = P.pOk ? Win::H(P.pOk) : 22;
    P.nPageW = SameWidth(P.pBack, P.pNext);
    P.nOkW = SameWidth(P.pOk, P.pCancel);
    FitToRows(kRows);
    Log("popup built: %ld px wide, up to %d rows of %ld px (label %ld, check box %ld, arrow %ld px), OK / Cancel %ld px wide, frame art %s",
        kPopupW, kRows, P.nRowH, nLabelH, nCheckH, nBtnH, P.nOkW, Ctl::DialogFrame() ? "found" : "MISSING (plain fill)");
    return P.pOk && P.pCancel;
}

// The popup sits on the lot view, as the game's own popups do (the window it is shown over); without one, on the top
// window above the Options panel.
static void OpenPopup(cTSWin *pPanel)
{
    void *pApp = Global<void *>(A::g_pSimsApp);
    cTSWin *pParent = pApp ? Field<cTSWin *>(pApp, GA_O(0x8C, 0x84)) : 0;
    if (!pParent)
        for (pParent = pPanel; Win::Parent(pParent); pParent = Win::Parent(pParent)) {}
    if (s_Popup.pWin && Win::Parent(s_Popup.pWin) != pParent)
    {
        cTSWin *pOld = Win::Parent(s_Popup.pWin);
        Win::Show(s_Popup.pWin, false);
        if (pOld)
            Win::ChildRemove(pOld, s_Popup.pWin);
        Win::ChildAdd(pParent, s_Popup.pWin);
        Log("popup moved to a new parent window");
    }
    if (!s_Popup.pWin && !BuildPopup(pParent))
        return;
    // as many rows as fit in the window under the title, with the footer and 16 px above and below the popup
    {
        const Popup &P = s_Popup;
        long nSpare = Win::H(pParent) - 2 * 16 - P.nTop - (12 + P.nPushH + 18);
        int nFit = P.nRowH > 0 ? (int)(nSpare / P.nRowH) : kMinRows;
        s_nRowsPerPage = nFit < kMinRows ? kMinRows : (nFit > kRows ? kRows : nFit);
    }
    LoadOptions();
    int nRows = 0;
    for (const std::vector<Row> &page : s_Pages)
        if ((int)page.size() > nRows)
            nRows = (int)page.size();
    FitToRows(s_Opts.empty() ? 2 : nRows);
    Log("popup opened: %d option(s) on %d page(s), %d row(s) high (up to %d fit)", (int)s_Opts.size(), (int)s_Pages.size(), nRows,
        s_nRowsPerPage);
    cTSWin *w = s_Popup.pWin;
    long x = (Win::W(pParent) - Win::W(w)) / 2, y = (Win::H(pParent) - Win::H(w)) / 2;
    Win::Move(w, x < 0 ? 0 : x, y < 0 ? 0 : y);
    Refresh();
    Win::Show(w, true);
    VCall<bool>(w, Win::kSlotPullToFront);
    Win::InvalidateAll(w);
}

// ---- the "Mods" button in the Options panel --------------------------------------------------------------------------

// the holder's command handler: the button's click (the Options panel's own handler never sees it)
static bool __fastcall Holder_TSOnCommand(cTSWin *w, void *, unsigned long nCommand, unsigned long nParam)
{
    if (nCommand == 1 && nParam)
    {
        cTSWin *pPanel = Win::Parent(w);
        if (pPanel)
            OpenPopup(pPanel);
    }
    return true;
}
static void FillHolderVtbl(void **v) { v[Win::kSlotCommand] = (void *)&Holder_TSOnCommand; }

// where the button goes in the panel (panel coordinates): see AddModsButton
static long s_nBtnX = -1, s_nBtnY = -1;

static void AddModsButton(cTSWin *pPanel)
{
    if (!pPanel || Win::Child(pPanel, kModsHolderId))
        return;
    cTSWin *pHolder = NewWin(s_aHolderVtbl, FillHolderVtbl);
    if (!pHolder)
        return;
    Field<unsigned long>(pHolder, Win::kOffWinId) = kModsHolderId;
    cITSFont *pFont = Font::BySize(9);
    long w = Font::Width(pFont, "Mods") + 6, h = Font::Height(pFont);
    if (h > 15)
        h = 15;                                         // the strip under the Play page's last row is 15 px high
    // the bottom right corner of the panel: below and right of every tab page's controls (Graphics, Sound, Play)
    long x = s_nBtnX >= 0 ? s_nBtnX : Win::W(pPanel) - w - 2;
    long y = s_nBtnY >= 0 ? s_nBtnY : Win::H(pPanel) - h;
    Win::SetArea(pHolder, x, y, x + w, y + h);
    if (!Win::ChildAdd(pPanel, pHolder))
    {
        Log("could not add the Mods button to the Options panel");
        return;
    }
    cTSWin *pBtn = NewButton(pHolder, "Mods", pFont, 1);
    if (!pBtn)
        return;
    Win::SetArea(pBtn, 0, 0, w, h);
    Win::SetToolTip(pBtn, "Options of the installed mods");
    Log("Mods button added to the Options panel at %ld,%ld (panel %ldx%ld)", x, y, Win::W(pPanel), Win::H(pPanel));
}

// cWinOptions::Init: the panel's controls, then the Mods button
static bool(__thiscall *o_OptionsInit)(cTSWin *);
static bool __fastcall W_OptionsInit(cTSWin *pPanel, void *)
{
    bool r = o_OptionsInit(pPanel);
    if (r)
        AddModsButton(pPanel);
    return r;
}

// ---- start -----------------------------------------------------------------------------------------------------------

static const GenSig *FindSig(unsigned va)
{
    for (const GenSig &s : g_GenSigs)
        if (s.va == va)
            return &s;
    return 0;
}

extern "C" __declspec(dllexport) int __cdecl SimsMod_Init(const SimsLoaderApi *api)
{
    if (api->version != SIMSMOD_API_VERSION)
        return 1;
    s_api = api;
    s_exeBase = api->exeBase;
    if (!SimsMod_HasOptions(api))
    {
        Log("this loader has no mod options (update winmm.dll): the mod is off");
        return 2;
    }
    int nBad = 0;
    for (const GenSig &s : g_GenSigs)
    {
        char why[160] = "";
        if (!api->SigCheck(&s.sig, why, sizeof why))
        {
            Log("0x%06x: SIGNATURE MISMATCH (%s)", s.va, why);
            ++nBad;
        }
    }
    if (nBad)
    {
        Log("%d function(s) do not match this Sims.exe: nothing patched, the mod is off", nBad);
        return 3;
    }
    if (!api->Detour("cWinOptions__Init", &FindSig(A::cWinOptions__Init)->sig, (void *)&W_OptionsInit, (void **)&o_OptionsInit)
        || !o_OptionsInit)
    {
        Log("cWinOptions::Init: detour failed");
        return 4;
    }
    Log("ready (%d options registered so far)", api->OptionCount());
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
        DisableThreadLibraryCalls(hinst);
    return TRUE;
}
