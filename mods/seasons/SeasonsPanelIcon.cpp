// SeasonsPanelIcon.cpp - the season icon in the control panel puck, at the right end of the funds / friend count slot
// (cWinViewControl).
//
// Layout: the icon (11x11, the size of the friend-count smiley in the panel art) takes the right end of the funds slot,
// and the funds and friend count buttons move left by the icon's width plus a 3 px gap. Both are right-aligned captions,
// so the shift is measured from the real button rects and the captions' real widths (every language font). If the
// friend count would run into the smiley, the icon is not shown at all. Shown on lots whose ground follows the seasons,
// while the funds are shown. Hidden, the funds and friend count are back at their original places.
// Art: drawn procedurally (sun, leaf, snowflake, blossom; no Maxis pixels), premultiplied alpha. Tooltip: the season's
// name (every game language: SeasonsText). A click shows the calendar.
//
// The icon window is a cTSWin built by the exe's own constructor; its vtable is a copy of cTSWin's with TSPaint and
// TSOnMouseDownL replaced, and the icon's state follows the cTSWin part in the same block. 2003: the panel paints in
// software, so the icon's coverage is blended in the text green straight into the panel's 16-bit buffer.
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "Seasons.h"
#include "SeasonsHooks.h"

// ---- the game's window classes (cTSWin 296 bytes, its vtable 98 slots; 2003: 212 bytes, 103 slots) -------------------

namespace ga
{
    class cITSFont
    {
    public:
        long TSCharHeight() { return VCall<long>(this, 22); }
        long GetStringWidth(const char *p, unsigned long n) { return VCall<long>(this, 26, p, n); }
        void GetCharDims(unsigned long ch, cTSRect *pOut) { VCall<void>(this, 29, ch, pOut); }
    };
    class cTSWin
    {
    public:
        enum { kSize = GA_O(0x128, 0xD4), kSlotCount = GA_O(98, 103), kSlotChildAdd = 8, kSlotSetArea = 24, kSlotGetFlag = 35,
               kSlotShowWindow = 37, kSlotHideWindow = 38, kSlotTSOnMouseDownL = GA_O(55, 57), kSlotTSPaint = GA_O(87, 89),
               kSlotInvalidateSelf = GA_O(88, 90) };
        enum { kWinFlag_Visible = 0x1 };
        union
        {
            GA_F0(void **, m_vptr) GA_F(0x08, unsigned long, m_nWinId) GA_F(0x1C, cTSRect, m_rcDraw)
            GA_F(GA_O(0x50, 0x4C), GameString, m_strCaption) GA_F(GA_O(0xD4, 0x7C), cTSRect, m_rcArea)
#if GAME_CC
            GA_F(0x5C, cTSBuffer *, m_pBuffer)          // 2003: the buffer the window paints into
#endif
        };
        cTSWin() = delete;
        cTSWin *GetChildWindowFromID(unsigned long n) { return ThisCall<cTSWin *>(A::cTSWin__GetChildWindowFromID, this, n); }
        bool ChildAdd(cTSWin *p) { return VCall<bool>(this, kSlotChildAdd, p); }
        void SetArea(long l, long t, long r, long b) { VCall<void>(this, kSlotSetArea, l, t, r, b); }
        bool GetFlag(int n) { return VCall<bool>(this, kSlotGetFlag, n); }
        void ShowWindow() { VCall<void>(this, kSlotShowWindow); }
        void HideWindow() { VCall<void>(this, kSlotHideWindow); }
        void InvalidateSelf() { VCall<void>(this, kSlotInvalidateSelf); }
        void SetToolTipsText(const cTSString &s) { ThisCall<void>(A::cTSWin__SetToolTipsText, this, &s); }
#if GAME_CC
        void TSWinMoveTo(const cTSPoint &pt) { ThisCall<void>(A::cTSWin__TSWinMoveTo, this, pt); }   // 2003: by value
#else
        void TSWinMoveTo(const cTSPoint &pt) { ThisCall<void>(A::cTSWin__TSWinMoveTo, this, &pt); }
#endif
    };
    class cTSWinBtn : public cTSWin
    {
    public:
        cITSFont *GetFont() { return ThisCall<cITSFont *>(A::cTSWinBtn__GetFont, this); }
    };
}

// ---- the four icons, drawn procedurally: 11x11 each, B8G8R8A8 -------------------------------------------------------
static const int kSeasonIconSize = 11;

static float IconClamp01(float f) { return f < 0.0f ? 0.0f : (f > 1.0f ? 1.0f : f); }

// distance from p to the segment a-b
static float IconSegDist(float px, float py, float ax, float ay, float bx, float by)
{
    float vx = bx - ax, vy = by - ay, wx = px - ax, wy = py - ay;
    float t = IconClamp01((wx * vx + wy * vy) / (vx * vx + vy * vy));
    float dx = wx - vx * t, dy = wy - vy * t;
    return sqrtf(dx * dx + dy * dy);
}

// each icon is a silhouette in the panel's text green (cWinViewControl's funds / friend digits, RGB 41, 230, 94), with
// inner details cut out as holes (leaf vein, blossom heart) so the shapes still read at 11 px. Coverage 0/1 per sample.
static const float kIconTextR = 41.0f / 255.0f, kIconTextG = 230.0f / 255.0f, kIconTextB = 94.0f / 255.0f;

static bool SeasonIconMask(int nSeason, float x, float y)
{
    const float cx = 5.5f, cy = 5.5f;
    float dx = x - cx, dy = y - cy;
    float d = sqrtf(dx * dx + dy * dy);
    switch (nSeason)
    {
    case 0:     // summer: a sun, a disc and eight rays with a clear gap between them
    {
        if (d < 2.7f)
            return true;
        for (int i = 0; i < 8; i++)
        {
            float a = (float)i * 0.785398f;
            float ux = cosf(a), uy = sinf(a);
            float fLen = (i & 1) ? 4.7f : 5.4f;
            if (IconSegDist(x, y, cx + ux * 3.8f, cy + uy * 3.8f, cx + ux * fLen, cy + uy * fLen) < 0.6f)
                return true;
        }
        return false;
    }
    case 1:     // autumn: a leaf with its vein cut out, and the stem
    {
        const float ax = 2.6f, ay = 8.4f, bx = 9.4f, by = 1.6f;
        if (IconSegDist(x, y, ax, ay, 1.0f, 10.2f) < 0.6f)
            return true;
        float mx = (ax + bx) * 0.5f, my = (ay + by) * 0.5f;
        float lx = bx - ax, ly = by - ay;
        float fL = sqrtf(lx * lx + ly * ly);
        float ux = lx / fL, uy = ly / fL, nx = -uy, ny = ux;
        float h = fL * 0.5f, w = 3.0f;
        float r0 = (h * h - w * w) / (2.0f * w), R = r0 + w;
        float px = x - mx, py = y - my;
        float sl = px * ux + py * uy, t = px * nx + py * ny;
        float d1 = sqrtf(sl * sl + (t - r0) * (t - r0)), d2 = sqrtf(sl * sl + (t + r0) * (t + r0));
        if (!(d1 < R && d2 < R))
            return false;
        if (fabsf(t) < 0.4f && sl > -h + 1.0f && sl < h - 1.6f)
            return false;                                                   // the vein
        return true;
    }
    case 2:     // winter: a six-armed snowflake
    {
        for (int i = 0; i < 6; i++)
        {
            float a = -1.570796f + (float)i * 1.047198f;
            float ux = cosf(a), uy = sinf(a);
            if (IconSegDist(x, y, cx, cy, cx + ux * 5.1f, cy + uy * 5.1f) < 0.55f)
                return true;
            float bx0 = cx + ux * 3.0f, by0 = cy + uy * 3.0f;
            for (int sgn = -1; sgn <= 1; sgn += 2)
            {
                float b = a + (float)sgn * 0.85f;
                if (IconSegDist(x, y, bx0, by0, bx0 + cosf(b) * 1.7f, by0 + sinf(b) * 1.7f) < 0.5f)
                    return true;
            }
        }
        return false;
    }
    case 3:     // spring: a five-petal blossom with its heart cut out
    {
        if (d < 1.0f)
            return false;
        float fAng = atan2f(dy, dx);
        for (int i = 0; i < 5; i++)                                         // thin notches between the petals
        {
            float m = -1.570796f + ((float)i + 0.5f) * 1.256637f;
            float dd = fabsf(fmodf(fAng - m + 3.141593f + 6.283185f, 6.283185f) - 3.141593f);
            if (dd * d < 0.45f && d > 1.5f)
                return false;
        }
        for (int i = 0; i < 5; i++)
        {
            float a = -1.570796f + (float)i * 1.256637f;
            float px = cx + cosf(a) * 3.1f, py = cy + sinf(a) * 3.1f;
            if (sqrtf((x - px) * (x - px) + (y - py) * (y - py)) < 1.95f)
                return true;
        }
        return false;
    }
    }
    return false;
}

// the icon of nSeason, 4x4 supersampled, into pOut (rows nStride pixels apart), B8G8R8A8 with premultiplied colour
static void PaintSeasonIcon(int nSeason, unsigned int *pOut, int nStride)
{
    const int kSub = 4;
    const float kInv = 1.0f / (float)(kSub * kSub);
    for (int y = 0; y < kSeasonIconSize; y++)
        for (int x = 0; x < kSeasonIconSize; x++)
        {
            float a = 0;
            for (int sy = 0; sy < kSub; sy++)
                for (int sx = 0; sx < kSub; sx++)
                    if (SeasonIconMask(nSeason, (float)x + ((float)sx + 0.5f) / kSub, (float)y + ((float)sy + 0.5f) / kSub))
                        a += 1.0f;
            a = IconClamp01(a * kInv);
            unsigned int nA = (unsigned int)(a * 255.0f + 0.5f);
            unsigned int nR = (unsigned int)(kIconTextR * a * 255.0f + 0.5f);
            unsigned int nG = (unsigned int)(kIconTextG * a * 255.0f + 0.5f);
            unsigned int nB = (unsigned int)(kIconTextB * a * 255.0f + 0.5f);
            pOut[y * nStride + x] = (nA << 24) | (nR << 16) | (nG << 8) | nB;
        }
}

#if GAME_CC
// ---- 2003: the icons' coverage (0..255 per pixel), blended in the text green into the panel buffer ----------------
static unsigned char g_aSeasonIconCover[kSeasonCount][kSeasonIconSize * kSeasonIconSize];
static bool g_bSeasonIconCoverBuilt;

static const unsigned char *SeasonIconCover(int nSeason)
{
    if (!g_bSeasonIconCoverBuilt)
    {
        g_bSeasonIconCoverBuilt = true;
        static unsigned int s_aPixels[kSeasonIconSize * kSeasonIconSize];
        for (int n = 0; n < kSeasonCount; n++)
        {
            PaintSeasonIcon(n, s_aPixels, kSeasonIconSize);
            for (int i = 0; i < kSeasonIconSize * kSeasonIconSize; i++)
                g_aSeasonIconCover[n][i] = (unsigned char)(s_aPixels[i] >> 24);
        }
    }
    return g_aSeasonIconCover[nSeason];
}

static void BlendSeasonIcon(cTSBuffer *pBuf, int nSeason, long nLeft, long nTop)
{
    if (!pBuf || !pBuf->Lock(kTSLockPixels))
        return;
    unsigned short *pBits = (unsigned short *)pBuf->GetBits();
    int nPitch = pBuf->GetPitch() / 2;
    bool b565 = pBuf->Is565();
    const unsigned char *pCover = SeasonIconCover(nSeason);
    int r = (int)(kIconTextR * 255.0f + 0.5f), g = (int)(kIconTextG * 255.0f + 0.5f), b = (int)(kIconTextB * 255.0f + 0.5f);
    for (int y = 0; pBits && y < kSeasonIconSize; y++)
        for (int x = 0; x < kSeasonIconSize; x++)
        {
            long px = nLeft + x, py = nTop + y;
            int a = pCover[y * kSeasonIconSize + x];
            if (!a || px < 0 || py < 0 || px >= pBuf->m_rcBounds.right || py >= pBuf->m_rcBounds.bottom)
                continue;
            a += a >> 7;                                // 0..256
            unsigned short *p = pBits + py * nPitch + px;
            int pr, pg, pb;
            if (b565)
            {
                pr = (*p >> 11) & 31; pg = (*p >> 5) & 63; pb = *p & 31;
                pr += (((r >> 3) - pr) * a) >> 8; pg += (((g >> 2) - pg) * a) >> 8; pb += (((b >> 3) - pb) * a) >> 8;
                *p = (unsigned short)((pr << 11) | (pg << 5) | pb);
            }
            else
            {
                pr = (*p >> 10) & 31; pg = (*p >> 5) & 31; pb = *p & 31;
                pr += (((r >> 3) - pr) * a) >> 8; pg += (((g >> 3) - pg) * a) >> 8; pb += (((b >> 3) - pb) * a) >> 8;
                *p = (unsigned short)((pr << 10) | (pg << 5) | pb);
            }
        }
    pBuf->Unlock(kTSLockPixels);
}
#else
// ---- the strip texture: the four icons side by side, in eSeason order ------------------------------------------------

static cTSBufferRef *g_phSeasonIcons;
static bool g_bSeasonIconsTried;
static unsigned int s_aIconPixels[kSeasonIconSize * kSeasonIconSize * kSeasonCount];

static ImageRes *SeasonIconStrip()
{
    if (!g_bSeasonIconsTried)
    {
        g_bSeasonIconsTried = true;
        for (int n = 0; n < kSeasonCount; n++)
            PaintSeasonIcon(n, s_aIconPixels + n * kSeasonIconSize, kSeasonIconSize * kSeasonCount);
        ImageDataSrc src = {};
        src.m_nKind = 1;
        src.m_nWidth = kSeasonIconSize * kSeasonCount;
        src.m_nHeight = kSeasonIconSize;
        src.m_nRowPitch = kSeasonIconSize * kSeasonCount * 4;
        src.m_nFormat = 44;                     // VK_FORMAT_B8G8R8A8_UNORM
        src.m_fnDecode = [](const ImageDataSrc &, std::byte *pDst, const TexLoadOptions &)
        {
            memcpy(pDst, s_aIconPixels, sizeof(s_aIconPixels));
        };
        TexLoadOptions opts;
        opts.m_nSamplerIndex = 0;               // nearest: drawn 1:1
        g_phSeasonIcons = new cTSBufferRef(Texture_LoadWithDecoder(Graphics_GetCurrentTarget(), &src, &opts));
    }
    return g_phSeasonIcons ? g_phSeasonIcons->Get() : 0;
}
#endif

// the game language: Globs::m_nCurrentLanguage (what Legacy's GetLanguage reads), 0 while the settings do not exist yet
// (the loader calls SimsMod_Init that early)
int Seasons_TextLanguage()
{
    cSimsSettings *pSettings = Settings();
    return pSettings ? (int)(unsigned char)pSettings->m_nCurrentLanguage : 0;
}

// ---- the localised texts: the season names (tooltip), the calendar box, the Mods options ---------------------------
// One row per game language (eSimsLanguage8 / Globs::m_nCurrentLanguage: 1 US English .. 20 Korean), each string in
// that language's code page, as the game's own string tables and the objects' translations are stored (SimRE
// StrLanguages: 1252 western, 1250 Polish, 932 Japanese, 936 Simplified / 950 Traditional Chinese, 874 Thai, 949
// Korean), written as octal escapes. Thai joins words with '_' as the official Thai game does (its font skips the '_'
// and breaks lines there). Hebrew and Russian (no Seasons translations) read English. Names and wording follow the
// Seasons Controller's notices (SeasonsController/translations: season names, "<season> weekend", "Halloween",
// "Winter Lights", "season holiday"). Templates: %s a name, %1 / %2 numbers (SeasonsFormat).
struct SeasonsLangText
{
    int nLang;
    const char *aSeason[kSeasonCount];          // the name on its own (tooltip, line 1)
    const char *aSeasonNext[kSeasonCount];      // as the subject of "... begins" (pNextTomorrow / pNextIn)
    const char *aWeekend[kSeasonCount];         // "<season> weekend" inside a sentence
    const char *pTitle, *pDay, *pForced, *pNoController;
    const char *pWeekendToday, *pWeekendTomorrow, *pWeekendIn;                  // %s = aWeekend
    const char *pHolidayToday, *pHolidayTomorrow, *pHolidayIn;                  // a forced day (Make Holiday charm)
    const char *pNoMoreWeekends;
    const char *pHalloweenToday, *pHalloweenTomorrow, *pHalloweenIn;
    const char *pWinterLightsToday, *pWinterLightsTomorrow, *pWinterLightsIn;
    const char *pNextTomorrow, *pNextIn;
    const char *pOptWeather, *pOptWeatherHelp, *pOptLength, *pOptLengthHelp;
    const char *pRotation, *pRotSep;            // the lot's season rotation: %s = aSeason names joined by pRotSep
    // the Mods options "Seasons", "Weekend holidays", "Weather volume" (label, help), the popup's title, and
    // the calendar box's line while the Seasons / the holidays option is off
    const char *pOptSeasons, *pOptSeasonsHelp, *pOptHolidays, *pOptHolidaysHelp, *pOptVolume, *pOptVolumeHelp;
    const char *pOptTitle, *pSeasonsOff, *pHolidaysOff;
    // the Mods option "Autumn leaves" (label, help, its two choices); a row without them reads English
    const char *pOptLeaves, *pOptLeavesHelp, *pLeavesDeadGrass, *pLeavesOrange;
};

static const SeasonsLangText s_aSeasonsText[] = {
    { 1, // en, cp1252
      { "Summer", "Autumn", "Winter", "Spring" },
      { "Summer", "Autumn", "Winter", "Spring" },
      { "summer weekend", "autumn weekend", "winter weekend", "spring weekend" },
      "Calendar",
      "%s, day %1 of %2.",
      " (season set on the thermostat)",
      "Without a Seasons Controller there are no school or work holidays.",
      "It's the %s today: no school or work.",
      "The %s starts tomorrow: no school or work.",
      "The %s starts in %1 days.",
      "It's a season holiday today: no school or work.",
      "A season holiday starts tomorrow: no school or work.",
      "A season holiday starts in %1 days.",
      "No more weekends this season.",
      "Today is Halloween! Trick-or-treaters come calling in the evening.",
      "Tomorrow is Halloween!",
      "Halloween is on the last day of autumn, in %1 days.",
      "Winter Lights today! Decorated homes get carolers in the evening.",
      "Winter Lights begin tomorrow.",
      "Winter Lights begin in %1 days.",
      "%s begins tomorrow.",
      "%s begins in %1 days.",
      "Weather (rain and snow)",
      "Rain, snow and thunderstorms on the lots (off: always dry)",
      "Days per season",
      "Sim days in each season: 7 (one week) to 42 (six weeks). Every week ends with a two-day weekend",
      "Season rotation set on the thermostat: %s.",
      ", ",
      "Seasons (off: always summer)",
      "Off: always summer, as in the original game - no snow, rain, storms, fallen leaves or coats. The new objects stay",
      "Weekend holidays",
      "Days 6 and 7 of every week: no school or work. Off: school and work every day; Halloween and Winter Lights still come",
      "Weather volume",
      "Rain, snow and thunder sounds: 0 (silent) to 10 (full)",
      "Seasons Options",
      "Seasons are switched off in the options: it's always summer.",
      "Weekend holidays are switched off in the options: school and work every day.",
      "Autumn leaves",
      "The colour of the fallen leaves on the ground in autumn. New: the colour of dry grass. Old: orange, as in earlier versions",
      "New",
      "Old"
    },
    { 2, // en, cp1252
      { "Summer", "Autumn", "Winter", "Spring" },
      { "Summer", "Autumn", "Winter", "Spring" },
      { "summer weekend", "autumn weekend", "winter weekend", "spring weekend" },
      "Calendar",
      "%s, day %1 of %2.",
      " (season set on the thermostat)",
      "Without a Seasons Controller there are no school or work holidays.",
      "It's the %s today: no school or work.",
      "The %s starts tomorrow: no school or work.",
      "The %s starts in %1 days.",
      "It's a season holiday today: no school or work.",
      "A season holiday starts tomorrow: no school or work.",
      "A season holiday starts in %1 days.",
      "No more weekends this season.",
      "Today is Halloween! Trick-or-treaters come calling in the evening.",
      "Tomorrow is Halloween!",
      "Halloween is on the last day of autumn, in %1 days.",
      "Winter Lights today! Decorated homes get carolers in the evening.",
      "Winter Lights begin tomorrow.",
      "Winter Lights begin in %1 days.",
      "%s begins tomorrow.",
      "%s begins in %1 days.",
      "Weather (rain and snow)",
      "Rain, snow and thunderstorms on the lots (off: always dry)",
      "Days per season",
      "Sim days in each season: 7 (one week) to 42 (six weeks). Every week ends with a two-day weekend",
      "Season rotation set on the thermostat: %s.",
      ", ",
      "Seasons (off: always summer)",
      "Off: always summer, as in the original game - no snow, rain, storms, fallen leaves or coats. The new objects stay",
      "Weekend holidays",
      "Days 6 and 7 of every week: no school or work. Off: school and work every day; Halloween and Winter Lights still come",
      "Weather volume",
      "Rain, snow and thunder sounds: 0 (silent) to 10 (full)",
      "Seasons Options",
      "Seasons are switched off in the options: it's always summer.",
      "Weekend holidays are switched off in the options: school and work every day."
    },
    { 3, // fr, cp1252
      { "\311t\351", "Automne", "Hiver", "Printemps" },
      { "l'\351t\351", "l'automne", "l'hiver", "le printemps" },
      { "week-end d'\351t\351", "week-end d'automne", "week-end d'hiver", "week-end de printemps" },
      "Calendrier",
      "%s, jour %1 sur %2.",
      " (saison r\351gl\351e sur le thermostat)",
      "Sans contr\364leur des saisons, il n'y a pas de jours sans \351cole ni travail.",
      "Aujourd'hui, c'est le %s : ni \351cole ni travail.",
      "Le %s commence demain : ni \351cole ni travail.",
      "Le %s commence dans %1 jours.",
      "Aujourd'hui, ce sont les vacances de saison : ni \351cole ni travail.",
      "Les vacances de saison commencent demain : ni \351cole ni travail.",
      "Les vacances de saison commencent dans %1 jours.",
      "Plus de week-end pour cette saison.",
      "Aujourd'hui, c'est Halloween ! Les enfants costum\351s viendront frapper ce soir.",
      "Demain, c'est Halloween !",
      "Halloween tombe le dernier jour de l'automne, dans %1 jours.",
      "Aujourd'hui, ce sont les Lumi\350res d'hiver ! Ce soir, des chanteurs passent devant les maisons d\351cor\351es.",
      "Les Lumi\350res d'hiver commencent demain.",
      "Les Lumi\350res d'hiver commencent dans %1 jours.",
      "Demain commence %s.",
      "Encore %1 jours avant %s.",
      "M\351t\351o (pluie et neige)",
      "Pluie, neige et orages sur les terrains (d\351sactiv\351 : toujours sec)",
      "Jours par saison",
      "Jours Sims par saison : de 7 (une semaine) \340 42 (six semaines). Chaque semaine se termine par un week-end de deux jours",
      "Rotation des saisons r\351gl\351e sur le thermostat : %s.",
      ", ",
      "Saisons (sinon toujours l'\351t\351)",
      "D\351sactiv\351 : toujours l'\351t\351, comme dans le jeu d'origine - ni neige, ni pluie, ni orages, ni feuilles mortes, ni manteaux. Les nouveaux objets restent",
      "Week-ends de cong\351",
      "Jours 6 et 7 de chaque semaine : ni \351cole ni travail. D\351sactiv\351 : \351cole et travail tous les jours ; Halloween et les Lumi\350res d'hiver ont toujours lieu",
      "Volume de la m\351t\351o",
      "Bruits de pluie, de neige et de tonnerre : de 0 (silence) \340 10 (plein volume)",
      "Options - Saisons",
      "Les saisons sont d\351sactiv\351es dans les options : c'est toujours l'\351t\351.",
      "Les week-ends de cong\351 sont d\351sactiv\351s dans les options : \351cole et travail tous les jours."
    },
    { 4, // de, cp1252
      { "Sommer", "Herbst", "Winter", "Fr\374hling" },
      { "der Sommer", "der Herbst", "der Winter", "der Fr\374hling" },
      { "Sommerwochenende", "Herbstwochenende", "Winterwochenende", "Fr\374hlingswochenende" },
      "Kalender",
      "%s, Tag %1 von %2.",
      " (Jahreszeit am Thermostat eingestellt)",
      "Ohne Jahreszeiten-Steuerung gibt es keine schul- und arbeitsfreien Tage.",
      "Heute ist %s: keine Schule und keine Arbeit.",
      "Morgen beginnt das %s: keine Schule und keine Arbeit.",
      "Das %s beginnt in %1 Tagen.",
      "Heute sind Jahreszeitenferien: keine Schule und keine Arbeit.",
      "Morgen beginnen Jahreszeitenferien: keine Schule und keine Arbeit.",
      "Die Jahreszeitenferien beginnen in %1 Tagen.",
      "In dieser Jahreszeit gibt es kein Wochenende mehr.",
      "Heute ist Halloween! Am Abend klingeln die S\374\337es-oder-Saures-Kinder.",
      "Morgen ist Halloween!",
      "Halloween ist am letzten Herbsttag, in %1 Tagen.",
      "Heute sind Winterlichter! Am Abend kommen Sternsinger zu geschm\374ckten H\344usern.",
      "Morgen beginnen die Winterlichter.",
      "Die Winterlichter beginnen in %1 Tagen.",
      "Morgen beginnt %s.",
      "In %1 Tagen beginnt %s.",
      "Wetter (Regen und Schnee)",
      "Regen, Schnee und Gewitter auf den Grundst\374cken (aus: immer trocken)",
      "Tage pro Jahreszeit",
      "Sim-Tage pro Jahreszeit: 7 (eine Woche) bis 42 (sechs Wochen). Jede Woche endet mit einem zweit\344gigen Wochenende",
      "Jahreszeiten-Reihenfolge am Thermostat: %s.",
      ", ",
      "Jahreszeiten (aus: immer Sommer)",
      "Aus: immer Sommer wie im Originalspiel - kein Schnee, kein Regen, keine Gewitter, kein Herbstlaub und keine M\344ntel. Die neuen Objekte bleiben",
      "Freie Wochenenden",
      "Tag 6 und 7 jeder Woche: keine Schule und keine Arbeit. Aus: jeden Tag Schule und Arbeit; Halloween und die Winterlichter gibt es trotzdem",
      "Wetter-Lautst\344rke",
      "Regen, Schnee und Donner: 0 (stumm) bis 10 (volle Lautst\344rke)",
      "Optionen - Jahreszeiten",
      "Die Jahreszeiten sind in den Optionen ausgeschaltet: Es ist immer Sommer.",
      "Die freien Wochenenden sind in den Optionen ausgeschaltet: jeden Tag Schule und Arbeit."
    },
    { 5, // it, cp1252
      { "Estate", "Autunno", "Inverno", "Primavera" },
      { "l'estate", "l'autunno", "l'inverno", "la primavera" },
      { "weekend estivo", "weekend autunnale", "weekend invernale", "weekend primaverile" },
      "Calendario",
      "%s, giorno %1 di %2.",
      " (stagione impostata sul termostato)",
      "Senza il controller delle stagioni non ci sono giorni senza scuola n\351 lavoro.",
      "Oggi \350 un %s: niente scuola n\351 lavoro.",
      "Domani inizia il %s: niente scuola n\351 lavoro.",
      "Il %s inizia tra %1 giorni.",
      "Oggi \350 vacanza di stagione: niente scuola n\351 lavoro.",
      "Domani \350 vacanza di stagione: niente scuola n\351 lavoro.",
      "La vacanza di stagione inizia tra %1 giorni.",
      "Niente pi\371 weekend in questa stagione.",
      "Oggi \350 Halloween! Stasera arriveranno i bambini a fare dolcetto o scherzetto.",
      "Domani \350 Halloween!",
      "Halloween cade l'ultimo giorno d'autunno, tra %1 giorni.",
      "Oggi ci sono le Luci d'inverno! Stasera i cantori passano dalle case decorate.",
      "Domani iniziano le Luci d'inverno.",
      "Le Luci d'inverno iniziano tra %1 giorni.",
      "Domani inizia %s.",
      "Tra %1 giorni inizia %s.",
      "Meteo (pioggia e neve)",
      "Pioggia, neve e temporali sui lotti (disattivato: sempre asciutto)",
      "Giorni per stagione",
      "Giorni Sim per stagione: da 7 (una settimana) a 42 (sei settimane). Ogni settimana finisce con un weekend di due giorni",
      "Ciclo delle stagioni impostato sul termostato: %s.",
      ", ",
      "Stagioni (no: sempre estate)",
      "Disattivato: sempre estate, come nel gioco originale - niente neve, pioggia, temporali, foglie cadute o cappotti. I nuovi oggetti restano",
      "Weekend liberi",
      "Giorni 6 e 7 di ogni settimana: niente scuola n\351 lavoro. Disattivato: scuola e lavoro ogni giorno; Halloween e le Luci d'inverno ci sono comunque",
      "Volume del meteo",
      "Suoni di pioggia, neve e tuoni: da 0 (silenzio) a 10 (massimo)",
      "Opzioni - Stagioni",
      "Le stagioni sono disattivate nelle opzioni: \350 sempre estate.",
      "I weekend liberi sono disattivati nelle opzioni: scuola e lavoro ogni giorno."
    },
    { 6, // es, cp1252
      { "Verano", "Oto\361o", "Invierno", "Primavera" },
      { "el verano", "el oto\361o", "el invierno", "la primavera" },
      { "fin de semana de verano", "fin de semana de oto\361o", "fin de semana de invierno", "fin de semana de primavera" },
      "Calendario",
      "%s, d\355a %1 de %2.",
      " (estaci\363n fijada en el termostato)",
      "Sin el controlador de estaciones no hay d\355as libres de colegio ni trabajo.",
      "Hoy es %s: no hay colegio ni trabajo.",
      "Ma\361ana empieza el %s: no habr\341 colegio ni trabajo.",
      "El %s empieza dentro de %1 d\355as.",
      "Hoy hay vacaciones de temporada: no hay colegio ni trabajo.",
      "Ma\361ana empiezan las vacaciones de temporada: no habr\341 colegio ni trabajo.",
      "Las vacaciones de temporada empiezan dentro de %1 d\355as.",
      "No quedan m\341s fines de semana en esta estaci\363n.",
      "\241Hoy es Halloween! Por la noche vendr\341n ni\361os a pedir truco o trato.",
      "\241Ma\361ana es Halloween!",
      "Halloween cae el \372ltimo d\355a del oto\361o, dentro de %1 d\355as.",
      "\241Hoy son las Luces de invierno! Por la noche, los villancicos llegan a las casas decoradas.",
      "Las Luces de invierno empiezan ma\361ana.",
      "Las Luces de invierno empiezan dentro de %1 d\355as.",
      "Ma\361ana empieza %s.",
      "Dentro de %1 d\355as empieza %s.",
      "Clima (lluvia y nieve)",
      "Lluvia, nieve y tormentas en los solares (desactivado: siempre seco)",
      "D\355as por estaci\363n",
      "D\355as Sim de cada estaci\363n: de 7 (una semana) a 42 (seis semanas). Cada semana termina con un fin de semana de dos d\355as",
      "Rotaci\363n de estaciones fijada en el termostato: %s.",
      ", ",
      "Estaciones (no: siempre verano)",
      "Desactivado: siempre verano, como en el juego original - sin nieve, lluvia, tormentas, hojas ca\355das ni abrigos. Los objetos nuevos se quedan",
      "Fines de semana libres",
      "D\355as 6 y 7 de cada semana: no hay colegio ni trabajo. Desactivado: colegio y trabajo todos los d\355as; Halloween y las Luces de invierno siguen llegando",
      "Volumen del clima",
      "Sonidos de lluvia, nieve y truenos: de 0 (silencio) a 10 (m\341ximo)",
      "Opciones - Estaciones",
      "Las estaciones est\341n desactivadas en las opciones: siempre es verano.",
      "Los fines de semana libres est\341n desactivados en las opciones: colegio y trabajo todos los d\355as."
    },
    { 7, // nl, cp1252
      { "Zomer", "Herfst", "Winter", "Lente" },
      { "de zomer", "de herfst", "de winter", "de lente" },
      { "zomerweekend", "herfstweekend", "winterweekend", "lenteweekend" },
      "Kalender",
      "%s, dag %1 van %2.",
      " (seizoen ingesteld op de thermostaat)",
      "Zonder seizoenenregelaar zijn er geen vrije dagen van school en werk.",
      "Vandaag is het %s: geen school en geen werk.",
      "Morgen begint het %s: geen school en geen werk.",
      "Het %s begint over %1 dagen.",
      "Vandaag is het seizoensvakantie: geen school en geen werk.",
      "Morgen begint de seizoensvakantie: geen school en geen werk.",
      "De seizoensvakantie begint over %1 dagen.",
      "Dit seizoen komt er geen weekend meer.",
      "Vandaag is het Halloween! Vanavond komen er verklede kinderen aanbellen.",
      "Morgen is het Halloween!",
      "Halloween valt op de laatste dag van de herfst, over %1 dagen.",
      "Vandaag zijn het Winterlichtjes! Vanavond komen er kerstzangers langs versierde huizen.",
      "Morgen beginnen de Winterlichtjes.",
      "De Winterlichtjes beginnen over %1 dagen.",
      "Morgen begint %s.",
      "Over %1 dagen begint %s.",
      "Weer (regen en sneeuw)",
      "Regen, sneeuw en onweer op de kavels (uit: altijd droog)",
      "Dagen per seizoen",
      "Sim-dagen per seizoen: 7 (een week) tot 42 (zes weken). Elke week eindigt met een weekend van twee dagen",
      "Seizoensvolgorde ingesteld op de thermostaat: %s.",
      ", ",
      "Seizoenen (uit: altijd zomer)",
      "Uit: altijd zomer, zoals in het originele spel - geen sneeuw, regen, onweer, gevallen bladeren of jassen. De nieuwe voorwerpen blijven",
      "Vrije weekenden",
      "Dag 6 en 7 van elke week: geen school en geen werk. Uit: elke dag school en werk; Halloween en de Winterlichtjes komen nog steeds",
      "Weervolume",
      "Geluid van regen, sneeuw en donder: 0 (stil) tot 10 (vol)",
      "Opties - Seizoenen",
      "De seizoenen staan uit in de opties: het is altijd zomer.",
      "De vrije weekenden staan uit in de opties: elke dag school en werk."
    },
    { 8, // da, cp1252
      { "Sommer", "Efter\345r", "Vinter", "For\345r" },
      { "sommeren", "efter\345ret", "vinteren", "for\345ret" },
      { "sommerweekend", "efter\345rsweekend", "vinterweekend", "for\345rsweekend" },
      "Kalender",
      "%s, dag %1 af %2.",
      " (\345rstiden er indstillet p\345 termostaten)",
      "Uden \345rstidsstyring er der ingen fridage fra skole og arbejde.",
      "Det er %s i dag: ingen skole eller arbejde.",
      "I morgen er det %s: ingen skole eller arbejde.",
      "Om %1 dage er det %s.",
      "Det er \345rstidens fridag i dag: ingen skole eller arbejde.",
      "I morgen er det \345rstidens fridag: ingen skole eller arbejde.",
      "Om %1 dage er det \345rstidens fridag.",
      "Der er ikke flere weekender i denne \345rstid.",
      "I dag er det Halloween! I aften kommer udkl\346dte b\370rn og ringer p\345.",
      "I morgen er det Halloween!",
      "Halloween er p\345 efter\345rets sidste dag, om %1 dage.",
      "I dag er det Vinterlys! I aften kommer julesangere forbi de pyntede hjem.",
      "Vinterlys begynder i morgen.",
      "Vinterlys begynder om %1 dage.",
      "I morgen begynder %s.",
      "Om %1 dage begynder %s.",
      "Vejr (regn og sne)",
      "Regn, sne og tordenvejr p\345 grundene (fra: altid t\370rt)",
      "Dage pr. \345rstid",
      "Sim-dage i hver \345rstid: 7 (en uge) til 42 (seks uger). Hver uge slutter med en weekend p\345 to dage",
      "\305rstidernes r\346kkef\370lge, indstillet p\345 termostaten: %s.",
      ", ",
      "\305rstider (fra: altid sommer)",
      "Fra: altid sommer som i det originale spil - ingen sne, regn, tordenvejr, nedfaldne blade eller frakker. De nye genstande bliver",
      "Fri i weekenden",
      "Dag 6 og 7 i hver uge: ingen skole eller arbejde. Fra: skole og arbejde hver dag; Halloween og Vinterlys kommer stadig",
      "Lydstyrke for vejr",
      "Regn, sne og torden: 0 (lydl\370st) til 10 (fuld styrke)",
      "Indstillinger - \305rstider",
      "\305rstiderne er sl\345et fra i indstillingerne: det er altid sommer.",
      "Fri i weekenden er sl\345et fra i indstillingerne: skole og arbejde hver dag."
    },
    { 9, // sv, cp1252
      { "Sommar", "H\366st", "Vinter", "V\345r" },
      { "sommaren", "h\366sten", "vintern", "v\345ren" },
      { "sommarhelg", "h\366sthelg", "vinterhelg", "v\345rhelg" },
      "Kalender",
      "%s, dag %1 av %2.",
      " (\345rstiden \344r inst\344lld p\345 termostaten)",
      "Utan \345rstidsstyrning blir det inga lediga dagar fr\345n skola och jobb.",
      "Det \344r %s i dag: ingen skola eller jobb.",
      "I morgon \344r det %s: ingen skola eller jobb.",
      "Om %1 dagar \344r det %s.",
      "Det \344r s\344songslov i dag: ingen skola eller jobb.",
      "I morgon \344r det s\344songslov: ingen skola eller jobb.",
      "Om %1 dagar \344r det s\344songslov.",
      "Det blir inga fler helger den h\344r \345rstiden.",
      "I dag \344r det Halloween! I kv\344ll kommer godisj\344garna och ringer p\345.",
      "I morgon \344r det Halloween!",
      "Halloween infaller p\345 h\366stens sista dag, om %1 dagar.",
      "I dag \344r det Vinterljus! I kv\344ll kommer juls\345ngare till de pyntade hemmen.",
      "Vinterljus b\366rjar i morgon.",
      "Vinterljus b\366rjar om %1 dagar.",
      "I morgon b\366rjar %s.",
      "Om %1 dagar b\366rjar %s.",
      "V\344der (regn och sn\366)",
      "Regn, sn\366 och \345ska p\345 tomterna (av: alltid torrt)",
      "Dagar per \345rstid",
      "Sim-dagar i varje \345rstid: 7 (en vecka) till 42 (sex veckor). Varje vecka slutar med en helg p\345 tv\345 dagar",
      "\305rstidernas ordning, inst\344lld p\345 termostaten: %s.",
      ", ",
      "\305rstider (av: alltid sommar)",
      "Av: alltid sommar som i originalspelet - ingen sn\366, regn, \345ska, fallna l\366v eller rockar. De nya f\366rem\345len finns kvar",
      "Lediga helger",
      "Dag 6 och 7 varje vecka: ingen skola eller jobb. Av: skola och jobb varje dag; Halloween och Vinterljus kommer \344nd\345",
      "V\344drets volym",
      "Regn, sn\366 och \345ska: 0 (tyst) till 10 (full volym)",
      "Inst\344llningar - \305rstider",
      "\305rstiderna \344r avst\344ngda i inst\344llningarna: det \344r alltid sommar.",
      "Lediga helger \344r avst\344ngda i inst\344llningarna: skola och jobb varje dag."
    },
    { 10, // no, cp1252
      { "Sommer", "H\370st", "Vinter", "V\345r" },
      { "sommeren", "h\370sten", "vinteren", "v\345ren" },
      { "sommerhelg", "h\370sthelg", "vinterhelg", "v\345rhelg" },
      "Kalender",
      "%s, dag %1 av %2.",
      " (\345rstiden er stilt inn p\345 termostaten)",
      "Uten \345rstidskontroller blir det ingen fridager fra skole og jobb.",
      "Det er %s i dag: ingen skole eller jobb.",
      "I morgen er det %s: ingen skole eller jobb.",
      "Om %1 dager er det %s.",
      "Det er sesongferie i dag: ingen skole eller jobb.",
      "I morgen er det sesongferie: ingen skole eller jobb.",
      "Om %1 dager er det sesongferie.",
      "Det blir ingen flere helger denne \345rstiden.",
      "I dag er det Halloween! I kveld kommer godtejegerne p\345 d\370ra.",
      "I morgen er det Halloween!",
      "Halloween er p\345 h\370stens siste dag, om %1 dager.",
      "I dag er det Vinterlys! I kveld kommer julesangere til de pyntede hjemmene.",
      "Vinterlys begynner i morgen.",
      "Vinterlys begynner om %1 dager.",
      "I morgen begynner %s.",
      "Om %1 dager begynner %s.",
      "V\346r (regn og sn\370)",
      "Regn, sn\370 og tordenv\346r p\345 tomtene (av: alltid t\370rt)",
      "Dager per \345rstid",
      "Sim-dager i hver \345rstid: 7 (en uke) til 42 (seks uker). Hver uke slutter med en helg p\345 to dager",
      "\305rstidenes rekkef\370lge, stilt inn p\345 termostaten: %s.",
      ", ",
      "\305rstider (av: alltid sommer)",
      "Av: alltid sommer som i originalspillet - ingen sn\370, regn, tordenv\346r, nedfalne l\370v eller frakker. De nye gjenstandene blir",
      "Fri i helgene",
      "Dag 6 og 7 hver uke: ingen skole eller jobb. Av: skole og jobb hver dag; Halloween og Vinterlys kommer likevel",
      "Volum for v\346ret",
      "Regn, sn\370 og torden: 0 (stille) til 10 (fullt volum)",
      "Innstillinger - \305rstider",
      "\305rstidene er sl\345tt av i innstillingene: det er alltid sommer.",
      "Fri i helgene er sl\345tt av i innstillingene: skole og jobb hver dag."
    },
    { 11, // fi, cp1252
      { "Kes\344", "Syksy", "Talvi", "Kev\344t" },
      { "kes\344", "syksy", "talvi", "kev\344t" },
      { "kes\344viikonloppu", "syysviikonloppu", "talviviikonloppu", "kev\344tviikonloppu" },
      "Kalenteri",
      "%s, p\344iv\344 %1/%2.",
      " (vuodenaika asetettu termostaatista)",
      "Ilman vuodenaikojen ohjainta ei ole vapaap\344ivi\344 koulusta eik\344 t\366ist\344.",
      "T\344n\344\344n on %s: ei koulua eik\344 t\366it\344.",
      "Huomenna alkaa %s: ei koulua eik\344 t\366it\344.",
      "%1 p\344iv\344n p\344\344st\344 alkaa %s.",
      "T\344n\344\344n on kauden loma: ei koulua eik\344 t\366it\344.",
      "Huomenna alkaa kauden loma: ei koulua eik\344 t\366it\344.",
      "%1 p\344iv\344n p\344\344st\344 alkaa kauden loma.",
      "T\344n\344 vuodenaikana ei ole en\344\344 viikonloppuja.",
      "T\344n\344\344n on halloween! Illalla karkinkerj\344\344j\344t tulevat ovelle.",
      "Huomenna on halloween!",
      "Halloween on syksyn viimeisen\344 p\344iv\344n\344, %1 p\344iv\344n p\344\344st\344.",
      "T\344n\344\344n vietet\344\344n Talvivaloja! Illalla laulajat kiert\344v\344t koristeltuja koteja.",
      "Talvivalot alkavat huomenna.",
      "Talvivalot alkavat %1 p\344iv\344n p\344\344st\344.",
      "Huomenna alkaa %s.",
      "%1 p\344iv\344n p\344\344st\344 alkaa %s.",
      "S\344\344 (sade ja lumi)",
      "Sadetta, lunta ja ukkosta tonteilla (pois: aina kuivaa)",
      "P\344ivi\344 vuodenajassa",
      "Sim-p\344ivi\344 kussakin vuodenajassa: 7 (viikko) - 42 (kuusi viikkoa). Jokainen viikko p\344\344ttyy kahden p\344iv\344n viikonloppuun",
      "Termostaatista asetettu vuodenaikojen kierto: %s.",
      ", ",
      "Vuodenajat (pois: aina kes\344)",
      "Pois: aina kes\344 kuten alkuper\344isess\344 peliss\344 - ei lunta, sadetta, ukkosta, pudonneita lehti\344 eik\344 takkeja. Uudet esineet j\344\344v\344t",
      "Vapaat viikonloput",
      "Jokaisen viikon p\344iv\344t 6 ja 7: ei koulua eik\344 t\366it\344. Pois: koulua ja t\366it\344 joka p\344iv\344; halloween ja Talvivalot tulevat silti",
      "S\344\344n \344\344nenvoimakkuus",
      "Sateen, lumen ja ukkosen \344\344net: 0 (hiljaa) - 10 (t\344ysi)",
      "Asetukset - Vuodenajat",
      "Vuodenajat on kytketty pois asetuksista: on aina kes\344.",
      "Vapaat viikonloput on kytketty pois asetuksista: koulua ja t\366it\344 joka p\344iv\344."
    },
    { 14, // pt, cp1252
      { "Ver\343o", "Outono", "Inverno", "Primavera" },
      { "o ver\343o", "o outono", "o inverno", "a primavera" },
      { "fim de semana de ver\343o", "fim de semana de outono", "fim de semana de inverno", "fim de semana de primavera" },
      "Calend\341rio",
      "%s, dia %1 de %2.",
      " (esta\347\343o definida no termostato)",
      "Sem o Controlador de Esta\347\365es n\343o h\341 folgas da escola nem do trabalho.",
      "Hoje \351 %s: sem escola nem trabalho.",
      "Amanh\343 come\347a o %s: sem escola nem trabalho.",
      "O %s come\347a em %1 dias.",
      "Hoje \351 feriado da esta\347\343o: sem escola nem trabalho.",
      "Amanh\343 \351 feriado da esta\347\343o: sem escola nem trabalho.",
      "O feriado da esta\347\343o come\347a em %1 dias.",
      "N\343o h\341 mais fins de semana nesta esta\347\343o.",
      "Hoje \351 Halloween! \300 noite, as crian\347as vir\343o pedir doces.",
      "Amanh\343 \351 Halloween!",
      "O Halloween cai no \372ltimo dia do outono, em %1 dias.",
      "Hoje s\343o as Luzes de Inverno! \300 noite, cantores de Natal visitam as casas decoradas.",
      "As Luzes de Inverno come\347am amanh\343.",
      "As Luzes de Inverno come\347am em %1 dias.",
      "Amanh\343 come\347a %s.",
      "Faltam %1 dias para %s.",
      "Clima (chuva e neve)",
      "Chuva, neve e tempestades nos lotes (desligado: sempre seco)",
      "Dias por esta\347\343o",
      "Dias Sim em cada esta\347\343o: de 7 (uma semana) a 42 (seis semanas). Toda semana termina com um fim de semana de dois dias",
      "Rota\347\343o de esta\347\365es definida no termostato: %s.",
      ", ",
      "Esta\347\365es (n\343o: sempre ver\343o)",
      "Desligado: sempre ver\343o, como no jogo original - sem neve, chuva, tempestades, folhas ca\355das ou casacos. Os objetos novos ficam",
      "Fins de semana de folga",
      "Dias 6 e 7 de cada semana: sem escola nem trabalho. Desligado: escola e trabalho todos os dias; o Halloween e as Luzes de Inverno continuam",
      "Volume do clima",
      "Sons de chuva, neve e trov\365es: de 0 (sil\352ncio) a 10 (m\341ximo)",
      "Op\347\365es - Esta\347\365es",
      "As esta\347\365es est\343o desligadas nas op\347\365es: \351 sempre ver\343o.",
      "Os fins de semana de folga est\343o desligados nas op\347\365es: escola e trabalho todos os dias."
    },
    { 15, // ja, cp932
      { "\211\304", "\217H", "\223~", "\217t" },
      { "\211\304", "\217H", "\223~", "\217t" },
      { "\211\304\202\314\217T\226\226", "\217H\202\314\217T\226\226", "\223~\202\314\217T\226\226", "\217t\202\314\217T\226\226" },
      "\203J\203\214\203\223\203_\201[",
      "%s\201A%1\223\372\226\332 (\221S%2\223\372)\201B",
      " (\211\267\223x\214v\202\305\213G\220\337\202\360\220\335\222\350\222\206)",
      "\203V\201[\203Y\203\223\201E\203R\203\223\203g\203\215\201[\203\211\201[\202\252\202\310\202\242\202\306\201A\212w\215Z\202\342\216d\216\226\202\314\213x\202\335\202\315\202\240\202\350\202\334\202\271\202\361\201B",
      "\215\241\223\372\202\315%s: \212w\215Z\202\340\216d\216\226\202\340\202\250\213x\202\335\202\305\202\267\201B",
      "\226\276\223\372\202\251\202\347%s: \212w\215Z\202\340\216d\216\226\202\340\202\250\213x\202\335\202\305\202\267\201B",
      "%1\223\372\214\343\202\311%s\202\252\216n\202\334\202\350\202\334\202\267\201B",
      "\215\241\223\372\202\315\213G\220\337\202\314\213x\223\372: \212w\215Z\202\340\216d\216\226\202\340\202\250\213x\202\335\202\305\202\267\201B",
      "\226\276\223\372\202\315\213G\220\337\202\314\213x\223\372: \212w\215Z\202\340\216d\216\226\202\340\202\250\213x\202\335\202\305\202\267\201B",
      "%1\223\372\214\343\202\311\213G\220\337\202\314\213x\223\372\202\252\202\240\202\350\202\334\202\267\201B",
      "\202\261\202\314\213G\220\337\202\314\217T\226\226\202\315\202\340\202\244\202\240\202\350\202\334\202\271\202\361\201B",
      "\215\241\223\372\202\315\203n\203\215\203E\203B\203\223\201I\226\351\202\311\202\315\211\274\221\225\202\265\202\275\216q\202\307\202\340\202\275\202\277\202\252\202\250\211\331\216q\202\360\202\340\202\347\202\242\202\311\202\342\202\301\202\304\227\210\202\334\202\267\201B",
      "\226\276\223\372\202\315\203n\203\215\203E\203B\203\223\201I",
      "\203n\203\215\203E\203B\203\223\202\315\217H\202\314\215\305\214\343\202\314\223\372\201A%1\223\372\214\343\202\305\202\267\201B",
      "\215\241\223\372\202\315\203E\203B\203\223\203^\201[\203\211\203C\203g\201I\226\351\202\311\202\315\217\374\202\350\202\302\202\257\202\275\211\306\202\311\203L\203\203\203\215\203\213\221\340\202\252\202\342\202\301\202\304\227\210\202\334\202\267\201B",
      "\226\276\223\372\202\251\202\347\203E\203B\203\223\203^\201[\203\211\203C\203g\202\305\202\267\201B",
      "%1\223\372\214\343\202\311\203E\203B\203\223\203^\201[\203\211\203C\203g\202\252\216n\202\334\202\350\202\334\202\267\201B",
      "\226\276\223\372\202\251\202\347%s\202\305\202\267\201B",
      "%1\223\372\214\343\202\311%s\202\252\216n\202\334\202\350\202\334\202\267\201B",
      "\223V\213C (\211J\202\306\220\341)",
      "\213\346\211\346\202\311\211J\201A\220\341\201A\227\213\211J\202\252\215~\202\350\202\334\202\267 (\203I\203t: \202\242\202\302\202\340\220\260\202\352)",
      "\213G\220\337\202\314\223\372\220\224",
      "\212e\213G\220\337\202\314\203V\203\200\223\372\220\224: 7 (1\217T\212\324) \202\251\202\347 42 (6\217T\212\324) \202\334\202\305\201B\226\210\217T\201A2\223\372\212\324\202\314\217T\226\226\202\305\217I\202\355\202\350\202\334\202\267",
      "\211\267\223x\214v\202\305\220\335\222\350\202\265\202\275\213G\220\337\202\314\217\207\224\324\201F%s\201B",
      "\201A",
      "\213G\220\337 (\203I\203t: \202\242\202\302\202\340\211\304)",
      "\203I\203t: \203I\203\212\203W\203i\203\213\202\314\203Q\201[\203\200\202\314\202\346\202\244\202\311\202\242\202\302\202\340\211\304\202\305\202\267\201B\220\341\201A\211J\201A\227\213\211J\201A\227\216\202\277\227t\201A\203R\201[\203g\202\315\202\240\202\350\202\334\202\271\202\361\201B\220V\202\265\202\242\203I\203u\203W\203F\203N\203g\202\315\202\273\202\314\202\334\202\334\216c\202\350\202\334\202\267",
      "\217T\226\226\202\314\202\250\213x\202\335",
      "\226\210\217T6\223\372\226\332\202\3067\223\372\226\332: \212w\215Z\202\340\216d\216\226\202\340\202\250\213x\202\335\202\305\202\267\201B\203I\203t: \226\210\223\372\212w\215Z\202\306\216d\216\226\202\252\202\240\202\350\202\334\202\267\201B\203n\203\215\203E\203B\203\223\202\306\203E\203B\203\223\203^\201[\203\211\203C\203g\202\315\202\273\202\314\202\334\202\334\202\305\202\267",
      "\223V\213C\202\314\211\271\227\312",
      "\211J\201A\220\341\201A\227\213\202\314\211\271: 0 (\226\263\211\271) \202\251\202\347 10 (\215\305\221\345) \202\334\202\305",
      "\203I\203v\203V\203\207\203\223 - \213G\220\337",
      "\203I\203v\203V\203\207\203\223\202\305\213G\220\337\202\252\203I\203t\202\311\202\310\202\301\202\304\202\242\202\334\202\267: \202\242\202\302\202\340\211\304\202\305\202\267\201B",
      "\203I\203v\203V\203\207\203\223\202\305\217T\226\226\202\314\202\250\213x\202\335\202\252\203I\203t\202\311\202\310\202\301\202\304\202\242\202\334\202\267: \226\210\223\372\212w\215Z\202\306\216d\216\226\202\252\202\240\202\350\202\334\202\267\201B"
    },
    { 16, // pl, cp1250
      { "Lato", "Jesie\361", "Zima", "Wiosna" },
      { "lato", "jesie\361", "zima", "wiosna" },
      { "letni weekend", "jesienny weekend", "zimowy weekend", "wiosenny weekend" },
      "Kalendarz",
      "%s, dzie\361 %1 z %2.",
      " (pora roku ustawiona na termostacie)",
      "Bez sterownika p\363r roku nie ma przerw w szkole i pracy.",
      "Dzi\234 %s: nie ma szko\263y ani pracy.",
      "Jutro %s: nie b\352dzie szko\263y ani pracy.",
      "Za %1 dni zaczyna si\352 %s.",
      "Dzi\234 \234wi\352to sezonu: nie ma szko\263y ani pracy.",
      "Jutro \234wi\352to sezonu: nie b\352dzie szko\263y ani pracy.",
      "Za %1 dni \234wi\352to sezonu.",
      "W tej porze roku nie ma ju\277 weekendu.",
      "Dzi\234 Halloween! Wieczorem przyjd\271 przebiera\361cy po cukierki.",
      "Jutro Halloween!",
      "Halloween wypada w ostatni dzie\361 jesieni, za %1 dni.",
      "Dzi\234 Zimowe \214wiat\263a! Wieczorem do udekorowanych dom\363w przychodz\271 kol\352dnicy.",
      "Jutro zaczynaj\271 si\352 Zimowe \214wiat\263a.",
      "Za %1 dni zaczynaj\271 si\352 Zimowe \214wiat\263a.",
      "Jutro zaczyna si\352 %s.",
      "Do ko\361ca pory roku: %1 dni (potem %s).",
      "Pogoda (deszcz i \234nieg)",
      "Deszcz, \234nieg i burze na parcelach (wy\263\271czone: zawsze sucho)",
      "Dni w porze roku",
      "Dni sim\363w w ka\277dej porze roku: od 7 (tydzie\361) do 42 (sze\234\346 tygodni). Ka\277dy tydzie\361 ko\361czy si\352 dwudniowym weekendem",
      "Cykl p\363r roku ustawiony na termostacie: %s.",
      ", ",
      "Pory roku (wy\263.: wieczne lato)",
      "Wy\263\271czone: zawsze lato, jak w oryginalnej grze - bez \234niegu, deszczu, burz, opad\263ych li\234ci i p\263aszczy. Nowe obiekty zostaj\271",
      "Wolne weekendy",
      "Dni 6 i 7 ka\277dego tygodnia: bez szko\263y i pracy. Wy\263\271czone: szko\263a i praca codziennie; Halloween i Zimowe \214wiat\263a nadal s\271",
      "G\263o\234no\234\346 pogody",
      "Odg\263osy deszczu, \234niegu i grzmot\363w: od 0 (cisza) do 10 (pe\263na g\263o\234no\234\346)",
      "Opcje - Pory roku",
      "Pory roku s\271 wy\263\271czone w opcjach: zawsze jest lato.",
      "Wolne weekendy s\271 wy\263\271czone w opcjach: szko\263a i praca codziennie."
    },
    { 17, // zh_cn, cp936
      { "\317\304\274\276", "\307\357\274\276", "\266\254\274\276", "\264\272\274\276" },
      { "\317\304\274\276", "\307\357\274\276", "\266\254\274\276", "\264\272\274\276" },
      { "\317\304\310\325\326\334\304\251", "\307\357\310\325\326\334\304\251", "\266\254\310\325\326\334\304\251", "\264\272\310\325\326\334\304\251" },
      "\310\325\300\372",
      "%s\243\254\265\332 %1 \314\354\243\250\271\262 %2 \314\354\243\251\241\243",
      "\243\250\274\276\275\332\322\321\324\332\272\343\316\302\306\367\311\317\311\350\266\250\243\251",
      "\303\273\323\320\274\276\275\332\277\330\326\306\306\367\243\254\276\315\303\273\323\320\262\273\323\303\311\317\321\247\272\315\311\317\260\340\265\304\274\331\310\325\241\243",
      "\275\361\314\354\312\307%s\243\272\262\273\323\303\311\317\321\247\243\254\322\262\262\273\323\303\311\317\260\340\241\243",
      "\303\367\314\354\312\307%s\243\272\262\273\323\303\311\317\321\247\243\254\322\262\262\273\323\303\311\317\260\340\241\243",
      "%1 \314\354\272\363\312\307%s\241\243",
      "\275\361\314\354\312\307\274\276\275\332\274\331\310\325\243\272\262\273\323\303\311\317\321\247\243\254\322\262\262\273\323\303\311\317\260\340\241\243",
      "\303\367\314\354\312\307\274\276\275\332\274\331\310\325\243\272\262\273\323\303\311\317\321\247\243\254\322\262\262\273\323\303\311\317\260\340\241\243",
      "%1 \314\354\272\363\312\307\274\276\275\332\274\331\310\325\241\243",
      "\325\342\270\366\274\276\275\332\303\273\323\320\326\334\304\251\301\313\241\243",
      "\275\361\314\354\312\307\315\362\312\245\275\332\243\241\315\355\311\317\243\254\314\326\314\307\265\304\272\242\327\323\303\307\273\341\311\317\303\305\300\264\241\243",
      "\303\367\314\354\312\307\315\362\312\245\275\332\243\241",
      "\315\362\312\245\275\332\324\332\307\357\274\276\265\304\327\356\272\363\322\273\314\354\243\254\273\271\323\320 %1 \314\354\241\243",
      "\275\361\314\354\312\307\266\254\310\325\265\306\273\360\243\241\315\355\311\317\243\254\261\250\274\321\322\364\266\323\273\341\300\264\265\275\327\260\312\316\272\303\265\304\274\322\241\243",
      "\266\254\310\325\265\306\273\360\303\367\314\354\277\252\312\274\241\243",
      "\266\254\310\325\265\306\273\360 %1 \314\354\272\363\277\252\312\274\241\243",
      "\303\367\314\354\277\252\312\274\275\370\310\353%s\241\243",
      "%1 \314\354\272\363\275\370\310\353%s\241\243",
      "\314\354\306\370\243\250\323\352\272\315\321\251\243\251",
      "\265\330\277\351\311\317\273\341\317\302\323\352\241\242\317\302\321\251\272\315\300\327\323\352\243\250\271\330\261\325\243\272\312\274\326\325\270\311\324\357\243\251",
      "\303\277\274\276\314\354\312\375",
      "\303\277\270\366\274\276\275\332\265\304\304\243\304\342\312\320\303\361\314\354\312\375\243\2727\243\250\322\273\326\334\243\251\265\275 42\243\250\301\371\326\334\243\251\241\243\303\277\326\334\322\324\301\275\314\354\265\304\326\334\304\251\275\341\312\370",
      "\272\343\316\302\306\367\311\317\311\350\266\250\265\304\274\276\275\332\302\326\273\273\243\272%s\241\243",
      "\241\242",
      "\274\276\275\332\243\250\271\330\261\325\243\272\323\300\324\266\317\304\314\354\243\251",
      "\271\330\261\325\243\272\317\361\324\255\260\346\323\316\317\267\322\273\321\371\323\300\324\266\312\307\317\304\314\354\243\254\303\273\323\320\321\251\241\242\323\352\241\242\300\327\323\352\241\242\302\344\322\266\272\315\315\342\314\327\241\243\320\302\316\357\306\267\261\243\301\364",
      "\326\334\304\251\274\331\310\325",
      "\303\277\326\334\265\332 6 \272\315\265\332 7 \314\354\243\272\262\273\323\303\311\317\321\247\243\254\322\262\262\273\323\303\311\317\260\340\241\243\271\330\261\325\243\272\303\277\314\354\266\274\322\252\311\317\321\247\272\315\311\317\260\340\243\273\315\362\312\245\275\332\272\315\266\254\310\325\265\306\273\360\325\325\263\243\276\331\320\320",
      "\314\354\306\370\322\364\301\277",
      "\323\352\311\371\241\242\321\251\311\371\272\315\300\327\311\371\243\2720\243\250\276\262\322\364\243\251\265\275 10\243\250\327\356\264\363\243\251",
      "\321\241\317\356 - \274\276\275\332",
      "\274\276\275\332\322\321\324\332\321\241\317\356\326\320\271\330\261\325\243\272\323\300\324\266\312\307\317\304\314\354\241\243",
      "\326\334\304\251\274\331\310\325\322\321\324\332\321\241\317\356\326\320\271\330\261\325\243\272\303\277\314\354\266\274\322\252\311\317\321\247\272\315\311\317\260\340\241\243"
    },
    { 18, // zh_tw, cp950
      { "\256L\251u", "\254\356\251u", "\245V\251u", "\254K\251u" },
      { "\256L\251u", "\254\356\251u", "\245V\251u", "\254K\251u" },
      { "\256L\244\351\266g\245\275", "\254\356\244\351\266g\245\275", "\245V\244\351\266g\245\275", "\254K\244\351\266g\245\275" },
      "\244\351\276\344",
      "%s\241A\262\304 %1 \244\321\241]\246@ %2 \244\321\241^\241C",
      "\241]\251u\270`\244w\246b\253\355\267\305\276\271\244W\263]\251w\241^",
      "\250S\246\263\245|\251u\261\261\250\356\276\271\241A\264N\250S\246\263\244\243\245\316\244W\276\307\251M\244W\257Z\252\272\260\262\264\301\241C",
      "\244\265\244\321\254O%s\241G\244\243\245\316\244W\276\307\244]\244\243\245\316\244W\257Z\241C",
      "\251\372\244\321\254O%s\241G\244\243\245\316\244W\276\307\244]\244\243\245\316\244W\257Z\241C",
      "%1 \244\321\253\341\254O%s\241C",
      "\244\265\244\321\254O\251u\270`\260\262\264\301\241G\244\243\245\316\244W\276\307\244]\244\243\245\316\244W\257Z\241C",
      "\251\372\244\321\254O\251u\270`\260\262\264\301\241G\244\243\245\316\244W\276\307\244]\244\243\245\316\244W\257Z\241C",
      "%1 \244\321\253\341\254O\251u\270`\260\262\264\301\241C",
      "\263o\255\323\251u\270`\250S\246\263\266g\245\275\244F\241C",
      "\244\265\244\321\254O\270U\270t\270`\241I\261\337\244W\241A\260Q\277}\252\272\244p\252B\244\315\267|\244W\252\371\253\364\263X\241C",
      "\251\372\244\321\254O\270U\270t\270`\241I",
      "\270U\270t\270`\246b\254\356\251u\252\272\263\314\253\341\244@\244\321\241A\301\331\246\263 %1 \244\321\241C",
      "\244\265\244\321\254O\245V\244\351\277O\271\242\241I\261\337\244W\241A\263\370\250\316\255\265\252\272\244H\267|\250\323\250\354\270\313\271\242\246n\252\272\256a\241C",
      "\245V\244\351\277O\271\242\251\372\244\321\266}\251l\241C",
      "\245V\244\351\277O\271\242 %1 \244\321\253\341\266}\251l\241C",
      "\251\372\244\321\266}\251l\266i\244J%s\241C",
      "%1 \244\321\253\341\266i\244J%s\241C",
      "\244\321\256\360\241]\253B\251M\263\267\241^",
      "\246a\254q\244W\267|\244U\253B\241B\244U\263\267\251M\245\264\271p\241]\303\366\263\254\241G\245\303\273\267\260\256\300\352\241^",
      "\250C\251u\244\321\274\306",
      "\250C\255\323\251u\270`\252\272\274\322\300\300\245\253\245\301\244\321\274\306\241G7\241]\244@\266g\241^\250\354 42\241]\244\273\266g\241^\241C\250C\266g\245H\250\342\244\321\252\272\266g\245\275\265\262\247\364",
      "\253\355\267\305\276\271\244W\263]\251w\252\272\251u\270`\275\374\264\300\241G%s\241C",
      "\241B",
      "\251u\270`\241]\303\366\263\254\241G\245\303\273\267\256L\244\321\241^",
      "\303\366\263\254\241G\271\263\255\354\252\251\271C\300\270\244@\274\313\245\303\273\267\254O\256L\244\321\241A\250S\246\263\263\267\241B\253B\241B\271p\253B\241B\270\250\270\255\251M\245~\256M\241C\267s\252\253\253~\253O\257d",
      "\266g\245\275\260\262\244\351",
      "\250C\266g\262\304 6 \251M\262\304 7 \244\321\241G\244\243\245\316\244W\276\307\244]\244\243\245\316\244W\257Z\241C\303\366\263\254\241G\250C\244\321\263\243\255n\244W\276\307\251M\244W\257Z\241F\270U\270t\270`\251M\245V\244\351\277O\271\242\267\323\261`\301|\246\346",
      "\244\321\256\360\255\265\266q",
      "\253B\301n\241B\263\267\301n\251M\271p\301n\241G0\241]\300R\255\265\241^\250\354 10\241]\263\314\244j\241^",
      "\277\357\266\265 - \251u\270`",
      "\251u\270`\244w\246b\277\357\266\265\244\244\303\366\263\254\241G\245\303\273\267\254O\256L\244\321\241C",
      "\266g\245\275\260\262\244\351\244w\246b\277\357\266\265\244\244\303\366\263\254\241G\250C\244\321\263\243\255n\244W\276\307\251M\244W\257Z\241C"
    },
    { 19, // th, cp874
      { "\304\264\331\303\351\315\271", "\304\264\331\343\272\344\301\351\303\350\307\247", "\304\264\331\313\271\322\307", "\304\264\331\343\272\344\301\351\274\305\324" },
      { "\304\264\331\303\351\315\271", "\304\264\331\343\272\344\301\351\303\350\307\247", "\304\264\331\313\271\322\307", "\304\264\331\343\272\344\301\351\274\305\324" },
      { "\312\330\264\312\321\273\264\322\313\354_\304\264\331\303\351\315\271", "\312\330\264\312\321\273\264\322\313\354_\304\264\331\343\272\344\301\351\303\350\307\247", "\312\330\264\312\321\273\264\322\313\354_\304\264\331\313\271\322\307", "\312\330\264\312\321\273\264\322\313\354_\304\264\331\343\272\344\301\351\274\305\324" },
      "\273\257\324\267\324\271",
      "%s _\307\321\271_\267\325\350 _%1 _\250\322\241 _%2",
      " _(\265\321\351\247_\304\264\331\241\322\305_\344\307\351_\267\325\350_\340\267\315\303\354\342\301\312\265\321\267)",
      "\266\351\322_\344\301\350_\301\325_\265\321\307_\244\307\272\244\330\301_\304\264\331\241\322\305 _\241\347_\250\320_\344\301\350_\301\325_\307\321\271\313\302\330\264_\342\303\247\340\303\325\302\271_\341\305\320_\307\321\271\313\302\330\264_\247\322\271",
      "\307\321\271\271\325\351_\244\327\315_%s! _\344\301\350_\301\325_\342\303\247\340\303\325\302\271_\341\305\320_\344\301\350_\265\351\315\247_\344\273_\267\323\247\322\271",
      "\276\303\330\350\247\271\325\351_\244\327\315_%s! _\344\301\350_\301\325_\342\303\247\340\303\325\302\271_\341\305\320_\344\301\350_\265\351\315\247_\344\273_\267\323\247\322\271",
      "\315\325\241 _%1 _\307\321\271_\250\320_\266\326\247_%s",
      "\307\321\271\271\325\351_\244\327\315_\307\321\271\313\302\330\264_\340\267\310\241\322\305! _\344\301\350_\301\325_\342\303\247\340\303\325\302\271_\341\305\320_\344\301\350_\265\351\315\247_\344\273_\267\323\247\322\271",
      "\276\303\330\350\247\271\325\351_\244\327\315_\307\321\271\313\302\330\264_\340\267\310\241\322\305! _\344\301\350_\301\325_\342\303\247\340\303\325\302\271_\341\305\320_\344\301\350_\265\351\315\247_\344\273_\267\323\247\322\271",
      "\315\325\241 _%1 _\307\321\271_\250\320_\266\326\247_\307\321\271\313\302\330\264_\340\267\310\241\322\305",
      "\304\264\331\241\322\305_\271\325\351_\344\301\350_\301\325_\312\330\264\312\321\273\264\322\313\354_\315\325\241_\341\305\351\307",
      "\307\321\271\271\325\351_\244\327\315_\316\322\342\305\307\325\271! _\265\315\271_\340\302\347\271_\340\264\347\241\346 _\250\320_\301\322_\340\305\350\271_\313\305\315\241_\313\303\327\315_\340\305\325\351\302\247",
      "\276\303\330\350\247\271\325\351_\244\327\315_\316\322\342\305\307\325\271!",
      "\316\322\342\305\307\325\271_\265\303\247_\241\321\272_\307\321\271_\312\330\264\267\351\322\302_\242\315\247_\304\264\331\343\272\344\301\351\303\350\307\247 _\315\325\241 _%1 _\307\321\271",
      "\307\321\271\271\325\351_\244\327\315_\341\312\247_\344\277_\304\264\331\313\271\322\307! _\265\315\271_\340\302\347\271_\271\321\241\303\351\315\247_\340\276\305\247_\244\303\324\312\265\354\301\322\312_\250\320_\301\322_\267\325\350_\272\351\322\271_\267\325\350_\265\241\341\265\350\247_\344\307\351",
      "\341\312\247_\344\277_\304\264\331\313\271\322\307_\250\320_\340\303\324\350\301_\276\303\330\350\247\271\325\351",
      "\341\312\247_\344\277_\304\264\331\313\271\322\307_\250\320_\340\303\324\350\301_\343\271_\315\325\241 _%1 _\307\321\271",
      "\276\303\330\350\247\271\325\351_\250\320_\340\303\324\350\301_%s",
      "\315\325\241 _%1 _\307\321\271_\250\320_\340\303\324\350\301_%s",
      "\312\300\322\276\315\322\241\322\310 (\275\271\341\305\320\313\324\301\320)",
      "\275\271_\313\324\301\320_\341\305\320_\276\322\302\330_\275\271_\277\351\322_\244\320\271\315\247_\272\271_\267\325\350\264\324\271 _(\273\324\264: _\341\313\351\247_\265\305\315\264)",
      "\250\323\271\307\271\307\321\271\265\350\315\304\264\331\241\322\305",
      "\250\323\271\307\271_\307\321\271_\242\315\247_\252\322\307\253\324\301_\343\271_\341\265\350\305\320_\304\264\331\241\322\305: _7 _(\313\271\326\350\247_\312\321\273\264\322\313\354) _\266\326\247 _42 _(\313\241_\312\321\273\264\322\313\354) _\267\330\241_\312\321\273\264\322\313\354_\250\272_\264\351\307\302_\312\330\264\312\321\273\264\322\313\354_\312\315\247_\307\321\271",
      "\305\323\264\321\272_\304\264\331\241\322\305_\267\325\350_\265\321\351\247_\344\307\351_\267\325\350_\340\267\315\303\354\342\301\312\265\321\267: _%s",
      " _",
      "\304\264\331\241\322\305 (\273\324\264: \304\264\331\303\351\315\271\265\305\315\264)",
      "\273\324\264: _\340\273\347\271_\304\264\331\303\351\315\271_\265\305\315\264_\340\313\301\327\315\271_\340\241\301_\265\351\271\251\272\321\272 _\344\301\350_\301\325_\313\324\301\320 _\275\271 _\276\322\302\330 _\343\272\344\301\351_\303\350\307\247_\313\303\327\315_\340\312\327\351\315\342\244\351\267 _\242\315\247_\343\313\301\350_\302\321\247_\315\302\331\350_\244\303\272",
      "\307\321\271\313\302\330\264\312\330\264\312\321\273\264\322\313\354",
      "\307\321\271_\267\325\350 _6 _\341\305\320 _7 _\242\315\247_\267\330\241_\312\321\273\264\322\313\354: _\344\301\350_\301\325_\342\303\247\340\303\325\302\271_\341\305\320_\344\301\350_\265\351\315\247_\344\273_\267\323\247\322\271 _\273\324\264: _\344\273_\342\303\247\340\303\325\302\271_\341\305\320_\267\323\247\322\271_\267\330\241_\307\321\271 _\316\322\342\305\307\325\271_\341\305\320_\341\312\247_\344\277_\304\264\331\313\271\322\307_\302\321\247_\301\325_\315\302\331\350",
      "\303\320\264\321\272\340\312\325\302\247\312\300\322\276\315\322\241\322\310",
      "\340\312\325\302\247_\275\271 _\313\324\301\320_\341\305\320_\277\351\322\303\351\315\247: _0 _(\340\247\325\302\272) _\266\326\247 _10 _(\264\321\247_\312\330\264)",
      "\265\321\307\340\305\327\315\241_-_\304\264\331\241\322\305",
      "\304\264\331\241\322\305_\266\331\241_\273\324\264_\344\307\351_\343\271_\265\321\307\340\305\327\315\241: _\340\273\347\271_\304\264\331\303\351\315\271_\265\305\315\264",
      "\307\321\271\313\302\330\264_\312\330\264\312\321\273\264\322\313\354_\266\331\241_\273\324\264_\344\307\351_\343\271_\265\321\307\340\305\327\315\241: _\344\273_\342\303\247\340\303\325\302\271_\341\305\320_\267\323\247\322\271_\267\330\241_\307\321\271"
    },
    { 20, // ko, cp949
      { "\277\251\270\247", "\260\241\300\273", "\260\334\277\357", "\272\275" },
      { "\277\251\270\247", "\260\241\300\273", "\260\334\277\357", "\272\275" },
      { "\277\251\270\247 \301\326\270\273", "\260\241\300\273 \301\326\270\273", "\260\334\277\357 \301\326\270\273", "\272\275 \301\326\270\273" },
      "\264\336\267\302",
      "%s, %2\300\317 \301\337 %1\300\317\302\260.",
      " (\277\302\265\265 \301\266\300\375\261\342\267\316 \260\350\300\375 \274\263\301\244\265\312)",
      "\260\350\300\375 \301\266\300\375\261\342\260\241 \276\370\300\270\270\351 \307\320\261\263\263\252 \301\367\300\345 \310\336\300\317\300\314 \276\370\275\300\264\317\264\331.",
      "\277\300\264\303\300\272 %s\300\324\264\317\264\331: \307\320\261\263\265\265 \301\367\300\345\265\265 \275\261\264\317\264\331.",
      "\263\273\300\317\300\272 %s\300\324\264\317\264\331: \307\320\261\263\265\265 \301\367\300\345\265\265 \275\261\264\317\264\331.",
      "%1\300\317 \310\304\277\241 %s\300\314 \275\303\300\333\265\313\264\317\264\331.",
      "\277\300\264\303\300\272 \260\350\300\375 \310\336\300\317\300\324\264\317\264\331: \307\320\261\263\265\265 \301\367\300\345\265\265 \275\261\264\317\264\331.",
      "\263\273\300\317\300\272 \260\350\300\375 \310\336\300\317\300\324\264\317\264\331: \307\320\261\263\265\265 \301\367\300\345\265\265 \275\261\264\317\264\331.",
      "%1\300\317 \310\304\277\241 \260\350\300\375 \310\336\300\317\300\314 \300\326\275\300\264\317\264\331.",
      "\300\314\271\370 \260\350\300\375\277\241\264\302 \264\365 \300\314\273\363 \301\326\270\273\300\314 \276\370\275\300\264\317\264\331.",
      "\277\300\264\303\300\272 \307\333\267\257\300\251! \300\372\263\341\277\241 \272\320\300\345\307\321 \276\306\300\314\265\351\300\314 \273\347\305\301\300\273 \271\336\300\270\267\257 \303\243\276\306\277\311\264\317\264\331.",
      "\263\273\300\317\300\272 \307\333\267\257\300\251!",
      "\307\333\267\257\300\251\300\272 \260\241\300\273\300\307 \270\266\301\366\270\267 \263\257, %1\300\317 \310\304\300\324\264\317\264\331.",
      "\277\300\264\303\300\272 \260\334\277\357 \272\322\272\373 \303\340\301\246! \300\372\263\341\277\241 \300\345\275\304\307\321 \301\375\277\241 \304\263\267\262 \307\325\303\242\264\334\300\314 \303\243\276\306\277\311\264\317\264\331.",
      "\263\273\300\317 \260\334\277\357 \272\322\272\373 \303\340\301\246\260\241 \275\303\300\333\265\313\264\317\264\331.",
      "%1\300\317 \310\304\277\241 \260\334\277\357 \272\322\272\373 \303\340\301\246\260\241 \275\303\300\333\265\313\264\317\264\331.",
      "\263\273\300\317\272\316\305\315 %s\300\324\264\317\264\331.",
      "%1\300\317 \310\304\277\241 %s\300\314 \275\303\300\333\265\313\264\317\264\331.",
      "\263\257\276\276 (\272\361\277\315 \264\253)",
      "\272\316\301\366\277\241 \272\361, \264\253, \263\372\277\354\260\241 \263\273\270\263\264\317\264\331 (\262\364\261\342: \307\327\273\363 \270\274\300\275)",
      "\260\350\300\375\264\347 \300\317\274\366",
      "\260\350\300\375\270\266\264\331 \275\311 \300\317\274\366: 7\300\317(1\301\326)\272\316\305\315 42\300\317(6\301\326)\261\356\301\366. \270\305\301\326 \300\314\306\262\260\243\300\307 \301\326\270\273\267\316 \263\241\263\263\264\317\264\331",
      "\277\302\265\265 \301\266\300\375\261\342\267\316 \274\263\301\244\307\321 \260\350\300\375 \274\370\274\255: %s.",
      ", ",
      "\260\350\300\375 (\262\364\261\342: \264\303 \277\251\270\247)",
      "\262\364\261\342: \277\370\267\241 \260\324\300\323\303\263\267\263 \276\360\301\246\263\252 \277\251\270\247\300\324\264\317\264\331. \264\253, \272\361, \263\372\277\354, \263\253\277\261, \304\332\306\256\260\241 \276\370\275\300\264\317\264\331. \273\365 \277\300\272\352\301\247\306\256\264\302 \261\327\264\353\267\316 \263\262\275\300\264\317\264\331",
      "\301\326\270\273 \310\336\300\317",
      "\270\305\301\326 6\300\317\302\260\277\315 7\300\317\302\260: \307\320\261\263\265\265 \301\367\300\345\265\265 \275\261\264\317\264\331. \262\364\261\342: \270\305\300\317 \307\320\261\263\277\315 \301\367\300\345\277\241 \260\251\264\317\264\331. \307\333\267\257\300\251\260\372 \260\334\277\357 \272\322\272\373 \303\340\301\246\264\302 \261\327\264\353\267\316 \277\255\270\263\264\317\264\331",
      "\263\257\276\276 \300\275\267\256",
      "\272\361, \264\253, \303\265\265\325 \274\322\270\256: 0(\271\253\300\275)\272\316\305\315 10(\303\326\264\353)\261\356\301\366",
      "\277\311\274\307 - \260\350\300\375",
      "\277\311\274\307\277\241\274\255 \260\350\300\375\300\314 \262\250\301\256 \300\326\275\300\264\317\264\331: \276\360\301\246\263\252 \277\251\270\247\300\324\264\317\264\331.",
      "\277\311\274\307\277\241\274\255 \301\326\270\273 \310\336\300\317\300\314 \262\250\301\256 \300\326\275\300\264\317\264\331: \270\305\300\317 \307\320\261\263\277\315 \301\367\300\345\277\241 \260\251\264\317\264\331."
    },
};

static const SeasonsLangText &SeasonsText()
{
    int nLang = Seasons_TextLanguage();
    for (size_t i = 0; i < sizeof s_aSeasonsText / sizeof s_aSeasonsText[0]; i++)
        if (s_aSeasonsText[i].nLang == nLang)
            return s_aSeasonsText[i];
    return s_aSeasonsText[0];                   // English
}

// the Mods options' label / help in the game language (0 weather, 1 its help, 2 days per season, 3 its help, 4 seasons,
// 5 its help, 6 weekend holidays, 7 its help, 8 weather volume, 9 its help, 10 the popup title, 11 autumn leaves, 12 its
// help, 13 / 14 its choices new (dry grass) / old (orange))
const char *Seasons_OptionText(int n)
{
    const SeasonsLangText &t = SeasonsText(), &en = s_aSeasonsText[0];
    switch (n)
    {
    case 11: return t.pOptLeaves ? t.pOptLeaves : en.pOptLeaves;
    case 12: return t.pOptLeavesHelp ? t.pOptLeavesHelp : en.pOptLeavesHelp;
    case 13: return t.pLeavesDeadGrass ? t.pLeavesDeadGrass : en.pLeavesDeadGrass;
    case 14: return t.pLeavesOrange ? t.pLeavesOrange : en.pLeavesOrange;
    case 0: return t.pOptWeather;
    case 1: return t.pOptWeatherHelp;
    case 2: return t.pOptLength;
    case 3: return t.pOptLengthHelp;
    case 4: return t.pOptSeasons;
    case 5: return t.pOptSeasonsHelp;
    case 6: return t.pOptHolidays;
    case 7: return t.pOptHolidaysHelp;
    case 8: return t.pOptVolume;
    case 9: return t.pOptVolumeHelp;
    case 10: return t.pOptTitle;
    }
    return "";
}

// pTmpl into pOut with %s = pStr, %1 = n1, %2 = n2 (byte by byte: '%' is never a trail byte of the DBCS code pages)
static void SeasonsFormat(char *pOut, size_t nOut, const char *pTmpl, const char *pStr, int n1, int n2)
{
    size_t n = 0;
    for (const char *p = pTmpl; *p && n + 1 < nOut; p++)
    {
        char szNum[16];
        const char *pIns = 0;
        if (p[0] == '%' && p[1] == 's')
            pIns = pStr ? pStr : "";
        else if (p[0] == '%' && (p[1] == '1' || p[1] == '2'))
        {
            int v = p[1] == '1' ? n1 : n2;
            unsigned int u = v < 0 ? 0u - (unsigned int)v : (unsigned int)v;
            char szRev[16];
            int k = 0;
            do { szRev[k++] = (char)('0' + u % 10); u /= 10; } while (u && k < 15);
            int j = 0;
            if (v < 0)
                szNum[j++] = '-';
            while (k > 0)
                szNum[j++] = szRev[--k];
            szNum[j] = 0;
            pIns = szNum;
        }
        if (pIns)
        {
            while (*pIns && n + 1 < nOut)
                pOut[n++] = *pIns++;
            p++;
        }
        else
            pOut[n++] = *p;
    }
    pOut[n] = 0;
}

static const char *SeasonDisplayName(int nSeason)
{
    if (nSeason < 0 || nSeason >= kSeasonCount)
        return "";
    return SeasonsText().aSeason[nSeason];
}

// ---- the icon window -------------------------------------------------------------------------------------------------

static const unsigned long kSeasonIconWinId = 0x5EA50001;
static const int kSeasonIconGap = 3;            // px between the funds text and the icon
static const int kSmileyRight = 79;             // the friend-count smiley of the panel art ends at x 77 (+ 2 px air)

struct SeasonIconState
{
    int m_nSeason;                              // shown season, -1 = hidden
    cTSPoint m_ptFunds, m_ptFriends;            // the buttons' original places (parent coordinates)
    long m_nShift;                              // how far they move left while the icon shows
};
static SeasonIconState &IconState(cTSWin *pWin) { return *(SeasonIconState *)((char *)pWin + cTSWin::kSize); }

static void ShowSeasonCalendar();

static bool __fastcall Icon_TSOnMouseDownL(cTSWin *pWin, void *, long, long, unsigned long)
{
    if (IconState(pWin).m_nSeason >= 0)         // a click shows the calendar
        ShowSeasonCalendar();
    return true;
}

static bool __fastcall Icon_TSPaint(cTSWin *pWin, void *, bool)
{
    int nSeason = IconState(pWin).m_nSeason;
    if (nSeason < 0)
        return true;
#if GAME_CC
    BlendSeasonIcon(pWin->m_pBuffer, nSeason, pWin->m_rcDraw.left, pWin->m_rcDraw.top);
    return true;
#else
    ImageRes *pStrip = SeasonIconStrip();
    if (!pStrip || !pStrip->m_Tex.m_hSet)
        return true;
    Canvas canvas(Graphics_GetCurrentTarget()->GetCurrentState());
    float fW = (float)pStrip->m_Tex.m_nWidth;
    Float2 tl = { (float)pWin->m_rcDraw.left, (float)pWin->m_rcDraw.top };
    Float2 br = { tl.x + (float)kSeasonIconSize, tl.y + (float)kSeasonIconSize };
    Float2 uvTL = { (float)(nSeason * kSeasonIconSize) / fW, 0.0f };
    Float2 uvBR = { (float)((nSeason + 1) * kSeasonIconSize) / fW, 1.0f };
    unsigned __int64 hSet = pStrip->m_Tex.m_hSet;
    canvas.DrawTexturedQuad2(hSet, tl, br, 0.0f, uvTL, uvBR, 0xFFFFFFFFu);
    return true;
#endif
}

// a new icon window: cTSWin's constructor, then our vtable (cTSWin's, with TSPaint and TSOnMouseDownL replaced; the
// RTTI pointer before it copied too)
static void *s_aIconVtbl[1 + cTSWin::kSlotCount];
static cTSWin *NewIconWin()
{
#if GAME_CC
    // the panel deletes its children: the exe's heap
    void *p = Call<void *>(A::operator_new, cTSWin::kSize + sizeof(SeasonIconState));
    if (!p)
        return 0;
#else
    void *p = operator new(cTSWin::kSize + sizeof(SeasonIconState));
#endif
    ThisCall<void>(A::cTSWin__cTSWin, p);
    cTSWin *pWin = (cTSWin *)p;
    if (!s_aIconVtbl[1])
    {
        memcpy(s_aIconVtbl, pWin->m_vptr - 1, sizeof s_aIconVtbl);
        s_aIconVtbl[1 + cTSWin::kSlotTSOnMouseDownL] = (void *)&Icon_TSOnMouseDownL;
        s_aIconVtbl[1 + cTSWin::kSlotTSPaint] = (void *)&Icon_TSPaint;
    }
    pWin->m_vptr = s_aIconVtbl + 1;
    SeasonIconState &s = IconState(pWin);
    s.m_nSeason = -1;
    s.m_ptFunds = s.m_ptFriends = cTSPoint{ 0, 0 };
    s.m_nShift = 0;
    return pWin;
}

// cSimsApp::m_pCPanel: +0x90 (2003: +0x88, as the exe's cWinViewControl::SetMode 0x53b4a0 reads it); cWinViewControl::
// SetMode shows / hides that window with the panel (ShowWindow / HideWindow, or the animated AsyncShowHideWin). Its
// position is m_rcArea (in the main window: m_rcDraw is its own paint rectangle at times). The window's top 50 px are
// see-through: SetMode lets the house view reach 50 px into it (viewport = screen height - bar height + 50).
static const long kPanelSeeThroughTop = 50;
bool Seasons_ControlPanelRect(cTSRect *pOut)
{
    cSimsApp *pApp = SimsApp();
    cTSWin *pBar = pApp ? *(cTSWin **)((char *)pApp + GA_O(0x90, 0x88)) : 0;
    if (!pBar || !pBar->GetFlag(cTSWin::kWinFlag_Visible))
        return false;
    *pOut = pBar->m_rcArea;
    if (pOut->bottom - pOut->top > kPanelSeeThroughTop)
        pOut->top += kPanelSeeThroughTop;
    return true;
}

void Seasons_PanelIconInit(cTSWin *pPanel, cTSWinBtn *pFunds, cTSWinBtn *pFriends)
{
    if (!pPanel || !pFunds || !pFriends || pPanel->GetChildWindowFromID(kSeasonIconWinId))
        return;
    cTSWin *pIcon = NewIconWin();
    if (!pIcon)
        return;
    SeasonIconState &s = IconState(pIcon);
    pIcon->m_nWinId = kSeasonIconWinId;
    s.m_ptFunds = cTSPoint{ pFunds->m_rcArea.left, pFunds->m_rcArea.top };
    s.m_ptFriends = cTSPoint{ pFriends->m_rcArea.left, pFriends->m_rcArea.top };
    s.m_nShift = kSeasonIconSize + kSeasonIconGap;
    // vertically: centred on the digits ('0' glyph box of the caption font; the cell when the font gives no offset)
    long nTop = pFunds->m_rcArea.top, nBottom = pFunds->m_rcArea.bottom;
    // 2003: no glyph-box query on the caption font (its GetCharDims is not used on the 2003 fonts, where it was seen
    // to corrupt the heap); the icon is centred on the funds button's cell
#if !GAME_CC
    if (cITSFont *pFont = pFunds->GetFont())
    {
        cTSRect rc = {};
        pFont->GetCharDims('0', &rc);
        if (rc.bottom > rc.top && rc.bottom <= pFont->TSCharHeight() + 4)
        {
            nTop = pFunds->m_rcArea.top + rc.top;
            nBottom = pFunds->m_rcArea.top + rc.bottom;
        }
    }
#endif
    long nIconTop = (nTop + nBottom - kSeasonIconSize) / 2;
    if (nIconTop < pFunds->m_rcArea.top)
        nIconTop = pFunds->m_rcArea.top;
    long nIconLeft = pFunds->m_rcArea.right - kSeasonIconSize;
    pPanel->ChildAdd(pIcon);
    pIcon->SetArea(nIconLeft, nIconTop, nIconLeft + kSeasonIconSize, nIconTop + kSeasonIconSize);
    pIcon->HideWindow();
}

// The icon sits at the right end of the funds slot; the funds text (right-aligned) moves left by m_nShift. The friend
// count (also right-aligned, its box sized for "999") moves left only as far as the funds text needs, and the icon shows
// only when the friend count's actual digits then still clear the smiley. Decided on the captions' real widths, at
// every update.
static long CaptionWidth(cTSWinBtn *pBtn)
{
    cITSFont *pFont = pBtn->GetFont();
    if (!pFont || pBtn->m_strCaption.size() == 0)
        return 0;
    return pFont->GetStringWidth(pBtn->m_strCaption.c_str(), (unsigned long)pBtn->m_strCaption.size());
}

void Seasons_PanelIconUpdate(cTSWin *pPanel, cTSWinBtn *pFunds, cTSWinBtn *pFriends)
{
    if (!pPanel || !pFunds || !pFriends)
        return;
    cTSWin *pIcon = pPanel->GetChildWindowFromID(kSeasonIconWinId);
    if (!pIcon || pIcon->m_vptr != s_aIconVtbl + 1)
        return;
    SeasonIconState &s = IconState(pIcon);
    int nSeason = -1;
    long nFriendsX = s.m_ptFriends.x;               // where the friend count goes while the icon shows
    long nFundsW = pFunds->m_rcArea.right - pFunds->m_rcArea.left;
    long nFriendsW = pFriends->m_rcArea.right - pFriends->m_rcArea.left;
    // the icon stays with the Seasons and holidays options off too: it shows summer, and its popup says
    // the seasons / holidays are switched off in the options
    if (pFunds->GetFlag(cTSWin::kWinFlag_Visible) && pFunds->m_strCaption.size() > 0 && Seasons_LotFollowsSeasons())
    {
        long nFundsTextLeft = s.m_ptFunds.x + nFundsW - s.m_nShift - CaptionWidth(pFunds);
        long nFriendsRight = s.m_ptFriends.x + nFriendsW;
        if (nFriendsRight > nFundsTextLeft - kSeasonIconGap)
            nFriendsRight = nFundsTextLeft - kSeasonIconGap;
        if (nFriendsRight - CaptionWidth(pFriends) >= kSmileyRight)
        {
            nFriendsX = nFriendsRight - nFriendsW;
            nSeason = Seasons_GetSeason();
            if (nSeason < 0 || nSeason >= kSeasonCount)
                nSeason = -1;
        }
    }
    cTSPoint ptFunds = s.m_ptFunds;
    cTSPoint ptFriends = s.m_ptFriends;
    if (nSeason >= 0)
    {
        ptFunds.x -= s.m_nShift;
        ptFriends.x = nFriendsX;
    }
    bool bMoved = false;
    if (pFunds->m_rcArea.left != ptFunds.x || pFunds->m_rcArea.top != ptFunds.y)
    {
        pFunds->TSWinMoveTo(ptFunds);
        bMoved = true;
    }
    if (pFriends->m_rcArea.left != ptFriends.x || pFriends->m_rcArea.top != ptFriends.y)
    {
        pFriends->TSWinMoveTo(ptFriends);
        bMoved = true;
    }
    if (nSeason == s.m_nSeason && !bMoved)
        return;
    bool bWasShown = s.m_nSeason >= 0;
    s.m_nSeason = nSeason;
    if (nSeason >= 0)
    {
        if (!bWasShown)
            pIcon->ShowWindow();
        pIcon->SetToolTipsText(cTSString(SeasonDisplayName(nSeason)));
        pIcon->InvalidateSelf();
    }
    else if (bWasShown)
        pIcon->HideWindow();
    pPanel->InvalidateSelf();
}

// ---- the calendar box (a click on the icon) ------------------------------------------------------------------------
// In the game language (SeasonsText). Lines: the day of the season; what is celebrated (Halloween: the last day of
// autumn; Winter Lights: the holidays of winter), today / tomorrow / in N days; the holiday (the weekend: "<season>
// weekend", as the controller's holiday notices; a forced day of the Make Holiday charm or Holiday Now: a "season
// holiday"), else the next one this season; the next season (not while a season is forced).
static void ShowSeasonCalendar()
{
    SeasonsCalendar cal;
    bool bCtl = Seasons_GetCalendar(&cal);
    const SeasonsLangText &t = SeasonsText();
    int nSeason = cal.nSeason >= 0 && cal.nSeason < kSeasonCount ? cal.nSeason : 0;
    int nNext = cal.nNextSeason >= 0 && cal.nNextSeason < kSeasonCount ? cal.nNextSeason : (nSeason + 1) % kSeasonCount;
    char szDay[512], szFeast[512], szHoliday[512], szNext[512], szRot[512], szList[256];
    szFeast[0] = szNext[0] = szRot[0] = 0;
    if (cal.nRotation >= 4096 && !cal.bSeasonsOff)  // the lot's own rotation (Thermostat "Season Rotation")
    {
        size_t nl = 0;
        szList[0] = 0;
        for (int i = 0, p = cal.nRotation % 4096; i < cal.nRotation / 4096 && i < 6; i++, p /= 4)
        {
            if (i > 0)
            {
                SeasonsFormat(szList + nl, sizeof szList - nl, "%s", t.pRotSep, 0, 0);
                nl = strlen(szList);
            }
            SeasonsFormat(szList + nl, sizeof szList - nl, "%s", t.aSeason[p % 4], 0, 0);
            nl = strlen(szList);
        }
        SeasonsFormat(szRot, sizeof szRot, t.pRotation, szList, 0, 0);
    }
    SeasonsFormat(szDay, sizeof szDay, t.pDay, t.aSeason[nSeason], cal.nDayInSeason, cal.nLen);
    if (cal.bSeasonsOff)                        // the seasons option off: always summer, no day of a season
        SeasonsFormat(szDay, sizeof szDay, t.pSeasonsOff, 0, 0, 0);
    else if (cal.bForced)
    {
        size_t n = strlen(szDay);
        SeasonsFormat(szDay + n, sizeof szDay - n, t.pForced, 0, 0, 0);
    }
    if (bCtl && !cal.bSeasonsOff)
    {
        if (cal.bHalloween)
            SeasonsFormat(szFeast, sizeof szFeast, t.pHalloweenToday, 0, 0, 0);
        else if (cal.nDaysToHalloween == 1)
            SeasonsFormat(szFeast, sizeof szFeast, t.pHalloweenTomorrow, 0, 0, 0);
        else if (cal.nDaysToHalloween > 1)
            SeasonsFormat(szFeast, sizeof szFeast, t.pHalloweenIn, 0, cal.nDaysToHalloween, 0);
        else if (cal.bWinterLights)
            SeasonsFormat(szFeast, sizeof szFeast, t.pWinterLightsToday, 0, 0, 0);
        else if (cal.nDaysToWinterLights == 1)
            SeasonsFormat(szFeast, sizeof szFeast, t.pWinterLightsTomorrow, 0, 0, 0);
        else if (cal.nDaysToWinterLights > 1)
            SeasonsFormat(szFeast, sizeof szFeast, t.pWinterLightsIn, 0, cal.nDaysToWinterLights, 0);
    }
    const char *pWeekend = t.aWeekend[nSeason];
    if (cal.bHolidaysOff)                       // the holidays option off
        SeasonsFormat(szHoliday, sizeof szHoliday, t.pHolidaysOff, 0, 0, 0);
    else if (!bCtl)
        SeasonsFormat(szHoliday, sizeof szHoliday, t.pNoController, 0, 0, 0);
    else if (cal.bHoliday)
        SeasonsFormat(szHoliday, sizeof szHoliday, cal.bHolidayForced ? t.pHolidayToday : t.pWeekendToday, pWeekend, 0, 0);
    else if (cal.nDaysToHoliday == 1)
        SeasonsFormat(szHoliday, sizeof szHoliday, cal.bNextHolidayForced ? t.pHolidayTomorrow : t.pWeekendTomorrow,
                      pWeekend, 0, 0);
    else if (cal.nDaysToHoliday > 1)
        SeasonsFormat(szHoliday, sizeof szHoliday, cal.bNextHolidayForced ? t.pHolidayIn : t.pWeekendIn, pWeekend,
                      cal.nDaysToHoliday, 0);
    else
        SeasonsFormat(szHoliday, sizeof szHoliday, t.pNoMoreWeekends, 0, 0, 0);
    if (!cal.bForced && !cal.bSeasonsOff)
        SeasonsFormat(szNext, sizeof szNext, cal.nDaysToNextSeason == 1 ? t.pNextTomorrow : t.pNextIn,
                      t.aSeasonNext[nNext], cal.nDaysToNextSeason, 0);
    char szText[2100];
    const char *apLines[5] = { szDay, szFeast, szHoliday, szNext, szRot };
    size_t n = 0;
    for (int i = 0; i < 5; i++)
    {
        if (!apLines[i][0])
            continue;
        SeasonsFormat(szText + n, sizeof szText - n, n ? "\r\n%s" : "%s", apLines[i], 0, 0);
        n = strlen(szText);
    }
    szText[n] = 0;
    SimsApp()->MessageDialog(szText, t.pTitle, kMsgSet_Ok, false);
}

// ---- hooks -------------------------------------------------------------------------------------------------------

class cWinViewControl
{
public:
#if GAME_CC
    union { GA_F(0x108, cTSWinBtn *, m_pFundsBtn) GA_F(0x1D0, cTSWinBtn *, m_pFriendCountBtn) };
#elif GAME_EA
    // the EA app build lays this class out 12 bytes shorter from +0x138 on (its Init stores the funds button at +0x15c
    // and the friend count at +0x250)
    union { GA_F(0x15C, cTSWinBtn *, m_pFundsBtn) GA_F(0x250, cTSWinBtn *, m_pFriendCountBtn) };
#else
    union { GA_F(0x168, cTSWinBtn *, m_pFundsBtn) GA_F(0x25C, cTSWinBtn *, m_pFriendCountBtn) };
#endif
    cWinViewControl() = delete;
};

// cWinViewControl::Init (every return): the season icon right of the funds, hidden until UpdateViewFromCPState shows
// it (nothing without the funds / friend-count buttons, or when the icon exists already)
ORIG(ViewControlInit, bool(__thiscall *)(cWinViewControl *));
static bool __fastcall W_ViewControlInit(cWinViewControl *p, void *)
{
    bool r = o_ViewControlInit(p);
    Seasons_PanelIconInit((cTSWin *)p, p->m_pFundsBtn, p->m_pFriendCountBtn);
    Seasons_LocalizeOptions();
    return r;
}

#if GAME_CC
// cWinViewControl::UpdateViewFromCPState (at its end): show / hide / change the season icon (2003: no other mod hooks
// this function; its entry is wrapped)
ORIG(UpdateViewFromCPState, void(__thiscall *)(cWinViewControl *, void *));
static void __fastcall W_UpdateViewFromCPState(cWinViewControl *p, void *, void *pState)
{
    o_UpdateViewFromCPState(p, pState);
    Seasons_PanelIconUpdate((cTSWin *)p, p->m_pFundsBtn, p->m_pFriendCountBtn);
}
#else
// cWinViewControl::UpdateViewFromCPState (at its end): show / hide / change the season icon. Its entry is left alone
// (4 Stories detours it); both epilogues jump here.
static void __cdecl Q_UpdateViewEnd(cWinViewControl *p)
{
    Seasons_PanelIconUpdate((cTSWin *)p, p->m_pFundsBtn, p->m_pFriendCountBtn);
}
// ASM: replaces `pop edi; pop esi; pop ebx; mov esp, ebp` (5 bytes) before `pop ebp; ret 4` in both epilogues; edi =
// this. Updates the icon (cdecl: ebx / esi / edi / ebp kept), then finishes the epilogue (the function returns void).
__declspec(naked) static void S_UpdateViewEnd()
{
    __asm
    {
        push edi
        call Q_UpdateViewEnd
        add esp, 4
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret 4
    }
}
#endif

const Hook g_PanelHooks[] = {
    WRAP(cWinViewControl__Init,                     W_ViewControlInit, o_ViewControlInit),
#if GAME_CC
    WRAP(cWinViewControl__UpdateViewFromCPState,    W_UpdateViewFromCPState, o_UpdateViewFromCPState),
#else
    JMP_STUB(UV_Tail1,                              S_UpdateViewEnd),
    JMP_STUB(UV_Tail2,                              S_UpdateViewEnd),
#endif
};
const size_t g_nPanelHooks = sizeof g_PanelHooks / sizeof g_PanelHooks[0];
