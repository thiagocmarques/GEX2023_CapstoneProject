#include "GameSettings.h"
#include "json.h"

#include <filesystem>
#include <fstream>
#include <iomanip>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <ShlObj.h>
#endif

using json = nlohmann::json;

std::string GameSettings::getSettingsFilePath() const
{
    namespace fs = std::filesystem;

#ifdef _WIN32
    PWSTR appDataPath = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appDataPath)) && appDataPath != nullptr) {
        fs::path dir = fs::path(appDataPath) / L"SeaQuest";
        CoTaskMemFree(appDataPath);
        std::error_code ec;
        fs::create_directories(dir, ec);
        return (dir / "settings.json").string();
    }
#endif

    return "settings.json";
}

int GameSettings::enabledEnemyCount() const
{
    return (enemyBronzeEnabled ? 1 : 0)
         + (enemyOrangeEnabled ? 1 : 0)
         + (enemyStealthEnabled ? 1 : 0);
}

void GameSettings::load()
{
    std::ifstream file(getSettingsFilePath());
    if (!file.good())
        return;

    try {
        json j;
        file >> j;

        soundEnabled        = j.value("soundEnabled", soundEnabled);
        musicEnabled        = j.value("musicEnabled", musicEnabled);
        playerSub           = j.value("playerSub", playerSub);
        enemyBronzeEnabled  = j.value("enemyBronzeEnabled", enemyBronzeEnabled);
        enemyOrangeEnabled  = j.value("enemyOrangeEnabled", enemyOrangeEnabled);
        enemyStealthEnabled = j.value("enemyStealthEnabled", enemyStealthEnabled);

        if (playerSub != "Sub01" && playerSub != "Sub05")
            playerSub = "Sub01";

        if (enabledEnemyCount() == 0)
            enemyBronzeEnabled = true;
    }
    catch (...) {
        // Keep safe defaults if settings file is corrupted
    }
}

void GameSettings::save() const
{
    json j = {
        { "soundEnabled", soundEnabled },
        { "musicEnabled", musicEnabled },
        { "playerSub", playerSub },
        { "enemyBronzeEnabled", enemyBronzeEnabled },
        { "enemyOrangeEnabled", enemyOrangeEnabled },
        { "enemyStealthEnabled", enemyStealthEnabled }
    };

    std::filesystem::path outPath(getSettingsFilePath());
    if (outPath.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(outPath.parent_path(), ec);
    }
    std::ofstream file(outPath);
    if (file.good()) {
        file << std::setw(4) << j;
    }
}

void GameSettings::togglePlayerSub()
{
    playerSub = (playerSub == "Sub01") ? "Sub05" : "Sub01";
    save();
}

bool GameSettings::toggleEnemyBronze()
{
    if (enemyBronzeEnabled && enabledEnemyCount() <= 1)
        return false;
    enemyBronzeEnabled = !enemyBronzeEnabled;
    save();
    return true;
}

bool GameSettings::toggleEnemyOrange()
{
    if (enemyOrangeEnabled && enabledEnemyCount() <= 1)
        return false;
    enemyOrangeEnabled = !enemyOrangeEnabled;
    save();
    return true;
}

bool GameSettings::toggleEnemyStealth()
{
    if (enemyStealthEnabled && enabledEnemyCount() <= 1)
        return false;
    enemyStealthEnabled = !enemyStealthEnabled;
    save();
    return true;
}

std::string GameSettings::getPlayerSubDisplayName() const
{
    return (playerSub == "Sub05") ? "Yellow Cartoon" : "Classic Orange";
}

std::string GameSettings::getPlayerMiniTextureName() const
{
    return (playerSub == "Sub05") ? "Sub05Mini" : "SubMini";
}

std::vector<std::string> GameSettings::getEnabledEnemySubs() const
{
    std::vector<std::string> enabled;
    if (enemyBronzeEnabled)  enabled.push_back("EnemySub1");
    if (enemyOrangeEnabled)  enabled.push_back("EnemySub2");
    if (enemyStealthEnabled) enabled.push_back("Sub03");

    if (enabled.empty())
        enabled.push_back("EnemySub1");

    return enabled;
}
