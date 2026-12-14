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


#include "GameEngine.h"

#include "MusicPlayer.h"
#include "SoundPlayer.h"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include "json.h"
#if __has_include("BuildVersion.h")
#include "BuildVersion.h"
#endif

#include "Scene_Menu.h"
#include "Scene_Settings.h"
#include "Scene_HighScores.h"
#include "Scene_Play.h"
#include <SFML/Window/Joystick.hpp>
#include <cmath>

const sf::Time GameEngine::TIME_PER_FRAME = sf::seconds((1.f / 60.f));

GameEngine::GameEngine(const std::string& configPath)
{
	init(configPath);

	m_assets.loadFromFile(configPath);
	m_settings.load();

	if (SoundPlayer::getInstance().isEnabled() != m_settings.soundEnabled)
		SoundPlayer::getInstance().toggleEnabled();
	if (MusicPlayer::getInstance().isEnabled() != m_settings.musicEnabled)
		MusicPlayer::getInstance().toggleEnabled();
	
	sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
	if (desktop.getDesktopMode() == sf::VideoMode(m_windowSize.x, m_windowSize.y))
		m_window.create(desktop, m_windowTitle, sf::Style::Fullscreen);
	else
		m_window.create(sf::VideoMode(m_windowSize.x, m_windowSize.y), m_windowTitle, sf::Style::Titlebar | sf::Style::Close);
	

	sf::Image icon;
	if (!m_iconPath.empty() && icon.loadFromFile(m_iconPath))
		m_window.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());

	createFactories();
	createMenu();
	createMenuSettings();
	createMenuHighScores();
	m_currentScene = SceneID::MENU;
	MusicPlayer::getInstance().play("ChillMusic");
	initJoystick();
}


void GameEngine::init(const std::string& configPath)
{
	using json = nlohmann::json;

	std::ifstream configFile(configPath);
	if (!configFile.is_open()) {
		throw std::runtime_error("Could not open config file: " + configPath);
	}

	json config = json::parse(configFile);

	if (config.contains("window") && config["window"].is_object()) {
		const auto& win = config["window"];
		m_windowSize.x = win.value("width", m_windowSize.x);
		m_windowSize.y = win.value("height", m_windowSize.y);
		m_windowTitle = win.value("title", m_windowTitle);
		m_iconPath = win.value("icon", m_iconPath);
	}

	if (config.contains("sounds") && config["sounds"].is_object()) {
		for (const auto& [key, path] : config["sounds"].items()) {
			SoundPlayer::getInstance().loadBuffer(key, path.get<std::string>());
		}
	}

	if (config.contains("music") && config["music"].is_object()) {
		for (const auto& [key, path] : config["music"].items()) {
			MusicPlayer::getInstance().loadMusicFilenames(key, path.get<std::string>());
		}
	}
}


void GameEngine::run()
{
	sf::Clock clock;
	sf::Time timeSinceLastUpdate{ sf::Time::Zero };

	while (isRunning()) {
		sf::Joystick::update();
		sUserInput();

		sf::Time elapsedTime = clock.restart();
		timeSinceLastUpdate += elapsedTime;
		while (timeSinceLastUpdate > TIME_PER_FRAME) {
			timeSinceLastUpdate -= TIME_PER_FRAME;

			sf::Joystick::update();
			sUserInput();
			currentScene()->update(TIME_PER_FRAME);				// update world
			
		}

		currentScene()->sRender();

		m_window.setView(m_window.getDefaultView());
		m_window.display();
	}
}


void GameEngine::sUserInput()
{
	sf::Event event;
	while (m_window.pollEvent(event))
	{
		if (event.type == sf::Event::Closed)
			quitGame();

		if (event.type == sf::Event::KeyPressed || event.type == sf::Event::KeyReleased)
		{
			if (currentScene()->getActionMap().contains(event.key.code))
			{
				ActionType actionType = (event.type == sf::Event::KeyPressed) ? ActionType::START : ActionType::END;
				currentScene()->doAction(Action(currentScene()->getActionMap().at(event.key.code), actionType));
			}
		}
		if (event.type == sf::Event::TextEntered) {
			currentScene()->sPassTextEnteredEvent(event);
			
		}
			

		// case using a joystick and a button was pressed/released
		if (event.type == sf::Event::JoystickButtonPressed || event.type == sf::Event::JoystickButtonReleased)
		{
			//unsigned int joystickId = event.joystickButton.joystickId;
			unsigned int buttonId = event.joystickButton.button;
		
			//std::cout << "Button Pressed: " << buttonId << std::endl;
			ActionName joystickAction;
			//joystickAction = buttonId == 7 ? ActionName::JOYSTICK_PAUSE : ActionName::JOYSTICK_FIRE;

			// mapping for dualshock 4 controller
			switch (buttonId) {
			case 0:		// X
			case 2:		// Square
			case 3:		// Triangle
			case 5:		// R1
			case 8:		// L3
			case 9:		// R3
				joystickAction = ActionName::JOYSTICK_FIRE;
				break;
			case 1:		// O
				joystickAction = ActionName::JOYSTICK_BACK;
				break;
			case 7:		// Options (Pause)
				joystickAction = ActionName::JOYSTICK_PAUSE;
				break;
			case 4:		// L1
			case 6:		// Share
				joystickAction = ActionName::JOYSTICK_QUIT;
				break;
			}

			ActionType actionType = (event.type == sf::Event::JoystickButtonPressed) ? ActionType::START : ActionType::END;
			currentScene()->doAction(Action(joystickAction, actionType));
		}

		// If joystick's Axis-movement 
		if (event.type == sf::Event::JoystickMoved) {
			// Get the joystick index and axis
			int joystick = event.joystickMove.joystickId;
	
			// Get X and Y axis position
			float xPos = sf::Joystick::getAxisPosition(joystick, sf::Joystick::X);
			float yPos = sf::Joystick::getAxisPosition(joystick, sf::Joystick::Y);

			//dead zone
			xPos = std::abs(xPos) < JOYSTICK_DEAD_ZONE ? 0.f : xPos;
			yPos = std::abs(yPos) < JOYSTICK_DEAD_ZONE ? 0.f : yPos;
	
			currentScene()->doAction(Action(ActionName::JOYSTICK_MOVE, ActionType::START, sf::Vector2f{ xPos, yPos }));
			
		}
	}
}


void GameEngine::quitGame() {
	m_window.close();
}

void GameEngine::changeScene(SceneID id, bool endCurrentScene)
{
	if (id == SceneID::NONE)
		return;

	if (endCurrentScene) {
		m_sceneMap.erase(m_currentScene);
		SoundPlayer::getInstance().stopAll();
		SoundPlayer::getInstance().removeStoppedSounds();
	}

	if (!m_sceneMap.contains(id))
		m_sceneMap[id] = m_factories[id]();

	m_lastScene = m_currentScene;
	m_currentScene = id;

	changeMusic();
}

sf::RenderWindow& GameEngine::getWindow()
{
	return m_window;
}

void GameEngine::quitLevel()
{
	changeScene(SceneID::MENU, true);
}

void GameEngine::backLevel()
{
	changeScene(SceneID::MENU, false);
}

const Assets& GameEngine::assets() const
{
	return m_assets;
}

GameSettings& GameEngine::settings()
{
	return m_settings;
}

const GameSettings& GameEngine::settings() const
{
	return m_settings;
}

std::string GameEngine::getVersionString() const
{
#ifdef SEAQUEST_VERSION_STR
	return std::string("v") + SEAQUEST_VERSION_STR;
#else
	return "v1.0.0-dev";
#endif
}

void GameEngine::drawBuildVersion()
{
	auto windowSize = m_window.getSize();
	sf::Text versionTxt(getVersionString(), m_assets.getFont("SpecialElite"), 18);
	versionTxt.setFillColor(sf::Color{ 0, 117, 153 });

	auto bounds = versionTxt.getLocalBounds();
	versionTxt.setPosition(
		windowSize.x - bounds.width - bounds.left - 24.f,
		windowSize.y - bounds.height - bounds.top - 24.f
	);
	m_window.draw(versionTxt);
}

Sptr GameEngine::currentScene()
{
	return m_sceneMap.at(m_currentScene);
}

void GameEngine::createFactories()
{
	m_factories[SceneID::MENU] = std::function<Sptr()>(
		[this]() -> Sptr {
			return std::make_shared<Scene_Menu>(this);
		});

	m_factories[SceneID::SETT] = std::function<Sptr()>(
		[this]() -> Sptr {
			return std::make_shared<Scene_Settings>(this);
		});
	m_factories[SceneID::HIGHSCR] = std::function<Sptr()>(
		[this]() -> Sptr {
			return std::make_shared<Scene_HighScores>(this);
		});
	
	m_factories[SceneID::PLAY] = std::function<Sptr()>(
		[this]() -> Sptr {
			return  std::make_shared<Scene_Play>(this);
		});
}

void GameEngine::createMenu()
{
	// create the menu_scene and put in sceneMap
	auto menuScene = std::make_shared<Scene_Menu>(this);
	m_sceneMap[SceneID::MENU] = menuScene;

	// add items to menu_scene
	menuScene->registerItem(MenuItem::PLAY, "PLAY");
	menuScene->registerItem(MenuItem::HIGHSCR, "HIGH SCORES");
	menuScene->registerItem(MenuItem::SETT, "SETTINGS");
	menuScene->registerItem(MenuItem::QUIT, "QUIT");
}

void GameEngine::createMenuSettings()
{
	// create the scene_settings and put in sceneMap
	auto menuSettings = std::make_shared<Scene_Settings>(this);
	m_sceneMap[SceneID::SETT] = menuSettings;

	// add items to scene_settings
	menuSettings->registerItem(MenuItem::SOUND, "Sound Effects");
	menuSettings->registerItem(MenuItem::MUSIC, "Music");
	menuSettings->registerItem(MenuItem::PLAYER_SUB, "Player Sub");
	menuSettings->registerItem(MenuItem::ENEMY_SUB_1, "");
	menuSettings->registerItem(MenuItem::ENEMY_SUB_2, "");
	menuSettings->registerItem(MenuItem::ENEMY_SUB_3, "");
	menuSettings->registerItem(MenuItem::MENU, "Back");
}

void GameEngine::createMenuHighScores()
{
	// create the scene_settings and put in sceneMap
	auto menuHighScores = std::make_shared<Scene_HighScores>(this);
	m_sceneMap[SceneID::HIGHSCR] = menuHighScores;

	// add items to scene_settings
	//menuHighScores->registerItem(MenuItem::SETT, "Settings");
	menuHighScores->registerItem(MenuItem::MENU, "Back");
}

void GameEngine::changeMusic()
{
	// all menus, including Settings and High Scores have the same background music

	// Going to the Play the Game FROM MENU
	if ((m_currentScene == SceneID::PLAY) && (m_lastScene != SceneID::PLAY)) {
		MusicPlayer::getInstance().stop();
		MusicPlayer::getInstance().play("SciFiTheme");
	}

	// Going back to MENU FROM the game play
	if ((m_currentScene != SceneID::PLAY) && (m_lastScene == SceneID::PLAY)) {
		MusicPlayer::getInstance().stop();
		MusicPlayer::getInstance().play("ChillMusic");
	}
}

void GameEngine::initJoystick()
{
	// Open the joystick
	if (!sf::Joystick::isConnected(0)) {
		std::cerr << "No joystick connected!" << std::endl;
	}
}


bool GameEngine::isRunning()
{
	return (m_isRunning && m_window.isOpen());
}