// options.cpp - the mods' options (SimsLoaderApi::RegisterOption and friends): one table of every registered option,
// kept in one ini file, mods\options.ini ([mod] key=value). The file is read when an option is registered and written
// on every change. When the game folder is not writable (an EA app install in Program Files) the file lives next to
// mod.log in Saved Games\Electronic Arts\The Sims 25.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "simsmod.h"
#include "log.h"
#include "options.h"

namespace
{
    // plain C memory (no STL): the Windows 98 build of the loader has no C++ library
    char *Dup(const char *psz)
    {
        size_t n = strlen(psz) + 1;
        char *p = (char *)malloc(n);
        if (p)
            memcpy(p, psz, n);
        return p;
    }

    struct Option
    {
        char *mod, *key, *label, *help;
        char **choices;
        int nChoices;
        SimsModOption desc;                     // points into the strings above
        int value;
        bool bSaveName;                         // SIMSMOD_OPT_SAVE_NAME: the ini keeps the choice's name
        void (*onChange)(const char *, const char *, int, void *);
        void *ctx;
    };

    CRITICAL_SECTION s_cs;
    Option **s_ppOptions;
    int s_nOptions, s_nCap;
    char s_szIni[MAX_PATH];

    struct Lock
    {
        Lock() { EnterCriticalSection(&s_cs); }
        ~Lock() { LeaveCriticalSection(&s_cs); }
    };

    bool Writable(const char *pszPath)
    {
        HANDLE h = CreateFileA(pszPath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_ALWAYS,
                               FILE_ATTRIBUTE_NORMAL, 0);
        if (h == INVALID_HANDLE_VALUE)
            return false;
        CloseHandle(h);
        return true;
    }

    void FreeStrings(Option &o)
    {
        free(o.mod); free(o.key); free(o.label); free(o.help);
        for (int i = 0; i < o.nChoices; i++)
            free(o.choices[i]);
        free(o.choices);
        o.mod = o.key = o.label = o.help = 0;
        o.choices = 0;
        o.nChoices = 0;
    }

    // the descriptor of o, pointing at o's own copies of the strings
    void Rebuild(Option &o)
    {
        o.desc.mod = o.mod;
        o.desc.key = o.key;
        o.desc.label = o.label;
        o.desc.help = o.help && o.help[0] ? o.help : 0;
        o.desc.choices = o.nChoices ? o.choices : 0;
        o.desc.nChoices = o.nChoices;
    }

    int Clamp(const SimsModOption &d, int v)
    {
        switch (d.type)
        {
        case SIMSMOD_OPT_BOOL: return v ? 1 : 0;
        case SIMSMOD_OPT_INT: return v < d.min ? d.min : (v > d.max ? d.max : v);
        case SIMSMOD_OPT_CHOICE: return v < 0 || v >= d.nChoices ? (d.def >= 0 && d.def < d.nChoices ? d.def : 0) : v;
        case SIMSMOD_OPT_TITLE: return 0;       // a title has no value
        }
        return v;
    }

    Option *Find(const char *pszMod, const char *pszKey)
    {
        for (int i = 0; i < s_nOptions; i++)
            if (!_stricmp(s_ppOptions[i]->mod, pszMod) && !_stricmp(s_ppOptions[i]->key, pszKey))
                return s_ppOptions[i];
        return 0;
    }

    // a SIMSMOD_OPT_SAVE_NAME option's saved value: the index of the saved name (case ignored), else kMissing (no value,
    // or a name that is no longer a choice)
    int SavedChoice(const Option &o, int kMissing)
    {
        char sz[256];
        GetPrivateProfileStringA(o.mod, o.key, "", sz, sizeof sz, s_szIni);
        for (int i = 0; sz[0] && i < o.nChoices; i++)
            if (!_stricmp(o.choices[i], sz))
                return i;
        return kMissing;
    }

    void Save(const Option &o)
    {
        char sz[16];
        _snprintf_s(sz, sizeof sz, _TRUNCATE, "%d", o.value);
        const char *pszValue = o.bSaveName && o.value >= 0 && o.value < o.nChoices ? o.choices[o.value] : sz;
        if (!WritePrivateProfileStringA(o.mod, o.key, pszValue, s_szIni))
            Log("options: could not write %s (error %lu)", s_szIni, GetLastError());
    }

    int __cdecl Api_RegisterOption(const SimsModOption *pOpt, void (*onChange)(const char *, const char *, int, void *),
                                   void *ctx)
    {
        if (!pOpt || !pOpt->mod || !pOpt->key)
            return pOpt ? pOpt->def : 0;
        Lock lock;
        Option *p = Find(pOpt->mod, pOpt->key);
        bool bNew = !p;
        if (bNew)
        {
            if (s_nOptions == s_nCap)
            {
                int nCap = s_nCap ? s_nCap * 2 : 16;
                Option **pp = (Option **)realloc(s_ppOptions, nCap * sizeof(Option *));
                if (!pp)
                    return pOpt->def;
                s_ppOptions = pp;
                s_nCap = nCap;
            }
            p = (Option *)calloc(1, sizeof(Option));
            if (!p)
                return pOpt->def;
            s_ppOptions[s_nOptions++] = p;
        }
        else
            FreeStrings(*p);
        p->mod = Dup(pOpt->mod);
        p->key = Dup(pOpt->key);
        p->label = Dup(pOpt->label ? pOpt->label : pOpt->key);
        p->help = Dup(pOpt->help ? pOpt->help : "");
        p->bSaveName = pOpt->type == (SIMSMOD_OPT_CHOICE | SIMSMOD_OPT_SAVE_NAME);
        int type = p->bSaveName ? SIMSMOD_OPT_CHOICE : pOpt->type;      // the popup sees a plain choice
        if (type == SIMSMOD_OPT_CHOICE && pOpt->choices && pOpt->nChoices > 0)
        {
            p->choices = (char **)calloc(pOpt->nChoices, sizeof(char *));
            for (int i = 0; p->choices && i < pOpt->nChoices; i++)
                p->choices[p->nChoices++] = Dup(pOpt->choices[i] ? pOpt->choices[i] : "");
        }
        p->desc = *pOpt;
        p->desc.type = type;
        if (p->desc.type == SIMSMOD_OPT_INT && p->desc.step <= 0)
            p->desc.step = 1;
        Rebuild(*p);
        p->onChange = onChange;
        p->ctx = ctx;
        if (bNew)
        {
            // the saved value, else the default (a missing key reads as the default)
            const int kMissing = (int)0x80000001;
            int v = p->bSaveName ? SavedChoice(*p, kMissing) : (int)GetPrivateProfileIntA(p->mod, p->key, kMissing, s_szIni);
            p->value = Clamp(p->desc, v == kMissing ? p->desc.def : v);
        }
        else
            p->value = Clamp(p->desc, p->value);
        return p->value;
    }

    int __cdecl Api_GetOption(const char *pszMod, const char *pszKey, int fallback)
    {
        Lock lock;
        Option *p = pszMod && pszKey ? Find(pszMod, pszKey) : 0;
        return p ? p->value : fallback;
    }

    bool __cdecl Api_SetOption(const char *pszMod, const char *pszKey, int value)
    {
        void (*onChange)(const char *, const char *, int, void *) = 0;
        void *ctx = 0;
        char mod[128], key[128];
        int v;
        {
            Lock lock;
            Option *p = pszMod && pszKey ? Find(pszMod, pszKey) : 0;
            if (!p)
                return false;
            v = Clamp(p->desc, value);
            if (v == p->value)
                return true;
            p->value = v;
            Save(*p);
            onChange = p->onChange;
            ctx = p->ctx;
            lstrcpynA(mod, p->mod, sizeof mod);
            lstrcpynA(key, p->key, sizeof key);
        }
        Log("option %s.%s = %d", mod, key, v);
        if (onChange)
            onChange(mod, key, v, ctx);                     // outside the lock: it may read options
        return true;
    }

    int __cdecl Api_OptionCount()
    {
        Lock lock;
        return s_nOptions;
    }

    const SimsModOption *__cdecl Api_OptionAt(int i, int *pValue)
    {
        Lock lock;
        if (i < 0 || i >= s_nOptions)
            return 0;
        if (pValue)
            *pValue = s_ppOptions[i]->value;
        return &s_ppOptions[i]->desc;
    }
}

void Options_Init(const char *pszExeDir, SimsLoaderApi *pApi)
{
    InitializeCriticalSection(&s_cs);
    char szMods[MAX_PATH];
    _snprintf_s(szMods, sizeof szMods, _TRUNCATE, "%s\\mods", pszExeDir);
    _snprintf_s(s_szIni, sizeof s_szIni, _TRUNCATE, "%s\\options.ini", szMods);
    if (!Writable(s_szIni))
    {
        // the game folder is read-only for the game: next to the fallback mod.log
        char dir[MAX_PATH];
        if (Log_SavedGamesDir(dir, sizeof dir))
            _snprintf_s(s_szIni, sizeof s_szIni, _TRUNCATE, "%s\\options.ini", dir);
        Log("options: the mods folder is not writable, options are kept in %s", s_szIni);
    }
    pApi->RegisterOption = Api_RegisterOption;
    pApi->GetOption = Api_GetOption;
    pApi->SetOption = Api_SetOption;
    pApi->OptionCount = Api_OptionCount;
    pApi->OptionAt = Api_OptionAt;
    pApi->optionFeatures = SIMSMOD_OPTF_SAVE_NAME;
}
