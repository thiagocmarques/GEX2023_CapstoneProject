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


#include "Scene_Settings.h"
#include "GameEngine.h"
#include "SoundPlayer.h"
#include "MusicPlayer.h"
#include <algorithm>

Scene_Settings::Scene_Settings(GameEngine* gameEngine) : Scene(gameEngine)
{
    init();
}

void Scene_Settings::init()
{
    registerAction(sf::Keyboard::W, ActionName::UP);
    registerAction(sf::Keyboard::Up, ActionName::UP);

    registerAction(sf::Keyboard::S, ActionName::DOWN);
    registerAction(sf::Keyboard::Down, ActionName::DOWN);

    registerAction(sf::Keyboard::A, ActionName::LEFT);
    registerAction(sf::Keyboard::Left, ActionName::LEFT);

    registerAction(sf::Keyboard::D, ActionName::RIGHT);
    registerAction(sf::Keyboard::Right, ActionName::RIGHT);

    registerAction(sf::Keyboard::Enter, ActionName::ENTER);

    registerAction(sf::Keyboard::Escape, ActionName::BACK);
    registerAction(sf::Keyboard::Q, ActionName::BACK);

    m_title = "S e t t i n g s";

    m_menuTitle.setFont(m_game->assets().getFont("SkyBridge"));
    m_menuText.setFont(m_game->assets().getFont("Magneon"));

    const size_t CHAR_SIZE{ 46 };
    m_menuText.setCharacterSize(CHAR_SIZE);
    m_menuTitle.setCharacterSize(116);
}

void Scene_Settings::onEnd()
{
}

void Scene_Settings::registerItem(MenuItem key, std::string item)
{
    m_menuItems.push_back(std::make_pair(key, item));
}

void Scene_Settings::syncPreviewAnimation()
{
    if (m_menuItems.empty())
        return;

    std::string targetAnim;
    switch (m_menuItems.at(m_menuIndex).first) {
    case MenuItem::PLAYER_SUB:
        targetAnim = m_game->settings().playerSub + "R";
        break;
    case MenuItem::ENEMY_SUB_1:
        targetAnim = "EnemySub1R";
        break;
    case MenuItem::ENEMY_SUB_2:
        targetAnim = "EnemySub2R";
        break;
    case MenuItem::ENEMY_SUB_3:
        targetAnim = "Sub03R";
        break;
    default:
        targetAnim = "";
        break;
    }

    if (targetAnim != m_previewAnimName) {
        m_previewAnimName = targetAnim;
        if (!m_previewAnimName.empty()) {
            m_previewAnim = m_game->assets().getAnimation(m_previewAnimName);
        }
    }
}

void Scene_Settings::update(sf::Time dt)
{
    m_entityManager.update();
    syncPreviewAnimation();
    if (!m_previewAnimName.empty()) {
        m_previewAnim.update(dt);
    }
}

void Scene_Settings::toggleCurrentOption(bool allowBack)
{
    if (m_menuItems.empty())
        return;

    auto& settings = m_game->settings();
    MenuItem item = m_menuItems.at(m_menuIndex).first;

    switch (item) {
    case MenuItem::MENU:
        if (allowBack) {
            SoundPlayer::getInstance().play("ButtonClick");
            m_game->backLevel();
        }
        break;
    case MenuItem::MUSIC:
        MusicPlayer::getInstance().toggleEnabled();
        settings.musicEnabled = MusicPlayer::getInstance().isEnabled();
        settings.save();
        SoundPlayer::getInstance().play("ButtonClick");
        break;
    case MenuItem::SOUND:
        SoundPlayer::getInstance().toggleEnabled();
        settings.soundEnabled = SoundPlayer::getInstance().isEnabled();
        settings.save();
        SoundPlayer::getInstance().play("ButtonClick");
        break;
    case MenuItem::PLAYER_SUB:
        settings.togglePlayerSub();
        SoundPlayer::getInstance().play("ButtonClick");
        syncPreviewAnimation();
        break;
    case MenuItem::ENEMY_SUB_1:
        if (settings.toggleEnemyBronze())
            SoundPlayer::getInstance().play("ButtonClick");
        else
            SoundPlayer::getInstance().play("LowOxygenWarn");
        break;
    case MenuItem::ENEMY_SUB_2:
        if (settings.toggleEnemyOrange())
            SoundPlayer::getInstance().play("ButtonClick");
        else
            SoundPlayer::getInstance().play("LowOxygenWarn");
        break;
    case MenuItem::ENEMY_SUB_3:
        if (settings.toggleEnemyStealth())
            SoundPlayer::getInstance().play("ButtonClick");
        else
            SoundPlayer::getInstance().play("LowOxygenWarn");
        break;
    default:
        break;
    }
}

void Scene_Settings::sDoAction(const Action& action)
{
    SoundPlayer::getInstance().removeStoppedSounds();

    if (action.getType() == ActionType::START)
    {
        if (action.getName() == ActionName::UP)
        {
            m_menuIndex = (m_menuIndex + static_cast<int>(m_menuItems.size()) - 1) % static_cast<int>(m_menuItems.size());
            SoundPlayer::getInstance().play("MenuClick");
            syncPreviewAnimation();
        }
        else if (action.getName() == ActionName::DOWN)
        {
            m_menuIndex = (m_menuIndex + 1) % static_cast<int>(m_menuItems.size());
            SoundPlayer::getInstance().play("MenuClick");
            syncPreviewAnimation();
        }
        else if (action.getName() == ActionName::ENTER)
        {
            toggleCurrentOption(true);
        }
        else if (action.getName() == ActionName::LEFT || action.getName() == ActionName::RIGHT)
        {
            toggleCurrentOption(false);
        }
        else if (action.getName() == ActionName::BACK)
        {
            SoundPlayer::getInstance().play("ButtonClick");
            m_game->backLevel();
        }
        // joystick inputs
        else if (action.getName() == ActionName::JOYSTICK_FIRE) {
            toggleCurrentOption(true);
        }
        else if (action.getName() == ActionName::JOYSTICK_BACK) {
            m_game->backLevel();
        }
        else if (action.getName() == ActionName::JOYSTICK_MOVE) {
            ActionName newActionName = ActionName::NONE;

            if (action.getPos().y > 0) {
                if (m_lastAction != ActionName::DOWN) {
                    newActionName = ActionName::DOWN;
                    m_lastAction = ActionName::DOWN;
                    m_repeatingActionDelayCount = 0;
                }
                else if (++m_repeatingActionDelayCount > REPEAT_ACTION_DEFAULT_DELAY) {
                    m_repeatingActionDelayCount = 0;
                    newActionName = ActionName::DOWN;
                    m_lastAction = ActionName::DOWN;
                }
            }
            else if (action.getPos().y < 0) {
                if (m_lastAction != ActionName::UP) {
                    newActionName = ActionName::UP;
                    m_lastAction = ActionName::UP;
                    m_repeatingActionDelayCount = 0;
                }
                else if (++m_repeatingActionDelayCount > REPEAT_ACTION_DEFAULT_DELAY) {
                    m_repeatingActionDelayCount = 0;
                    newActionName = ActionName::UP;
                    m_lastAction = ActionName::UP;
                }
            }

            if (newActionName != ActionName::NONE) {
                auto newAction = Action(newActionName, ActionType::START);
                sDoAction(newAction);
            }
        }
    }
}

void Scene_Settings::sRender()
{
    static const sf::Color selectedColor(255, 255, 255);
    static const sf::Color normalColor(0, 0, 0);
    static const sf::Color backgroundColor(100, 100, 255);

    m_game->getWindow().clear(backgroundColor);

    sf::View view = m_game->getWindow().getView();
    auto windowSize = m_game->getWindow().getSize();
    view.setCenter(windowSize.x / 2.f, windowSize.y / 2.f);
    m_game->getWindow().setView(view);

    // background image -------------------------------------------
    sf::Sprite bkg = sf::Sprite{};
    bkg.setTexture(m_game->assets().getTexture("MenuBkg"));

    auto bkgPosY = bkg.getLocalBounds().height - windowSize.y;
    bkg.setOrigin(0.f, bkgPosY);
    m_game->getWindow().draw(bkg);
    // background image -------------------------------------------

    // Menu title -------------------------------------------------
    m_menuTitle.setFillColor(normalColor);
    m_menuTitle.setOutlineColor(selectedColor);
    m_menuTitle.setOutlineThickness(1.5f);
    m_menuTitle.setString(m_title);

    auto titleSize = m_menuTitle.getLocalBounds();
    auto titlePosX = windowSize.x / 2.f - titleSize.width / 2.f;
    auto titlePosY = 72.f;
    m_menuTitle.setPosition(titlePosX, titlePosY);

    m_game->getWindow().draw(m_menuTitle);
    // Menu title -------------------------------------------------

    // Menu text --------------------------------------------------
    const auto& settings = m_game->settings();
    const float startY = 260.f;
    const float lineStep = 82.f;

    for (size_t i{ 0 }; i < m_menuItems.size(); ++i)
    {
        MenuItem key = m_menuItems.at(i).first;
        const std::string& label = m_menuItems.at(i).second;

        switch (key) {
        case MenuItem::MUSIC:
            m_menuText.setString(label + (MusicPlayer::getInstance().isEnabled() ? "ON" : "OFF"));
            break;
        case MenuItem::SOUND:
            m_menuText.setString(label + (SoundPlayer::getInstance().isEnabled() ? "ON" : "OFF"));
            break;
        case MenuItem::PLAYER_SUB:
            m_menuText.setString(label + "< " + settings.getPlayerSubDisplayName() + " >");
            break;
        case MenuItem::ENEMY_SUB_1:
            m_menuText.setString(label + (settings.enemyBronzeEnabled ? "ON" : "OFF"));
            break;
        case MenuItem::ENEMY_SUB_2:
            m_menuText.setString(label + (settings.enemyOrangeEnabled ? "ON" : "OFF"));
            break;
        case MenuItem::ENEMY_SUB_3:
            m_menuText.setString(label + (settings.enemyStealthEnabled ? "ON" : "OFF"));
            break;
        default:
            m_menuText.setString(label);
            break;
        }

        m_menuText.setFillColor((static_cast<int>(i) == m_menuIndex ? selectedColor : normalColor));
        m_menuText.setOutlineColor((static_cast<int>(i) != m_menuIndex ? selectedColor : normalColor));
        m_menuText.setOutlineThickness(1.0f);

        auto textSize = m_menuText.getLocalBounds();
        auto textPosX = windowSize.x / 2.f - textSize.width / 2.f;
        m_menuText.setPosition(textPosX, startY + static_cast<float>(i) * lineStep);

        m_game->getWindow().draw(m_menuText);
    }
    // Menu text --------------------------------------------------

    // Live animated submarine preview ----------------------------
    if (!m_previewAnimName.empty()) {
        const float boxW = 300.f;
        const float boxH = 180.f;
        const float boxX = windowSize.x - boxW - 90.f;
        const float boxY = startY + 190.f;

        sf::RectangleShape previewBox(sf::Vector2f(boxW, boxH));
        previewBox.setPosition(boxX, boxY);
        previewBox.setFillColor(sf::Color(12, 72, 111, 145));
        previewBox.setOutlineThickness(2.f);
        previewBox.setOutlineColor(sf::Color::White);
        m_game->getWindow().draw(previewBox);

        sf::Text previewLabel("PREVIEW", m_game->assets().getFont("Demiths"), 20);
        previewLabel.setFillColor(sf::Color::White);
        auto plSize = previewLabel.getLocalBounds();
        previewLabel.setPosition(boxX + (boxW - plSize.width) / 2.f, boxY + 10.f);
        m_game->getWindow().draw(previewLabel);

        sf::Sprite& previewSprite = m_previewAnim.getSprite();
        auto spBounds = previewSprite.getLocalBounds();
        float maxDrawW = boxW - 44.f;
        float maxDrawH = boxH - 64.f;
        float scale = std::min(1.25f, std::min(maxDrawW / spBounds.width, maxDrawH / spBounds.height));
        previewSprite.setScale(scale, scale);
        previewSprite.setPosition(boxX + boxW / 2.f, boxY + boxH / 2.f + 14.f);
        m_game->getWindow().draw(previewSprite);
    }
    // Live animated submarine preview ----------------------------

    // Footer -----------------------------------------------------
    sf::Text footer("UP: W    DOWN: S    CHANGE: ENTER / A-D    BACK: ESC",
        m_game->assets().getFont("Demiths"),
        20);
    footer.setFillColor(normalColor);

    auto footerSize = footer.getLocalBounds();
    auto footerPosX = windowSize.x / 2.f - footerSize.width / 2.f;

    footer.setPosition(footerPosX, windowSize.y - 96.f);

    m_game->getWindow().draw(footer);
    // Footer -----------------------------------------------------

    // NBCC logo --------------------------------------------------
    sf::Sprite nbcc;
    nbcc.setTexture(m_game->assets().getTexture("NBCC"));

    auto nbccPosY = windowSize.y - 112.f;
    nbcc.setPosition(10.f, nbccPosY);

    m_game->getWindow().draw(nbcc);
    // NBCC logo --------------------------------------------------

    // Project info -----------------------------------------------
    sf::Text author("Gaming Experience Development\nComprehensive Development Project\nThiago Marques\n2023",
        m_game->assets().getFont("SpecialElite"),
        18);

    author.setFillColor(sf::Color{ 0, 117, 153 }); // same colour as NBCC text in logo

    auto authorPosX = nbcc.getLocalBounds().width + 5.f;
    auto authorPosY = nbcc.getPosition().y + 10.f;

    author.setPosition(authorPosX, authorPosY);

    m_game->getWindow().draw(author);
    // Project info -----------------------------------------------
}

void Scene_Settings::sPassTextEnteredEvent(sf::Event event)
{
}

SceneID Scene_Settings::getSceneInMenu(MenuItem m)
{
    switch (m) {
    case MenuItem::PLAY:
        return SceneID::PLAY;
    case MenuItem::SETT:
        return SceneID::SETT;
    case MenuItem::HIGHSCR:
        return SceneID::HIGHSCR;
    default:
        return SceneID::MENU;
    }
}
