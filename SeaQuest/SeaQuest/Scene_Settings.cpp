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

    m_menuText.setCharacterSize(38);
    m_menuTitle.setCharacterSize(104);

    // Initialize inline live submarine preview animations
    m_enemySub1Anim = m_game->assets().getAnimation("EnemySub1R");
    m_enemySub2Anim = m_game->assets().getAnimation("EnemySub2R");
    m_enemySub3Anim = m_game->assets().getAnimation("Sub03R");
    syncPlayerPreview();
}

void Scene_Settings::onEnd()
{
}

void Scene_Settings::registerItem(MenuItem key, std::string item)
{
    m_menuItems.push_back(std::make_pair(key, item));
}

void Scene_Settings::syncPlayerPreview()
{
    std::string target = m_game->settings().playerSub + "R";
    if (target != m_playerSubAnimName) {
        m_playerSubAnimName = target;
        m_playerSubAnim = m_game->assets().getAnimation(m_playerSubAnimName);
    }
}

void Scene_Settings::update(sf::Time dt)
{
    m_entityManager.update();
    syncPlayerPreview();
    m_playerSubAnim.update(dt);
    m_enemySub1Anim.update(dt);
    m_enemySub2Anim.update(dt);
    m_enemySub3Anim.update(dt);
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
        syncPlayerPreview();
        break;
    case MenuItem::ENEMY_SUB_1:
        if (settings.toggleEnemyBronze())
            SoundPlayer::getInstance().play("ButtonClick");
        break;
    case MenuItem::ENEMY_SUB_2:
        if (settings.toggleEnemyOrange())
            SoundPlayer::getInstance().play("ButtonClick");
        break;
    case MenuItem::ENEMY_SUB_3:
        if (settings.toggleEnemyStealth())
            SoundPlayer::getInstance().play("ButtonClick");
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
        }
        else if (action.getName() == ActionName::DOWN)
        {
            m_menuIndex = (m_menuIndex + 1) % static_cast<int>(m_menuItems.size());
            SoundPlayer::getInstance().play("MenuClick");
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

void Scene_Settings::drawToggleSwitch(float centerX, float centerY, bool isOn, bool isSelected)
{
    auto& win = m_game->getWindow();
    const float trackW = 86.f;
    const float trackH = 34.f;
    const float radius = trackH / 2.f;

    sf::Color trackColor = isOn ? sf::Color(34, 185, 118) : sf::Color(68, 78, 92);
    sf::Color borderColor = isSelected ? sf::Color::White : sf::Color(220, 235, 245, 190);
    float borderThick = isSelected ? 2.5f : 1.5f;

    // Outer pill border (left cap + right cap + center rect)
    sf::CircleShape leftBorder(radius + borderThick);
    leftBorder.setOrigin(radius + borderThick, radius + borderThick);
    leftBorder.setPosition(centerX - trackW / 2.f + radius, centerY);
    leftBorder.setFillColor(borderColor);

    sf::CircleShape rightBorder(radius + borderThick);
    rightBorder.setOrigin(radius + borderThick, radius + borderThick);
    rightBorder.setPosition(centerX + trackW / 2.f - radius, centerY);
    rightBorder.setFillColor(borderColor);

    sf::RectangleShape midBorder(sf::Vector2f(trackW - trackH, trackH + 2.f * borderThick));
    midBorder.setOrigin(midBorder.getSize().x / 2.f, midBorder.getSize().y / 2.f);
    midBorder.setPosition(centerX, centerY);
    midBorder.setFillColor(borderColor);

    win.draw(leftBorder);
    win.draw(rightBorder);
    win.draw(midBorder);

    // Inner pill track
    sf::CircleShape leftCap(radius);
    leftCap.setOrigin(radius, radius);
    leftCap.setPosition(centerX - trackW / 2.f + radius, centerY);
    leftCap.setFillColor(trackColor);

    sf::CircleShape rightCap(radius);
    rightCap.setOrigin(radius, radius);
    rightCap.setPosition(centerX + trackW / 2.f - radius, centerY);
    rightCap.setFillColor(trackColor);

    sf::RectangleShape midTrack(sf::Vector2f(trackW - trackH, trackH));
    midTrack.setOrigin(midTrack.getSize().x / 2.f, midTrack.getSize().y / 2.f);
    midTrack.setPosition(centerX, centerY);
    midTrack.setFillColor(trackColor);

    win.draw(leftCap);
    win.draw(rightCap);
    win.draw(midTrack);

    // Tiny ON / OFF label inside track
    sf::Text stateTxt(isOn ? "ON" : "OFF", m_game->assets().getFont("Demiths"), 14);
    stateTxt.setFillColor(sf::Color::White);
    auto tb = stateTxt.getLocalBounds();
    stateTxt.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
    stateTxt.setPosition(isOn ? (centerX - 14.f) : (centerX + 14.f), centerY);
    win.draw(stateTxt);

    // Sliding circular knob
    const float knobR = radius - 3.5f;
    sf::CircleShape knob(knobR);
    knob.setOrigin(knobR, knobR);
    knob.setFillColor(isOn ? sf::Color::White : sf::Color(215, 222, 230));
    knob.setPosition(isOn ? (centerX + trackW / 2.f - radius) : (centerX - trackW / 2.f + radius), centerY);
    win.draw(knob);
}

void Scene_Settings::drawAnimatedSprite(Animation& anim, float centerX, float centerY, float maxW, float maxH, bool dimmed)
{
    sf::Sprite& sp = anim.getSprite();
    auto b = sp.getLocalBounds();
    float scale = std::min(1.0f, std::min(maxW / b.width, maxH / b.height));
    sp.setScale(scale, scale);
    sp.setColor(dimmed ? sf::Color(255, 255, 255, 85) : sf::Color::White);
    sp.setPosition(centerX, centerY);
    m_game->getWindow().draw(sp);
    sp.setColor(sf::Color::White);
}

void Scene_Settings::sRender()
{
    static const sf::Color selectedColor(255, 255, 255);
    static const sf::Color normalColor(0, 0, 0);
    static const sf::Color backgroundColor(100, 100, 255);

    auto& win = m_game->getWindow();
    win.clear(backgroundColor);

    sf::View view = win.getView();
    auto windowSize = win.getSize();
    view.setCenter(windowSize.x / 2.f, windowSize.y / 2.f);
    win.setView(view);

    // background image -------------------------------------------
    sf::Sprite bkg{};
    bkg.setTexture(m_game->assets().getTexture("MenuBkg"));
    auto bkgPosY = bkg.getLocalBounds().height - windowSize.y;
    bkg.setOrigin(0.f, bkgPosY);
    win.draw(bkg);

    // Menu title -------------------------------------------------
    m_menuTitle.setFillColor(normalColor);
    m_menuTitle.setOutlineColor(selectedColor);
    m_menuTitle.setOutlineThickness(1.5f);
    m_menuTitle.setString(m_title);

    auto titleSize = m_menuTitle.getLocalBounds();
    m_menuTitle.setPosition(windowSize.x / 2.f - titleSize.width / 2.f, 44.f);
    win.draw(m_menuTitle);

    // Layout constants -------------------------------------------
    const auto& settings = m_game->settings();
    const float centerX   = windowSize.x / 2.f;
    const float rowW      = 580.f;
    const float rowLeft   = centerX - rowW / 2.f;
    const float labelX    = rowLeft + 34.f;
    const float switchX   = rowLeft + rowW - 84.f;
    const float subIconX  = rowLeft + 150.f;

    // Row vertical centers (evenly distributed between title and footer)
    auto getRowLayout = [](MenuItem key, float& outY, float& outH) {
        switch (key) {
        case MenuItem::SOUND:       outY = 278.f; outH = 58.f; break;
        case MenuItem::MUSIC:       outY = 350.f; outH = 58.f; break;
        case MenuItem::PLAYER_SUB:  outY = 446.f; outH = 92.f; break;
        case MenuItem::ENEMY_SUB_1: outY = 602.f; outH = 74.f; break;
        case MenuItem::ENEMY_SUB_2: outY = 686.f; outH = 74.f; break;
        case MenuItem::ENEMY_SUB_3: outY = 770.f; outH = 74.f; break;
        case MenuItem::MENU:
        default:                    outY = 876.f; outH = 62.f; break;
        }
    };

    // Subtle section header "Enemy Subs"
    {
        sf::Text secTitle("Enemy Subs", m_game->assets().getFont("Magneon"), 30);
        secTitle.setFillColor(sf::Color::Black);
        secTitle.setOutlineColor(sf::Color::White);
        secTitle.setOutlineThickness(1.f);
        auto sb = secTitle.getLocalBounds();
        secTitle.setOrigin(sb.left + sb.width / 2.f, sb.top + sb.height / 2.f);
        secTitle.setPosition(centerX, 532.f);

        sf::RectangleShape leftLine(sf::Vector2f(150.f, 2.f));
        leftLine.setFillColor(sf::Color(255, 255, 255, 160));
        leftLine.setPosition(rowLeft + 16.f, 532.f);

        sf::RectangleShape rightLine(sf::Vector2f(150.f, 2.f));
        rightLine.setFillColor(sf::Color(255, 255, 255, 160));
        rightLine.setPosition(rowLeft + rowW - 166.f, 532.f);

        win.draw(leftLine);
        win.draw(rightLine);
        win.draw(secTitle);
    }

    // Draw menu rows ---------------------------------------------
    for (size_t i = 0; i < m_menuItems.size(); ++i)
    {
        MenuItem key = m_menuItems.at(i).first;
        const std::string& label = m_menuItems.at(i).second;
        bool isSelected = (static_cast<int>(i) == m_menuIndex);

        float rowY = 0.f;
        float rowH = 60.f;
        getRowLayout(key, rowY, rowH);

        // Highlight box behind the active row
        if (isSelected) {
            float boxW = (key == MenuItem::MENU) ? 240.f : rowW;
            sf::RectangleShape highlight(sf::Vector2f(boxW, rowH));
            highlight.setOrigin(boxW / 2.f, rowH / 2.f);
            highlight.setPosition(centerX, rowY);
            highlight.setFillColor(sf::Color(12, 72, 111, 145));
            highlight.setOutlineThickness(2.f);
            highlight.setOutlineColor(sf::Color::White);
            win.draw(highlight);
        }

        m_menuText.setFillColor(isSelected ? selectedColor : normalColor);
        m_menuText.setOutlineColor(isSelected ? normalColor : selectedColor);
        m_menuText.setOutlineThickness(1.0f);

        switch (key) {
        case MenuItem::SOUND:
        case MenuItem::MUSIC: {
            m_menuText.setString(label);
            auto tb = m_menuText.getLocalBounds();
            m_menuText.setOrigin(tb.left, tb.top + tb.height / 2.f);
            m_menuText.setPosition(labelX, rowY);
            win.draw(m_menuText);

            bool isOn = (key == MenuItem::SOUND)
                ? SoundPlayer::getInstance().isEnabled()
                : MusicPlayer::getInstance().isEnabled();
            drawToggleSwitch(switchX, rowY, isOn, isSelected);
            break;
        }
        case MenuItem::PLAYER_SUB: {
            m_menuText.setString(label);
            auto tb = m_menuText.getLocalBounds();
            m_menuText.setOrigin(tb.left, tb.top + tb.height / 2.f);
            m_menuText.setPosition(labelX, rowY);
            win.draw(m_menuText);

            const float previewCenterX = rowLeft + rowW - 132.f;

            // Left/Right selector arrows around the live submarine sprite
            sf::Text arrowL("<", m_game->assets().getFont("Magneon"), 34);
            arrowL.setFillColor(isSelected ? selectedColor : normalColor);
            arrowL.setOutlineColor(isSelected ? normalColor : selectedColor);
            arrowL.setOutlineThickness(1.f);
            auto abL = arrowL.getLocalBounds();
            arrowL.setOrigin(abL.left + abL.width / 2.f, abL.top + abL.height / 2.f);
            arrowL.setPosition(previewCenterX - 96.f, rowY);

            sf::Text arrowR(">", m_game->assets().getFont("Magneon"), 34);
            arrowR.setFillColor(isSelected ? selectedColor : normalColor);
            arrowR.setOutlineColor(isSelected ? normalColor : selectedColor);
            arrowR.setOutlineThickness(1.f);
            auto abR = arrowR.getLocalBounds();
            arrowR.setOrigin(abR.left + abR.width / 2.f, abR.top + abR.height / 2.f);
            arrowR.setPosition(previewCenterX + 96.f, rowY);

            win.draw(arrowL);
            drawAnimatedSprite(m_playerSubAnim, previewCenterX, rowY, 148.f, 76.f, false);
            win.draw(arrowR);
            break;
        }
        case MenuItem::ENEMY_SUB_1:
            drawAnimatedSprite(m_enemySub1Anim, subIconX, rowY, 150.f, 64.f, !settings.enemyBronzeEnabled);
            drawToggleSwitch(switchX, rowY, settings.enemyBronzeEnabled, isSelected);
            break;
        case MenuItem::ENEMY_SUB_2:
            drawAnimatedSprite(m_enemySub2Anim, subIconX, rowY, 150.f, 58.f, !settings.enemyOrangeEnabled);
            drawToggleSwitch(switchX, rowY, settings.enemyOrangeEnabled, isSelected);
            break;
        case MenuItem::ENEMY_SUB_3:
            drawAnimatedSprite(m_enemySub3Anim, subIconX, rowY, 195.f, 54.f, !settings.enemyStealthEnabled);
            drawToggleSwitch(switchX, rowY, settings.enemyStealthEnabled, isSelected);
            break;
        case MenuItem::MENU:
        default: {
            m_menuText.setString(label);
            auto tb = m_menuText.getLocalBounds();
            m_menuText.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
            m_menuText.setPosition(centerX, rowY);
            win.draw(m_menuText);
            break;
        }
        }
    }

    // Footer -----------------------------------------------------
    sf::Text footer("UP: W    DOWN: S    CHANGE: ENTER / A-D    BACK: ESC",
        m_game->assets().getFont("Demiths"),
        20);
    footer.setFillColor(normalColor);

    auto footerSize = footer.getLocalBounds();
    footer.setPosition(centerX - footerSize.width / 2.f, windowSize.y - 96.f);
    win.draw(footer);

    // NBCC logo --------------------------------------------------
    sf::Sprite nbcc;
    nbcc.setTexture(m_game->assets().getTexture("NBCC"));
    auto nbccPosY = windowSize.y - 112.f;
    nbcc.setPosition(10.f, nbccPosY);
    win.draw(nbcc);

    // Project info -----------------------------------------------
    sf::Text author("Gaming Experience Development\nComprehensive Development Project\nThiago Marques\n2023",
        m_game->assets().getFont("SpecialElite"),
        18);
    author.setFillColor(sf::Color{ 0, 117, 153 });
    author.setPosition(nbcc.getLocalBounds().width + 5.f, nbcc.getPosition().y + 10.f);
    win.draw(author);

    m_game->drawBuildVersion();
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
