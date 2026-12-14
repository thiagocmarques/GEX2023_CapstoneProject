// New Brunswick Community College
// Gaming Experience Development
// -------------------------------
// Capstone Project - SeaQuest
// -------------------------------
// Instructor: David Burchill
// Student: Thiago Marques
// 
// April 2023
// 


#pragma once
#include "Scene.h"
#include "Animation.h"
#include <vector>

class Scene_Settings : public Scene
{
private:
    std::vector<std::pair<MenuItem, std::string>>   m_menuItems;
    int                                             m_menuIndex{ 0 };
    std::string                                     m_title;

    sf::Text                                        m_menuText;
    sf::Text                                        m_menuTitle;

    Animation                                       m_playerSubAnim;
    std::string                                     m_playerSubAnimName;
    Animation                                       m_enemySub1Anim;
    Animation                                       m_enemySub2Anim;
    Animation                                       m_enemySub3Anim;

    ActionName                                      m_lastAction{ ActionName::NONE };
    int                                             m_repeatingActionDelayCount{ 0 };
    const int                                       REPEAT_ACTION_DEFAULT_DELAY{ 35 };

    void                                            init();
    void                                            onEnd() override;
    void                                            toggleCurrentOption(bool allowBack);
    void                                            syncPlayerPreview();
    void                                            drawToggleSwitch(float centerX, float centerY, bool isOn, bool isSelected);
    void                                            drawAnimatedSprite(Animation& anim, float centerX, float centerY, float maxW, float maxH, bool dimmed = false);

public:

    Scene_Settings(GameEngine* gameEngine);

    void                                            registerItem(MenuItem key, std::string item);
    void                                            update(sf::Time dt) override;
    void                                            sDoAction(const Action& action) override;
    void                                            sRender() override;
    void                                            sPassTextEnteredEvent(sf::Event event) override;
    SceneID                                         getSceneInMenu(MenuItem m);
};
