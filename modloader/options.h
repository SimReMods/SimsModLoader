// options.h - the mods' options (options.cpp): fills the option functions of the loader's API table
#pragma once

struct SimsLoaderApi;
void Options_Init(const char *pszExeDir, SimsLoaderApi *pApi);
