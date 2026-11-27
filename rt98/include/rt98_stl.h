// rt98_stl.h - shared pieces of rt98's small standard library (rt98\include: vector, string, map, unordered_map,
// algorithm, functional, utility, new). A Windows 98 build puts rt98\include ahead of Visual Studio's headers (/I), so
// mod code keeps `#include <vector>` and `std::vector`; Visual Studio's own C++ library (which needs its runtime and
// C++ exceptions) is never used. The containers have the common members only, allocate with operator new (rt98.cpp:
// the process heap), never throw (out of memory ends the process) and do no bounds checks.
// Visual Studio's <type_traits> (header only, no runtime) provides std::move / std::forward and the type traits.
#pragma once
#include <stddef.h>
#include <string.h>
#include <type_traits>
#include <vcruntime_new.h>

extern "C" __declspec(noreturn) void __cdecl rt98_OutOfMemory();

namespace rt98
{
    inline void *Alloc(size_t n)
    {
        void *p = ::operator new(n ? n : 1);
        if (!p)
            rt98_OutOfMemory();
        return p;
    }
    inline void Free(void *p) { ::operator delete(p); }

    template <class T> struct Less
    {
        bool operator()(const T &a, const T &b) const { return a < b; }
    };

    template <class T> inline void Swap(T &a, T &b)
    {
        T t(std::move(a));
        a = std::move(b);
        b = std::move(t);
    }
}
