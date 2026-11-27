// rt98.cpp - a small C/C++ runtime in place of Visual Studio's, so a DLL built with today's compiler loads on
// Windows 98: Visual Studio's runtime calls Windows functions 98 does not have (EncodePointer, FlsAlloc, ...), and 98
// refuses a DLL whose imports it cannot resolve. Built with /Zl /GS- /EHs-c- /arch:IA32 and linked with /NODEFAULTLIB;
// see build98.txt. It has what the loader and simple mods use:
//   - the DLL entry point: C++ static constructors, DllMain, atexit / static destructors
//   - new / delete (process heap), memcpy / memset / memmove / memcmp, the str* functions below
//   - the printf family (sprintf, _snprintf_s, vsnprintf, ...): %d %i %u %x %X %o %c %s %ls %p %f %e %g %%, flags,
//     width, precision, h hh l ll I64 z
//   - the helpers the compiler calls: 64-bit multiply / divide / shifts, double to integer, stack probe (_chkstk),
//     the /GS cookie, _fltused, _purecall
// Every Windows function it calls exists on Windows 95.
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

#pragma warning(disable : 4100 4731)

extern "C" {

int _fltused = 0x9875;

static unsigned long long UDivMod(unsigned long long n, unsigned long long d, unsigned long long *pRem);

// ---- memory and strings (asm bodies: the compiler would turn a C loop back into a call to the same function) ----
#pragma function(memcpy, memset, memmove, memcmp, strlen, strcmp, strcpy, strcat)

void *__cdecl memcpy(void *dst, const void *src, size_t n)
{
    __asm { mov edi, dst
            mov esi, src
            mov ecx, n
            cld
            rep movsb }
    return dst;
}

void *__cdecl memmove(void *dst, const void *src, size_t n)
{
    if ((char *)dst <= (const char *)src || (char *)dst >= (const char *)src + n)
        return memcpy(dst, src, n);
    __asm { mov edi, dst
            mov esi, src
            mov ecx, n
            lea edi, [edi + ecx - 1]
            lea esi, [esi + ecx - 1]
            std
            rep movsb
            cld }
    return dst;
}

void *__cdecl memset(void *dst, int c, size_t n)
{
    __asm { mov edi, dst
            mov eax, c
            mov ecx, n
            cld
            rep stosb }
    return dst;
}

int __cdecl memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *p = (const unsigned char *)a, *q = (const unsigned char *)b;
    for (; n; --n, ++p, ++q)
        if (*p != *q)
            return *p < *q ? -1 : 1;
    return 0;
}

size_t __cdecl strlen(const char *s)
{
    const char *p = s;
    while (*p)
        ++p;
    return (size_t)(p - s);
}

int __cdecl strcmp(const char *a, const char *b)
{
    for (; *a && *a == *b; ++a, ++b) {}
    return (unsigned char)*a - (unsigned char)*b;
}

int __cdecl strncmp(const char *a, const char *b, size_t n)
{
    for (; n; --n, ++a, ++b)
        if (*a != *b || !*a)
            return (unsigned char)*a - (unsigned char)*b;
    return 0;
}

static int Lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

int __cdecl _stricmp(const char *a, const char *b)
{
    for (;; ++a, ++b)
    {
        int x = Lower((unsigned char)*a), y = Lower((unsigned char)*b);
        if (x != y || !x)
            return x - y;
    }
}

int __cdecl _strnicmp(const char *a, const char *b, size_t n)
{
    for (; n; --n, ++a, ++b)
    {
        int x = Lower((unsigned char)*a), y = Lower((unsigned char)*b);
        if (x != y || !x)
            return x - y;
    }
    return 0;
}

_CONST_RETURN char *__cdecl strchr(const char *s, int c)
{
    for (;; ++s)
    {
        if (*s == (char)c)
            return (char *)s;
        if (!*s)
            return 0;
    }
}

_CONST_RETURN char *__cdecl strrchr(const char *s, int c)
{
    const char *r = 0;
    for (;; ++s)
    {
        if (*s == (char)c)
            r = s;
        if (!*s)
            return (char *)r;
    }
}

_CONST_RETURN char *__cdecl strstr(const char *s, const char *t)
{
    size_t n = strlen(t);
    for (; *s; ++s)
        if (!strncmp(s, t, n))
            return (char *)s;
    return n ? 0 : (char *)s;
}

char *__cdecl strcpy(char *d, const char *s)
{
    char *r = d;
    while ((*d++ = *s++) != 0) {}
    return r;
}

char *__cdecl strcat(char *d, const char *s)
{
    strcpy(d + strlen(d), s);
    return d;
}

char *__cdecl strncpy(char *d, const char *s, size_t n)
{
    size_t i = 0;
    for (; i < n && s[i]; ++i)
        d[i] = s[i];
    for (; i < n; ++i)
        d[i] = 0;
    return d;
}

int __cdecl strcpy_s(char *d, size_t n, const char *s)
{
    size_t k = strlen(s);
    if (!d || !n)
        return 22;
    if (k >= n)
    {
        d[0] = 0;
        return 34;
    }
    memcpy(d, s, k + 1);
    return 0;
}

int __cdecl strcat_s(char *d, size_t n, const char *s)
{
    size_t k = d ? strlen(d) : 0;
    return k < n ? strcpy_s(d + k, n - k, s) : 22;
}

int __cdecl strncpy_s(char *d, size_t n, const char *s, size_t count)
{
    if (!d || !n)
        return 22;
    size_t k = 0;
    while (k < count && s[k] && k + 1 < n)
        ++k;
    memcpy(d, s, k);
    d[k] = 0;
    return 0;
}

int __cdecl tolower(int c) { return Lower(c); }
int __cdecl toupper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
int __cdecl isdigit(int c) { return c >= '0' && c <= '9'; }
int __cdecl isspace(int c) { return c == ' ' || (c >= 9 && c <= 13); }

long __cdecl strtol(const char *s, char **end, int base)
{
    while (isspace((unsigned char)*s))
        ++s;
    int neg = 0;
    if (*s == '-' || *s == '+')
        neg = *s++ == '-';
    if ((base == 0 || base == 16) && s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        s += 2, base = 16;
    else if (base == 0)
        base = s[0] == '0' ? 8 : 10;
    unsigned long v = 0;
    for (;; ++s)
    {
        int c = (unsigned char)*s, d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10
                                                                    : c >= 'A' && c <= 'Z' ? c - 'A' + 10 : 99;
        if (d >= base)
            break;
        v = v * base + d;
    }
    if (end)
        *end = (char *)s;
    return neg ? -(long)v : (long)v;
}

int __cdecl atoi(const char *s) { return (int)strtol(s, 0, 10); }

// ---- rand (Visual C++'s formula, one sequence for the process) and time ----
static unsigned s_nRandSeed = 1;
void __cdecl srand(unsigned seed) { s_nRandSeed = seed; }
int __cdecl rand()
{
    s_nRandSeed = s_nRandSeed * 214013u + 2531011u;
    return (int)((s_nRandSeed >> 16) & 0x7fff);
}

// seconds since 1970-01-01 UTC (FILETIME: 100 ns steps since 1601)
long long __cdecl _time64(long long *pt)
{
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    unsigned long long t = ((unsigned long long)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    long long r = (long long)UDivMod(t - 116444736000000000ull, 10000000ull, 0);
    if (pt)
        *pt = r;
    return r;
}
long __cdecl _time32(long *pt)
{
    long r = (long)_time64(0);
    if (pt)
        *pt = r;
    return r;
}

// ---- heap ----
void *__cdecl malloc(size_t n) { return HeapAlloc(GetProcessHeap(), 0, n ? n : 1); }
void *__cdecl calloc(size_t n, size_t k) { return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, n * k ? n * k : 1); }
void __cdecl free(void *p)
{
    if (p)
        HeapFree(GetProcessHeap(), 0, p);
}
void *__cdecl realloc(void *p, size_t n)
{
    if (!p)
        return malloc(n);
    if (!n)
    {
        free(p);
        return 0;
    }
    return HeapReAlloc(GetProcessHeap(), 0, p, n);
}

char *__cdecl _strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p)
        memcpy(p, s, n);
    return p;
}

// ---- 64-bit arithmetic (the compiler calls these for long long * / % and shifts by a variable) ----
__declspec(naked) void _allmul()
{
    __asm {
        mov eax, [esp + 8]
        mov ecx, [esp + 16]
        or ecx, eax
        mov ecx, [esp + 12]
        jnz hard
        mov eax, [esp + 4]
        mul ecx
        ret 16
    hard:
        push ebx
        mul ecx
        mov ebx, eax
        mov eax, [esp + 8]
        mul dword ptr [esp + 20]
        add ebx, eax
        mov eax, [esp + 8]
        mul ecx
        add edx, ebx
        pop ebx
        ret 16
    }
}

// unsigned 64-bit divide, shift and subtract (only 32-bit operations and constant shifts, which the compiler inlines)
static unsigned long long UDivMod(unsigned long long n, unsigned long long d, unsigned long long *pRem)
{
    unsigned long long q = 0, r = 0;
    if (d)
        for (int i = 63; i >= 0; --i)
        {
            r = (r << 1) | (i >= 32 ? (((unsigned)(n >> 32)) >> (i - 32)) & 1 : (((unsigned)n) >> i) & 1);
            q <<= 1;
            if (r >= d)
            {
                r -= d;
                q |= 1;
            }
        }
    if (pRem)
        *pRem = r;
    return q;
}

static unsigned long long __stdcall UDiv(unsigned long long n, unsigned long long d) { return UDivMod(n, d, 0); }
static unsigned long long __stdcall URem(unsigned long long n, unsigned long long d)
{
    unsigned long long r;
    UDivMod(n, d, &r);
    return r;
}
static long long __stdcall SDiv(long long n, long long d)
{
    bool neg = (n < 0) != (d < 0);
    unsigned long long q = UDivMod(n < 0 ? 0 - (unsigned long long)n : n, d < 0 ? 0 - (unsigned long long)d : d, 0);
    return neg ? 0 - (long long)q : (long long)q;
}
static long long __stdcall SRem(long long n, long long d)
{
    unsigned long long r;
    UDivMod(n < 0 ? 0 - (unsigned long long)n : n, d < 0 ? 0 - (unsigned long long)d : d, &r);
    return n < 0 ? 0 - (long long)r : (long long)r;
}

__declspec(naked) void _aulldiv() { __asm jmp UDiv }
__declspec(naked) void _aullrem() { __asm jmp URem }
__declspec(naked) void _alldiv() { __asm jmp SDiv }
__declspec(naked) void _allrem() { __asm jmp SRem }

// quotient in edx:eax, remainder in ebx:ecx
static unsigned long long s_nDvrmRem;
static unsigned long long __stdcall UDvrm(unsigned long long n, unsigned long long d) { return UDivMod(n, d, &s_nDvrmRem); }
__declspec(naked) void _aulldvrm()
{
    __asm {
        push [esp + 16]
        push [esp + 16]
        push [esp + 16]
        push [esp + 16]
        call UDvrm
        mov ecx, dword ptr [s_nDvrmRem]
        mov ebx, dword ptr [s_nDvrmRem + 4]
        ret 16
    }
}

__declspec(naked) void _allshl()
{
    __asm {
        cmp cl, 64
        jae zero
        cmp cl, 32
        jae more
        shld edx, eax, cl
        shl eax, cl
        ret
    more:
        mov edx, eax
        xor eax, eax
        and cl, 31
        shl edx, cl
        ret
    zero:
        xor eax, eax
        xor edx, edx
        ret
    }
}

__declspec(naked) void _aullshr()
{
    __asm {
        cmp cl, 64
        jae zero
        cmp cl, 32
        jae more
        shrd eax, edx, cl
        shr edx, cl
        ret
    more:
        mov eax, edx
        xor edx, edx
        and cl, 31
        shr eax, cl
        ret
    zero:
        xor eax, eax
        xor edx, edx
        ret
    }
}

__declspec(naked) void _allshr()
{
    __asm {
        cmp cl, 64
        jae sign
        cmp cl, 32
        jae more
        shrd eax, edx, cl
        sar edx, cl
        ret
    more:
        mov eax, edx
        sar edx, 31
        and cl, 31
        sar eax, cl
        ret
    sign:
        sar edx, 31
        mov eax, edx
        ret
    }
}

// ---- double to integer: st(0) -> edx:eax, truncated (the x87 rounds to nearest unless told otherwise) ----
__declspec(naked) void _ftol2()
{
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 16
        fnstcw word ptr [esp]
        mov ax, word ptr [esp]
        or ax, 0C00h
        mov word ptr [esp + 2], ax
        fldcw word ptr [esp + 2]
        fistp qword ptr [esp + 4]
        fldcw word ptr [esp]
        mov eax, [esp + 4]
        mov edx, [esp + 8]
        leave
        ret
    }
}
__declspec(naked) void _ftol2_sse() { __asm jmp _ftol2 }
__declspec(naked) void _ftol() { __asm jmp _ftol2 }

// unsigned: values from 2^63 up do not fit fistp, take 2^63 off first
static const double s_d2p63 = 9223372036854775808.0;
__declspec(naked) void _ftoul2_legacy()
{
    __asm {
        fld qword ptr [s_d2p63]
        fcomp st(1)
        fnstsw ax
        sahf
        ja small
        fsub qword ptr [s_d2p63]
        call _ftol2
        add edx, 80000000h
        ret
    small:
        jmp _ftol2
    }
}

// ---- stack probe for frames over a page (a guard page must be touched in order) ----
__declspec(naked) void _chkstk()
{
    __asm {
        push ecx
        lea ecx, [esp + 4]
        sub ecx, eax
        sbb eax, eax
        not eax
        and ecx, eax
        mov eax, esp
        and eax, 0FFFFF000h
    cs10:
        cmp ecx, eax
        jb cs20
        mov eax, ecx
        pop ecx
        xchg esp, eax
        mov eax, dword ptr [eax]
        mov dword ptr [esp], eax
        ret
    cs20:
        sub eax, 1000h
        test dword ptr [eax], eax
        jmp cs10
    }
}
__declspec(naked) void _alloca_probe() { __asm jmp _chkstk }

// ---- /GS (on by default in cl) ----
UINT_PTR __security_cookie = 0xBB40E64E;
void __fastcall __security_check_cookie(UINT_PTR cookie)
{
    if (cookie != __security_cookie)
        ExitProcess(0xC0000409);
}
void __cdecl __report_rangecheckfailure() { ExitProcess(0xC0000409); }

int __cdecl _purecall()
{
    ExitProcess(0xC0000025);
    return 0;
}

// ---- C++ static constructors (.CRT$XC*) and atexit / static destructors ----
typedef void(__cdecl *PVFV)();
typedef int(__cdecl *PIFV)();
#pragma section(".CRT$XCA", long, read)
#pragma section(".CRT$XCZ", long, read)
#pragma section(".CRT$XIA", long, read)
#pragma section(".CRT$XIZ", long, read)
__declspec(allocate(".CRT$XCA")) PVFV rt98_xc_a[] = { 0 };
__declspec(allocate(".CRT$XCZ")) PVFV rt98_xc_z[] = { 0 };
__declspec(allocate(".CRT$XIA")) PIFV rt98_xi_a[] = { 0 };
__declspec(allocate(".CRT$XIZ")) PIFV rt98_xi_z[] = { 0 };
#pragma comment(linker, "/merge:.CRT=.rdata")

static PVFV *s_pAtExit;
static int s_nAtExit, s_nAtExitCap;

int __cdecl atexit(PVFV pfn)
{
    if (s_nAtExit == s_nAtExitCap)
    {
        int nCap = s_nAtExitCap ? s_nAtExitCap * 2 : 32;
        PVFV *p = (PVFV *)realloc(s_pAtExit, nCap * sizeof(PVFV));
        if (!p)
            return -1;
        s_pAtExit = p;
        s_nAtExitCap = nCap;
    }
    s_pAtExit[s_nAtExit++] = pfn;
    return 0;
}

static void RunInit()
{
    for (PIFV *p = rt98_xi_a; p < rt98_xi_z; ++p)
        if (*p)
            (*p)();
    for (PVFV *p = rt98_xc_a; p < rt98_xc_z; ++p)
        if (*p)
            (*p)();
}

static void RunExit()
{
    while (s_nAtExit > 0)
        s_pAtExit[--s_nAtExit]();
    free(s_pAtExit);
    s_pAtExit = 0;
    s_nAtExitCap = 0;
}

BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID);

// a mod without a DllMain gets this one
BOOL WINAPI rt98_DefaultDllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
#pragma comment(linker, "/alternatename:_DllMain@12=_rt98_DefaultDllMain@12")

BOOL WINAPI _DllMainCRTStartup(HINSTANCE hinst, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH)
        RunInit();
    BOOL r = DllMain(hinst, reason, reserved);
    if (reason == DLL_PROCESS_DETACH || (reason == DLL_PROCESS_ATTACH && !r))
        RunExit();
    return r;
}

} // extern "C"

// ---- math (x87): the compiler's intrinsic forms take and return st(0) (two arguments: st(1), st(0)) ----
extern "C" {
__declspec(naked) void _CIsin() { __asm fsin __asm ret }
__declspec(naked) void _CIcos() { __asm fcos __asm ret }
__declspec(naked) void _CItan() { __asm fptan __asm fstp st(0) __asm ret }
__declspec(naked) void _CIsqrt() { __asm fsqrt __asm ret }
__declspec(naked) void _CIatan() { __asm fld1 __asm fpatan __asm ret }
// atan2(y, x): st(1) = y, st(0) = x; fpatan is atan(st(1) / st(0)) with the quadrant
__declspec(naked) void _CIatan2() { __asm fpatan __asm ret }
// fmod(x, y): st(1) = x, st(0) = y; fprem wants x in st(0)
__declspec(naked) void _CIfmod()
{
    __asm {
        fxch st(1)
    again:
        fprem
        fnstsw ax
        sahf
        jp again
        fstp st(1)
        ret
    }
}
// e^x = 2^(x log2 e), split in whole and fraction (f2xm1 takes |f| <= 1)
__declspec(naked) void _CIexp()
{
    __asm {
        fldl2e
        fmulp st(1), st
        fld st
        frndint
        fsub st(1), st
        fxch st(1)
        f2xm1
        fld1
        faddp st(1), st
        fscale
        fstp st(1)
        ret
    }
}
__declspec(naked) void _CIlog() { __asm fldln2 __asm fxch st(1) __asm fyl2x __asm ret }
__declspec(naked) void _CIlog10() { __asm fldlg2 __asm fxch st(1) __asm fyl2x __asm ret }
static double __cdecl RoundWith(double x, unsigned short nMode)
{
    unsigned short cw, cw2;
    __asm fnstcw cw
    cw2 = (unsigned short)((cw & ~0x0C00) | nMode);
    double r;
    __asm {
        fldcw cw2
        fld x
        frndint
        fstp r
        fldcw cw
    }
    return r;
}
#pragma function(floor, ceil)
double __cdecl floor(double x) { return RoundWith(x, 0x0400); }
double __cdecl ceil(double x) { return RoundWith(x, 0x0800); }
double __cdecl trunc(double x) { return RoundWith(x, 0x0C00); }

// ---- throw (no catch): code built here has no C++ exception handling of its own, but a mod may throw to a catch in
// the game (the game's interpreter catches its error codes). A throw is a Windows exception with Visual C++'s code
// and its description of the thrown type, the same on every Visual C++ since 1993, so the game's own handler catches
// it as if it had thrown it itself. Frames of rt98 code in between are left without running destructors.
__declspec(noreturn) void __stdcall _CxxThrowException(void *pObject, _ThrowInfo *pThrowInfo)
{
    ULONG_PTR args[3] = { 0x19930520, (ULONG_PTR)pObject, (ULONG_PTR)pThrowInfo };
    RaiseException(0xE06D7363, EXCEPTION_NONCONTINUABLE, 3, args);
    ExitProcess(3);
}
// the thrown type's descriptor points at type_info's vtable, which nothing calls (the handler compares type names)
const void *rt98_type_info_vftable[2] = { 0, 0 };
#pragma comment(linker, "/alternatename:??_7type_info@@6B@=_rt98_type_info_vftable")

__declspec(noreturn) void __cdecl rt98_OutOfMemory()
{
    MessageBoxA(0, "Out of memory.", "Sims mod", MB_OK | MB_ICONERROR);
    ExitProcess(3);
}
} // extern "C"

// ---- new / delete ----
#include <vcruntime_new.h>
namespace std { const nothrow_t nothrow; }
void *__cdecl operator new(size_t n, const std::nothrow_t &) noexcept { return malloc(n); }
void *__cdecl operator new[](size_t n, const std::nothrow_t &) noexcept { return malloc(n); }
void __cdecl operator delete(void *p, const std::nothrow_t &) noexcept { free(p); }
void __cdecl operator delete[](void *p, const std::nothrow_t &) noexcept { free(p); }
void *__cdecl operator new(size_t n) { return malloc(n); }
void *__cdecl operator new[](size_t n) { return malloc(n); }
void __cdecl operator delete(void *p) { free(p); }
void __cdecl operator delete[](void *p) { free(p); }
void __cdecl operator delete(void *p, size_t) { free(p); }
void __cdecl operator delete[](void *p, size_t) { free(p); }

// ---- printf ----
namespace
{
    struct Out
    {
        char *buf;
        size_t cap;     // characters that fit before the terminator
        size_t n;       // characters produced (may exceed cap)
        void Put(char c)
        {
            if (n < cap)
                buf[n] = c;
            ++n;
        }
        void Rep(char c, int k)
        {
            while (k-- > 0)
                Put(c);
        }
    };

    // the digits of v in base b, reversed into tmp; returns the count
    int Digits(unsigned long long v, unsigned b, bool bUpper, char *tmp)
    {
        const char *pszDig = bUpper ? "0123456789ABCDEF" : "0123456789abcdef";
        int k = 0;
        do
        {
            unsigned long long r;
            v = UDivMod(v, b, &r);
            tmp[k++] = pszDig[(unsigned)r];
        } while (v);
        return k;
    }

    void Field(Out &o, const char *pszPre, const char *body, int nBody, int nZeros, int width, bool bLeft, bool bZeroPad)
    {
        int nPre = (int)strlen(pszPre);
        int total = nPre + nZeros + nBody;
        if (!bLeft && !bZeroPad)
            o.Rep(' ', width - total);
        for (int i = 0; i < nPre; ++i)
            o.Put(pszPre[i]);
        if (!bLeft && bZeroPad)
            o.Rep('0', width - total);
        o.Rep('0', nZeros);
        for (int i = 0; i < nBody; ++i)
            o.Put(body[i]);
        if (bLeft)
            o.Rep(' ', width - total);
    }

    // %f / %e / %g, from the x87 double: good to the 15-16 digits a double has
    int FormatDouble(double v, char conv, int prec, bool bAlt, char *out)
    {
        int k = 0;
        if (v != v)
        {
            memcpy(out, "nan", 3);
            return 3;
        }
        if (v > 1.7976931348623157e308 || v < -1.7976931348623157e308)
        {
            memcpy(out, "inf", 3);
            return 3;
        }
        if (v < 0)
            v = -v;
        bool bUpper = conv == 'E' || conv == 'G';
        char c = (char)(conv | 32);
        int exp10 = 0;
        if (c != 'f')
        {
            double m = v;
            if (m != 0)
            {
                while (m >= 10.0) { m /= 10.0; ++exp10; }
                while (m < 1.0) { m *= 10.0; --exp10; }
            }
            if (c == 'g')
            {
                if (prec == 0)
                    prec = 1;
                // %g: %e when the exponent is < -4 or >= precision, else %f with precision - 1 - exp digits
                if (exp10 < -4 || exp10 >= prec)
                {
                    c = 'e';
                    prec -= 1;
                }
                else
                {
                    c = 'f';
                    prec = prec - 1 - exp10;
                }
                int n = FormatDouble(v, c == 'e' ? (bUpper ? 'E' : 'e') : 'f', prec, bAlt, out);
                if (!bAlt)
                {
                    // drop trailing zeros of the fraction (before an exponent)
                    int ePos = n;
                    for (int i = 0; i < n; ++i)
                        if (out[i] == 'e' || out[i] == 'E')
                            ePos = i;
                    int dot = -1;
                    for (int i = 0; i < ePos; ++i)
                        if (out[i] == '.')
                            dot = i;
                    if (dot >= 0)
                    {
                        int end = ePos;
                        while (end > dot + 1 && out[end - 1] == '0')
                            --end;
                        if (end == dot + 1)
                            --end;
                        memmove(out + end, out + ePos, n - ePos);
                        n = end + (n - ePos);
                    }
                }
                return n;
            }
            v = m;
        }
        // round at prec decimals
        double half = 0.5;
        for (int i = 0; i < prec; ++i)
            half /= 10.0;
        v += half;
        if (c == 'e' && v >= 10.0)
        {
            v /= 10.0;
            ++exp10;
        }
        unsigned long long ip = v >= 1.8e19 ? 0 : (unsigned long long)v;
        double frac = v - (double)ip;
        char tmp[32];
        int nd = Digits(ip, 10, false, tmp);
        while (nd)
            out[k++] = tmp[--nd];
        if (prec > 0 || bAlt)
            out[k++] = '.';
        for (int i = 0; i < prec && k < 300; ++i)
        {
            frac *= 10.0;
            int d = (int)frac;
            if (d > 9)
                d = 9;
            out[k++] = (char)('0' + d);
            frac -= d;
        }
        if (c == 'e')
        {
            out[k++] = bUpper ? 'E' : 'e';
            out[k++] = exp10 < 0 ? '-' : '+';
            int e = exp10 < 0 ? -exp10 : exp10;
            if (e >= 100)
                out[k++] = (char)('0' + e / 100);
            out[k++] = (char)('0' + e / 10 % 10);
            out[k++] = (char)('0' + e % 10);
        }
        return k;
    }

    void Format(Out &o, const char *f, va_list ap)
    {
        for (; *f; ++f)
        {
            if (*f != '%')
            {
                o.Put(*f);
                continue;
            }
            ++f;
            bool bLeft = false, bPlus = false, bSpace = false, bAlt = false, bZero = false;
            for (;; ++f)
            {
                if (*f == '-') bLeft = true;
                else if (*f == '+') bPlus = true;
                else if (*f == ' ') bSpace = true;
                else if (*f == '#') bAlt = true;
                else if (*f == '0') bZero = true;
                else break;
            }
            int width = 0;
            if (*f == '*')
            {
                width = va_arg(ap, int);
                if (width < 0)
                    bLeft = true, width = -width;
                ++f;
            }
            else
                while (*f >= '0' && *f <= '9')
                    width = width * 10 + (*f++ - '0');
            int prec = -1;
            if (*f == '.')
            {
                ++f;
                prec = 0;
                if (*f == '*')
                {
                    prec = va_arg(ap, int);
                    ++f;
                }
                else
                    while (*f >= '0' && *f <= '9')
                        prec = prec * 10 + (*f++ - '0');
            }
            int size = 0;      // 0 int, 1 long long, -1 short, -2 char
            bool bWide = false;
            for (;; ++f)
            {
                if (*f == 'l')
                {
                    if (f[1] == 'l') { size = 1; ++f; }
                    else bWide = true;
                }
                else if (*f == 'h')
                {
                    if (f[1] == 'h') { size = -2; ++f; }
                    else size = -1;
                }
                else if (*f == 'I' && f[1] == '6' && f[2] == '4') { size = 1; f += 2; }
                else if (*f == 'I' && f[1] == '3' && f[2] == '2') { size = 0; f += 2; }
                else if (*f == 'I' || *f == 'z' || *f == 't' || *f == 'j' || *f == 'L') {}
                else break;
            }
            char conv = *f;
            if (!conv)
                break;
            char tmp[340];
            switch (conv)
            {
            case 'd': case 'i': case 'u': case 'x': case 'X': case 'o': case 'p':
            {
                unsigned long long v;
                bool bNeg = false, bSigned = conv == 'd' || conv == 'i';
                if (conv == 'p')
                {
                    v = (UINT_PTR)va_arg(ap, void *);
                    if (prec < 0)
                        prec = 8;
                    conv = 'X';
                }
                else if (size == 1)
                    v = va_arg(ap, unsigned long long);
                else
                {
                    unsigned x = va_arg(ap, unsigned);
                    if (size == -1) x = bSigned ? (unsigned)(int)(short)x : (unsigned short)x;
                    if (size == -2) x = bSigned ? (unsigned)(int)(signed char)x : (unsigned char)x;
                    v = bSigned ? (unsigned long long)(long long)(int)x : x;
                }
                if (bSigned && (long long)v < 0)
                {
                    bNeg = true;
                    v = 0 - v;
                }
                unsigned base = conv == 'x' || conv == 'X' ? 16 : conv == 'o' ? 8 : 10;
                int nd = (v == 0 && prec == 0) ? 0 : Digits(v, base, conv == 'X', tmp);
                char body[32];
                for (int i = 0; i < nd; ++i)
                    body[i] = tmp[nd - 1 - i];
                const char *pre = bNeg ? "-" : bSigned && bPlus ? "+" : bSigned && bSpace ? " " : "";
                if (bAlt && v && base == 16)
                    pre = conv == 'X' ? "0X" : "0x";
                if (bAlt && base == 8 && (prec <= nd))
                    prec = nd + 1;
                int nZeros = prec > nd ? prec - nd : 0;
                Field(o, pre, body, nd, nZeros, width, bLeft, bZero && prec < 0);
                break;
            }
            case 'c':
                tmp[0] = (char)va_arg(ap, int);
                Field(o, "", tmp, 1, 0, width, bLeft, false);
                break;
            case 's': case 'S':
            {
                if (bWide || conv == 'S')
                {
                    const wchar_t *w = va_arg(ap, const wchar_t *);
                    if (!w)
                        w = L"(null)";
                    int n = 0;
                    while (w[n] && (prec < 0 || n < prec))
                        ++n;
                    o.Rep(' ', bLeft ? 0 : width - n);
                    for (int i = 0; i < n; ++i)
                        o.Put(w[i] < 0x100 ? (char)w[i] : '?');
                    o.Rep(' ', bLeft ? width - n : 0);
                }
                else
                {
                    const char *s = va_arg(ap, const char *);
                    if (!s)
                        s = "(null)";
                    int n = 0;
                    while (s[n] && (prec < 0 || n < prec))
                        ++n;
                    Field(o, "", s, n, 0, width, bLeft, false);
                }
                break;
            }
            case 'f': case 'F': case 'e': case 'E': case 'g': case 'G':
            {
                double v = va_arg(ap, double);
                bool bNeg = v < 0 || (v == 0 && (((const unsigned *)&v)[1] >> 31));
                int n = FormatDouble(v, conv, prec < 0 ? 6 : (prec > 60 ? 60 : prec), bAlt, tmp);
                Field(o, bNeg ? "-" : bPlus ? "+" : bSpace ? " " : "", tmp, n, 0, width, bLeft, bZero);
                break;
            }
            case 'n':
                (void)va_arg(ap, int *);
                break;
            default:
                o.Put(conv);
                break;
            }
        }
    }

    // count = room including the terminator
    int VFormat(char *buf, size_t count, const char *fmt, va_list ap, size_t *pNeed)
    {
        Out o = { buf, buf && count ? count - 1 : 0, 0 };
        Format(o, fmt, ap);
        if (buf && count)
            buf[o.n < count ? o.n : count - 1] = 0;
        *pNeed = o.n;
        return 0;
    }
}

#define CRT_STANDARD_SNPRINTF 2ull  // _CRT_INTERNAL_PRINTF_STANDARD_SNPRINTF_BEHAVIOR

extern "C" {

// The Universal CRT's stdio.h makes sprintf, snprintf, _snprintf_s, vsnprintf, ... inline wrappers around these three.
int __cdecl __stdio_common_vsprintf(unsigned long long options, char *buf, size_t count, const char *fmt, void *,
                                    va_list ap)
{
    size_t need;
    VFormat(buf, count, fmt, ap, &need);
    if (options & CRT_STANDARD_SNPRINTF)
        return (int)need;                                   // snprintf: the full length, always terminated
    if (!buf)
        return (int)need;
    if (need >= count)
        return -1;                                          // _snprintf: -1 when it did not fit
    return (int)need;
}

int __cdecl __stdio_common_vsprintf_s(unsigned long long, char *buf, size_t count, const char *fmt, void *, va_list ap)
{
    size_t need;
    VFormat(buf, count, fmt, ap, &need);
    if (need >= count)
    {
        if (buf && count)
            buf[0] = 0;
        return -1;
    }
    return (int)need;
}

int __cdecl __stdio_common_vsnprintf_s(unsigned long long, char *buf, size_t count, size_t maxCount, const char *fmt,
                                       void *, va_list ap)
{
    if (!buf || !count)
        return -1;
    size_t room = maxCount == (size_t)-1 || maxCount >= count ? count : maxCount + 1;
    size_t need;
    VFormat(buf, room, fmt, ap, &need);
    if (need >= room)
    {
        if (maxCount != (size_t)-1 && maxCount >= count)
            buf[0] = 0;                                     // did not fit and no _TRUNCATE
        return -1;
    }
    return (int)need;
}

} // extern "C"
