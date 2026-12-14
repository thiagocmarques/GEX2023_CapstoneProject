#pragma once

#include <string>
#include <vector>

class GameSettings {
private:
    std::string getSettingsFilePath() const;
    int         enabledEnemyCount() const;

public:
    bool        soundEnabled{ true };
    bool        musicEnabled{ true };
    std::string playerSub{ "Sub01" };       // "Sub01" (Classic Orange) or "Sub05" (Yellow Cartoon)
    bool        enemyBronzeEnabled{ true }; // EnemySub1
    bool        enemyOrangeEnabled{ true }; // EnemySub2
    bool        enemyStealthEnabled{ true }; // Sub03

    void                        load();
    void                        save() const;

    void                        togglePlayerSub();
    bool                        toggleEnemyBronze();
    bool                        toggleEnemyOrange();
    bool                        toggleEnemyStealth();

    std::string                 getPlayerSubDisplayName() const;
    std::string                 getPlayerMiniTextureName() const;
    std::vector<std::string>    getEnabledEnemySubs() const;
};
