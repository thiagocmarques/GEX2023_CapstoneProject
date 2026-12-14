//  New Brunswick Community College
//  Comprehensive Game Development
//  Instructor: David Burchill
//  Winter 2023
// 
//  Author: Thiago Marques
//  https://github.com/thiagocmarques
//
//  January 2023
// 
//  SeaQuest
// 
//

#include <SFML/System.hpp>
#include "GameEngine.h"

#include <exception>
#include <filesystem>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#endif

namespace {
    void configureWorkingDirectory()
    {
        namespace fs = std::filesystem;

#ifdef _WIN32
        wchar_t exePathBuf[MAX_PATH]{};
        DWORD len = GetModuleFileNameW(nullptr, exePathBuf, MAX_PATH);
        if (len > 0 && len < MAX_PATH) {
            fs::path exeDir = fs::path(exePathBuf).parent_path();
            if (fs::exists(exeDir / "config.json")) {
                fs::current_path(exeDir);
                return;
            }
        }
#endif

        fs::path cwd = fs::current_path();
        if (fs::exists(cwd / "config.json")) {
            return;
        }
        if (fs::exists(cwd.parent_path() / "config.json")) {
            fs::current_path(cwd.parent_path());
        }
    }
}

int main()
{
    try {
        configureWorkingDirectory();
        GameEngine game("config.json");
        game.run();
    }
    catch (const std::exception& e) {
#ifdef _WIN32
        MessageBoxA(nullptr, e.what(), "SeaQuest - Error", MB_OK | MB_ICONERROR);
#endif
        return 1;
    }

    return 0;
}


