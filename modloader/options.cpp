// options.cpp - the mods' options (SimsLoaderApi::RegisterOption and friends): one table of every registered option,
// kept in one ini file, mods\options.ini ([mod] key=value). The file is read when an option is registered and written
// on every change. When the game folder is not writable (an EA app install in Program Files) the file lives next to
// mod.log in Saved Games\Electronic Arts\The Sims 25.
#include <windows.h>
#include <shlobj.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include "simsmod.h"
#include "log.h"
#include "options.h"

namespace
{
    struct Option
    {
        std::string mod, key, label, help;
        std::vector<std::string> choices;
        std::vector<const char *> choicePtrs;
        SimsModOption desc;                     // points into the strings above
        int value;
        void (*onChange)(const char *, const char *, int, void *);
        void *ctx;
    };

    CRITICAL_SECTION s_cs;
    std::vector<Option *> s_Options;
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

    // the descriptor of o, pointing at o's own copies of the strings
    void Rebuild(Option &o)
    {
        o.choicePtrs.clear();
        for (const std::string &s : o.choices)
            o.choicePtrs.push_back(s.c_str());
        o.desc.mod = o.mod.c_str();
        o.desc.key = o.key.c_str();
        o.desc.label = o.label.c_str();
        o.desc.help = o.help.empty() ? 0 : o.help.c_str();
        o.desc.choices = o.choicePtrs.empty() ? 0 : o.choicePtrs.data();
        o.desc.nChoices = (int)o.choicePtrs.size();
    }

    int Clamp(const SimsModOption &d, int v)
    {
        switch (d.type)
        {
        case SIMSMOD_OPT_BOOL: return v ? 1 : 0;
        case SIMSMOD_OPT_INT: return v < d.min ? d.min : (v > d.max ? d.max : v);
        case SIMSMOD_OPT_CHOICE: return v < 0 || v >= d.nChoices ? (d.def >= 0 && d.def < d.nChoices ? d.def : 0) : v;
        }
        return v;
    }

    Option *Find(const char *pszMod, const char *pszKey)
    {
        for (Option *p : s_Options)
            if (!_stricmp(p->mod.c_str(), pszMod) && !_stricmp(p->key.c_str(), pszKey))
                return p;
        return 0;
    }

    void Save(const Option &o)
    {
        char sz[16];
        _snprintf_s(sz, sizeof sz, _TRUNCATE, "%d", o.value);
        if (!WritePrivateProfileStringA(o.mod.c_str(), o.key.c_str(), sz, s_szIni))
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
            p = new Option;
            s_Options.push_back(p);
        }
        p->mod = pOpt->mod;
        p->key = pOpt->key;
        p->label = pOpt->label ? pOpt->label : pOpt->key;
        p->help = pOpt->help ? pOpt->help : "";
        p->choices.clear();
        for (int i = 0; pOpt->type == SIMSMOD_OPT_CHOICE && pOpt->choices && i < pOpt->nChoices; i++)
            p->choices.push_back(pOpt->choices[i] ? pOpt->choices[i] : "");
        p->desc = *pOpt;
        if (p->desc.type == SIMSMOD_OPT_INT && p->desc.step <= 0)
            p->desc.step = 1;
        Rebuild(*p);
        p->onChange = onChange;
        p->ctx = ctx;
        if (bNew)
        {
            // the saved value, else the default (a missing key reads as the default)
            const int kMissing = (int)0x80000001;
            int v = (int)GetPrivateProfileIntA(p->mod.c_str(), p->key.c_str(), kMissing, s_szIni);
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
        std::string mod, key;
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
            mod = p->mod;
            key = p->key;
        }
        Log("option %s.%s = %d", mod.c_str(), key.c_str(), v);
        if (onChange)
            onChange(mod.c_str(), key.c_str(), v, ctx);       // outside the lock: it may read options
        return true;
    }

    int __cdecl Api_OptionCount()
    {
        Lock lock;
        return (int)s_Options.size();
    }

    const SimsModOption *__cdecl Api_OptionAt(int i, int *pValue)
    {
        Lock lock;
        if (i < 0 || i >= (int)s_Options.size())
            return 0;
        if (pValue)
            *pValue = s_Options[i]->value;
        return &s_Options[i]->desc;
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
        PWSTR pszSaved = 0;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_SavedGames, KF_FLAG_CREATE, 0, &pszSaved)))
        {
            char dir[MAX_PATH];
            _snprintf_s(dir, sizeof dir, _TRUNCATE, "%ls\\Electronic Arts", pszSaved);
            CreateDirectoryA(dir, 0);
            _snprintf_s(s_szIni, sizeof s_szIni, _TRUNCATE, "%ls\\Electronic Arts\\The Sims 25\\options.ini", pszSaved);
            _snprintf_s(dir, sizeof dir, _TRUNCATE, "%ls\\Electronic Arts\\The Sims 25", pszSaved);
            CreateDirectoryA(dir, 0);
        }
        CoTaskMemFree(pszSaved);
        Log("options: the mods folder is not writable, options are kept in %s", s_szIni);
    }
    pApi->RegisterOption = Api_RegisterOption;
    pApi->GetOption = Api_GetOption;
    pApi->SetOption = Api_SetOption;
    pApi->OptionCount = Api_OptionCount;
    pApi->OptionAt = Api_OptionAt;
}
