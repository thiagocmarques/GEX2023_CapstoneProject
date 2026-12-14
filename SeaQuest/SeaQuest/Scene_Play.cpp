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



#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Joystick.hpp>
#include "GameEngine.h"
#include "Scene_Play.h"
#include "SoundPlayer.h"
#include "MusicPlayer.h"
#include "Utilities.h"
#include "Entity.h"
#include "Enums.h"


#include <random>
#include <sstream>

namespace {
	std::random_device rd;
	std::mt19937 rng(rd());
}

Scene_Play::Scene_Play(GameEngine* gameEngine)
	: Scene(gameEngine),
	m_worldView(gameEngine->getWindow().getDefaultView()),
	m_worldBounds({ 0, 0 }, { 0, 0 })
{
	init();

}

void Scene_Play::init()
{
	loadInitialTextures();
	registerActions();
	MusicPlayer::getInstance().play("SciFiTheme");


	m_spawnPosition = sf::Vector2f(m_worldBounds.width / 2.f, m_worldView.getSize().y / 2.f + 70.f);
	virtualLaneHeight = (m_worldBounds.height - MIN_Y_POSITION - virtualLaneGap - virtualLaneGap) / (float)virtualLaneCount;
	restartGame(0);
	m_highScoreList.loadFromFile();
}

void Scene_Play::onEnd()
{
}

void Scene_Play::sMovement(sf::Time dt)
{
	sPlayerMovement();


	// move all objects
	for (auto e : m_entityManager.getEntities()) {
		if (e->hasComponent<CTransform>()) {
			auto& tfm = e->getComponent<CTransform>();

			tfm.pos += tfm.vel * dt.asSeconds();
			tfm.rot += tfm.rotVel * dt.asSeconds();


		}
	}
}

void Scene_Play::sViewMovement(sf::Time dt)
{
	static float yVel{ 0.f };

	auto middleScreenPosY = m_worldView.getCenter().y;
	auto halfViewHeight = m_worldView.getSize().y / 2.f;

	auto viewTopPosLimit = middleScreenPosY - halfViewHeight;
	auto viewBottomPosLimit = middleScreenPosY + halfViewHeight + 20.f;

	if (m_isGameOver) {
		auto isOnBottom = (viewBottomPosLimit >= (m_worldBounds.height));
		auto isOnTop = (viewTopPosLimit <= 0.0f);

		if ((yVel > 0 && isOnBottom) || (yVel < 0 && isOnTop))
			yVel *= -1.f;

		m_worldView.move(0.f, yVel * dt.asSeconds());

	}
	else
	{



		auto pVel = m_player->getComponent<CTransform>().vel;
		auto pPos = m_player->getComponent<CTransform>().pos;


		if (pVel.y == 0.0f) return;															// if player not moving (vertical)

		bool isSubmerging = (pVel.y > 0.0f ? true : false);

		if (viewTopPosLimit <= 0.0f && !isSubmerging) return;                               // if view is on the top 
		if (viewBottomPosLimit >= (m_worldBounds.height) && isSubmerging) return;			// if view is on the bottom


		if (pPos.y >= middleScreenPosY && !isSubmerging) return;
		if (pPos.y <= middleScreenPosY && isSubmerging) return;

		auto viewNewY = pVel.y * dt.asSeconds();

		m_worldView.move(0.f, viewNewY);

		if (m_player->getComponent<CState>().state == State::DEAD)
			yVel = pVel.y / 10.f;
	}
}

void Scene_Play::sPlayerMovement()
{
	// no movement if player is not on PLAYING State
	if (m_player->hasComponent<CState>() &&
		m_player->getComponent<CState>().state != State::PLAYING) {
		m_player->getComponent<CTransform>().vel = sf::Vector2f(0.f, 0.f);
		return;
	}


	// player movement
	sf::Vector2f pv;
	auto& pInput = m_player->getComponent<CInput>();

	// case player is using one analog joystick to play
	if (pInput.joystickPos != sf::Vector2f{ 0.f, 0.f }) {
		pv = sf::Vector2f{ pInput.joystickPos.x / 100, pInput.joystickPos.y / 100 };
	}
	else {

		if (pInput.left) pv.x -= 1;
		if (pInput.right) pv.x += 1;
		if (pInput.up) pv.y -= 1;
		if (pInput.down) pv.y += 1;
		pv = normalize(pv);
	}

	// case player is using one analog joystick to play
	if (pInput.joystickPos != sf::Vector2f{ 0.f, 0.f }) {
		pv = sf::Vector2f{ pInput.joystickPos.x / 100, pInput.joystickPos.y / 100 };
	}
	m_player->getComponent<CTransform>().vel = m_playerSpeed * pv;

	if (pInput.shoot && playerCanShoot())
		createBullet(m_player);
}

void Scene_Play::sAdjustPlayer()
{
	if (m_player->hasComponent<CTransform>()
		&& m_player->hasComponent<CCollision>()
		&& m_player->hasComponent<COxygen>()
		) {
		auto vb = getViewBounds();

		auto& pos = m_player->getComponent<CTransform>().pos;
		auto cr = m_player->getComponent<CCollision>().radius;
		float hLimit = 100.f;										// player cannot "touch" the screen horizontal borders

		pos.x = std::max(pos.x, vb.left + cr + hLimit);
		pos.x = std::min(pos.x, vb.left + vb.width - cr - hLimit);
		//pos.y = std::max(pos.y, vb.top + cr);
		pos.y = std::max(pos.y, MIN_Y_POSITION);					// 675.f is the height of waves texture
		pos.y = std::min(pos.y, vb.top + vb.height - cr);

		m_isOnSurface = (pos.y <= MIN_Y_POSITION);					// update isOnSurface attribute
	}
}

void Scene_Play::sAdjustPlayerTexture()
{
	// Player
	if (m_player->hasComponent<CState>()
		&& m_player->hasComponent<CTransform>()) {

		auto playerVel = m_player->getComponent<CTransform>().vel;
		if (playerVel.x == 0.0f)
			return;

		// std::string newState = (pVel.x < 0.0f ? "left" : "right");
		bool isHeadingLeft = (playerVel.x < 0.0f ? true : false);
		auto playerState = m_player->getComponent<CState>();
		auto& tfmHeadingLeft = m_player->getComponent<CTransform>().headingLeft;

		if (playerState.state != State::DEAD) {
			if (isHeadingLeft != tfmHeadingLeft) { // change the animation only if the direction has changed 
				tfmHeadingLeft = isHeadingLeft;

				std::string animName = m_game->settings().playerSub + (tfmHeadingLeft ? "L" : "R");
				m_player->addComponent<CAnimation>(m_game->assets().getAnimation(animName));
			}
		}

	}
}

void Scene_Play::sAdjustDiverTexture()
{
	// Divers
	for (auto diver : m_entityManager.getEntities(EntityType::DIVER)) {

		auto diverVel = diver->getComponent<CTransform>().vel;

		bool isHeadingLeft = (diverVel.x < 0.0f ? true : false);
		auto& tfmHeadingLeft = diver->getComponent<CTransform>().headingLeft;

		if (isHeadingLeft != tfmHeadingLeft) { // change the animation only if the direction has changed 
			tfmHeadingLeft = isHeadingLeft;

			std::string baseName = diver->getComponent<CAnimation>().baseAnimName;
			std::string animName = baseName + (tfmHeadingLeft ? "L" : "R");

			diver->addComponent<CAnimation>(m_game->assets().getAnimation(animName));
			diver->getComponent<CAnimation>().baseAnimName = baseName;
		}

	}
}

void Scene_Play::sAdjustSharkSwimming()
{
	for (auto& shark : m_entityManager.getEntities(EntityType::SHARK)) {
		auto& sharkYVel = shark->getComponent<CTransform>().vel.y;
		if (sharkYVel == 0.f)
			continue;

		auto currentLane = shark->getComponent<CTransform>().currentLane;
		auto initialYPos = MIN_Y_POSITION + currentLane * virtualLaneHeight;
		float spriteHeight = shark->hasComponent<CAnimation>()
			? shark->getComponent<CAnimation>().animation.getSprite().getLocalBounds().height
			: shark->getComponent<CSprite>().sprite.getLocalBounds().height;
		auto maxYSwimmingLength = std::min(spriteHeight, 60.f);

		auto sharkYPos = shark->getComponent<CTransform>().pos.y;

		if ((sharkYPos < initialYPos - maxYSwimmingLength)
			|| (sharkYPos > initialYPos + maxYSwimmingLength))
			sharkYVel *= -1.f;
	}
}

void Scene_Play::sDrawOxygenBar(sf::Color innerBarColor)
{
	float outterBarWidth = m_worldView.getSize().x / 3.f;
	float outterBarHeight = m_worldView.getSize().y / 20.f;
	float innerBarWidth = outterBarWidth;
	float innerBarHeight = outterBarHeight;



	sf::Color outterBarColor = OUTTER_OXGN_BAR_COLOR;
	sf::Color outterBarOutlineColor = sf::Color::White;


	sf::RectangleShape outterBar;
	sf::RectangleShape innerBar;

	auto viewBounds = getViewBounds();
	auto posX = viewBounds.width / 2.f - outterBarWidth / 2.f;
	auto posY = viewBounds.top + outterBarHeight * 0.8f;				// 80% of bar Height

	outterBar.setPosition(posX, posY);
	outterBar.setFillColor(outterBarColor);
	outterBar.setSize(sf::Vector2f(outterBarWidth, outterBarHeight));
	outterBar.setOutlineColor(outterBarOutlineColor);
	outterBar.setOutlineThickness(3.f);

	innerBar.setPosition(posX, posY);
	innerBar.setFillColor(innerBarColor);

	// 
	auto oxygenLevel = m_player->getComponent<COxygen>().oxygenLvl;
	innerBarWidth = oxygenLevel / 100.f * outterBarWidth;

	innerBar.setSize(sf::Vector2f(innerBarWidth, innerBarHeight));

	m_game->getWindow().draw(outterBar);
	m_game->getWindow().draw(innerBar);

	// drawing the loaded diver count
	sf::Sprite diverIcon;
	diverIcon.setTexture(m_game->assets().getTexture("DiverMini"));
	auto diverCount = m_player->getComponent<CDivers>().diversCount;
	auto maxDivers = m_player->getComponent<CDivers>().MAX_DIVERS;

	centerOrigin(diverIcon);
	auto diverBounds = diverIcon.getLocalBounds();

	auto gapY = 13.f;
	auto gapX = (outterBarWidth - (maxDivers * diverBounds.width)) / (maxDivers - 1.f);

	auto diverPosX = posX + diverBounds.width / 2.f;
	auto diverPosY = posY + outterBarHeight + diverBounds.height / 2.f + gapY;

	for (size_t i = 0; i < diverCount; i++) {
		diverIcon.setPosition(diverPosX, diverPosY);
		m_game->getWindow().draw(diverIcon);


		diverPosX += diverBounds.width + gapX;
	}



	// WORD "Oxygen" beside the oxygen Bar
	sf::Text oxygenText("Oxygen", m_game->assets().getFont("SkyBridge"), outterBarHeight * 0.7f);  // font size = % of bar Height
	centerOrigin(oxygenText);

	// as the text has center origin, I need to calculate its positions based on its half height and half width
	auto textBounds = oxygenText.getLocalBounds();
	posX += (-15.f - textBounds.width / 2.f);
	posY = viewBounds.top + outterBarHeight * 0.8f + textBounds.height / 2.f;
	oxygenText.setPosition(posX, posY);
	oxygenText.setFillColor(sf::Color::Black);
	oxygenText.setOutlineColor(sf::Color::White);
	oxygenText.setOutlineThickness(2.f);

	m_game->getWindow().draw(oxygenText);


}

void Scene_Play::sDrawScore()
{

	float scoreHeight = m_worldView.getSize().y / 20.f;
	std::stringstream scoreSstream;
	scoreSstream << gameScore;
	auto score = scoreSstream.str();

	int zero_padding = 9 - score.length();
	for (int i = 0; i < zero_padding; i++) {
		score = '0' + score;
	}


	sf::Text scoreTxt(score, m_game->assets().getFont("SkyBridge"), scoreHeight * 0.9f);  // font size = 90% of scoreHeight
	scoreTxt.setLetterSpacing(4.f);
	centerOrigin(scoreTxt);

	// as the text has center origin, I need to calculate its positions based on its half height and half width
	auto textBounds = scoreTxt.getLocalBounds();
	auto viewBounds = getViewBounds();
	auto posX = m_worldView.getSize().x - textBounds.width / 2.f - 30.f;
	auto posY = viewBounds.top + scoreHeight * 0.8f + textBounds.height / 2.f;

	scoreTxt.setPosition(posX, posY);
	scoreTxt.setFillColor(sf::Color::Black);
	scoreTxt.setOutlineColor(sf::Color::White);
	scoreTxt.setOutlineThickness(2.f);

	m_game->getWindow().draw(scoreTxt);




	sf::Text titleTxt("SEAQUEST", m_game->assets().getFont("SkyBridge"), scoreHeight * 0.4f);  // font size = 40% of scoreHeight
	centerOrigin(titleTxt);

	// as the text has center origin, I need to calculate its positions based on its half height and half width
	auto titleBounds = titleTxt.getLocalBounds();
	auto titlePosX = titleBounds.width / 2.f + 30.f;
	auto titlePosY = viewBounds.top + scoreHeight * 0.8f + titleBounds.height / 2.f;

	titleTxt.setPosition(titlePosX, titlePosY + titleBounds.height / 2.f);
	titleTxt.setFillColor(sf::Color::Black);
	titleTxt.setOutlineColor(sf::Color::White);
	titleTxt.setOutlineThickness(2.f);

	m_game->getWindow().draw(titleTxt);


	// drawing the life counter sub ico
	sf::Sprite subIcon;
	subIcon.setTexture(m_game->assets().getTexture(m_game->settings().getPlayerMiniTextureName()));
	centerOrigin(subIcon);

	auto subPos = titleTxt.getPosition();
	subPos.x -= subIcon.getLocalBounds().width / 2.f;
	subPos.y += 50.f;

	subIcon.setPosition(subPos);
	m_game->getWindow().draw(subIcon);

	// drawing the life counter number
	std::stringstream extraLifeCounter;
	extraLifeCounter << "x " << m_extraLivesCount;
	sf::Text lifeCounterTxt(extraLifeCounter.str(), m_game->assets().getFont("SkyBridge"), scoreHeight * 0.5f);
	centerOrigin(lifeCounterTxt);

	auto lifeCounterPos = subPos;
	lifeCounterPos.x += subIcon.getLocalBounds().width / 2.f + 25.f;

	lifeCounterTxt.setPosition(lifeCounterPos);
	lifeCounterTxt.setFillColor(sf::Color::White);
	lifeCounterTxt.setOutlineColor(sf::Color::Black);
	lifeCounterTxt.setOutlineThickness(1.f);

	m_game->getWindow().draw(lifeCounterTxt);


	// drawing the word level
	std::stringstream gameLevel;
	gameLevel << "LEVEL";
	sf::Text gameLevelTxt(gameLevel.str(), m_game->assets().getFont("SkyBridge"), scoreHeight * 0.40f);

	auto gameLvlTxtPos = titleTxt.getLocalBounds();
	gameLevelTxt.setPosition(titlePosX + gameLevelTxt.getLocalBounds().width * 2, titlePosY);
	gameLevelTxt.setFillColor(sf::Color::Black);
	gameLevelTxt.setOutlineColor(sf::Color::White);
	gameLevelTxt.setOutlineThickness(2.f);

	m_game->getWindow().draw(gameLevelTxt);

	// drawing the game level
	std::stringstream nmbLevel;
	nmbLevel << m_gameLevel;

	sf::Text level(nmbLevel.str(), m_game->assets().getFont("SkyBridge"), scoreHeight * 0.8f);
	centerOrigin(level);
	auto levelPos = gameLevelTxt.getPosition();
	//gameLevelTxt origin is the top left corner
	levelPos.x += gameLevelTxt.getLocalBounds().width / 2.f;
	levelPos.y += gameLevelTxt.getLocalBounds().height * 2.f;

	level.setPosition(levelPos);
	level.setFillColor(sf::Color::Black);
	level.setOutlineColor(sf::Color::White);
	level.setOutlineThickness(1.f);

	m_game->getWindow().draw(level);




}

void Scene_Play::sCollisions()
{
	if (m_player->hasComponent<CCollision>()
		&& m_player->hasComponent<CTransform>()
		&& m_player->hasComponent<CState>()
		&& m_player->isActive()
		) {
		auto playerPos = m_player->getComponent<CTransform>().pos;
		auto playerCr = m_player->getComponent<CCollision>().radius;

		// collisions between player and divers
		if (!isSubFullyLoaded()) { // when sub is full, player doesn't collide with divers
			for (auto diver : m_entityManager.getEntities(EntityType::DIVER)) {
				if (diver->hasComponent<CTransform>()
					&& diver->hasComponent<CCollision>()) {

					auto diverPos = diver->getComponent<CTransform>().pos;
					auto diverCr = diver->getComponent<CCollision>().radius;

					if (dist(diverPos, playerPos) < (diverCr + playerCr)) {
						diverLoad();
						diver->destroy();
					}
				}
			}
		}
		// collisions between player and enemy_subs
		for (auto enemySub : m_entityManager.getEntities(EntityType::ENEMY_SUB)) {
			if (enemySub->hasComponent<CTransform>()
				&& enemySub->hasComponent<CCollision>()) {

				auto enemySubPos = enemySub->getComponent<CTransform>().pos;
				auto enemySubCr = enemySub->getComponent<CCollision>().radius;

				if (dist(enemySubPos, playerPos) < (enemySubCr + playerCr)) {
					m_player->getComponent<CState>().state = State::DEAD;
					enemySub->destroy();
				}
			}
		}

		// collisions between player and enemy_bullets
		for (auto enemyBullet : m_entityManager.getEntities(EntityType::ENEMY_BULLET)) {
			if (enemyBullet->hasComponent<CTransform>()
				&& enemyBullet->hasComponent<CCollision>()) {

				auto enemyBulPos = enemyBullet->getComponent<CTransform>().pos;
				auto enemyBulCr = enemyBullet->getComponent<CCollision>().radius;

				if (dist(enemyBulPos, playerPos) < (enemyBulCr + playerCr)) {
					m_player->getComponent<CState>().state = State::DEAD;
					enemyBullet->destroy();
				}
			}
		}

		// collisions between player and sharks
		for (auto shark : m_entityManager.getEntities(EntityType::SHARK)) {
			if (shark->hasComponent<CTransform>()
				&& shark->hasComponent<CCollision>()) {

				auto sharkPos = shark->getComponent<CTransform>().pos;
				auto sharkCr = shark->getComponent<CCollision>().radius;

				if (dist(sharkPos, playerPos) < (sharkCr + playerCr)) {
					m_player->getComponent<CState>().state = State::DEAD;
					shark->destroy();
				}
			}
		}
	}

	// collisions between player bullets and enemies
	for (auto pBullet : m_entityManager.getEntities(EntityType::PLAYER_BULLET)) {
		if (pBullet->hasComponent<CTransform>()
			&& pBullet->hasComponent<CCollision>()) {

			auto pBulletPos = pBullet->getComponent<CTransform>().pos;
			auto pBulletCr = pBullet->getComponent<CCollision>().radius;

			for (auto enemySub : m_entityManager.getEntities(EntityType::ENEMY_SUB)) {
				if (enemySub->hasComponent<CTransform>()
					&& enemySub->hasComponent<CCollision>()) {

					auto enemySubPos = enemySub->getComponent<CTransform>().pos;
					auto enemySubCr = enemySub->getComponent<CCollision>().radius;

					if (dist(enemySubPos, pBulletPos) < (enemySubCr + pBulletCr)) {
						gameScore += POINTS_PER_ENEMY_SUB;
						enemySub->destroy();
						pBullet->destroy();
						SoundPlayer::getInstance().play("KillEnemy");
					}
				}
			}

			for (auto shark : m_entityManager.getEntities(EntityType::SHARK)) {
				if (shark->hasComponent<CTransform>()
					&& shark->hasComponent<CCollision>()) {

					auto sharkPos = shark->getComponent<CTransform>().pos;
					auto sharkCr = shark->getComponent<CCollision>().radius;

					if (dist(sharkPos, pBulletPos) < (sharkCr + pBulletCr)) {
						gameScore += POINTS_PER_SHARK;
						shark->destroy();
						pBullet->destroy();
						SoundPlayer::getInstance().play("KillShark");
					}
				}
			}
		}
	}


	// collisions between divers and sharks and enemysubs
	for (auto diver : m_entityManager.getEntities(EntityType::DIVER)) {
		// only check collisions if the diver is inside the View
		if (isNttInsideBounds(diver)) {
			auto isColliding = false;
			if (diver->hasComponent<CTransform>()
				&& diver->hasComponent<CCollision>()) {

				auto diverPos = diver->getComponent<CTransform>().pos;
				auto diverCr = diver->getComponent<CCollision>().radius;
				auto& diverVelX = diver->getComponent<CTransform>().vel.x;
				auto& diverOrigVelX = diver->getComponent<CTransform>().originalVel.x;

				for (auto enemySub : m_entityManager.getEntities(EntityType::ENEMY_SUB)) {
					if (enemySub->hasComponent<CTransform>()
						&& enemySub->hasComponent<CCollision>()) {

						auto enemySubPos = enemySub->getComponent<CTransform>().pos;
						auto enemySubCr = enemySub->getComponent<CCollision>().radius;
						auto enemySubVel = enemySub->getComponent<CTransform>().vel;

						if (dist(enemySubPos, diverPos) < (enemySubCr + diverCr)) {
							if (diverVelX != enemySubVel.x) {
								diverOrigVelX = diverVelX;
								diverVelX = enemySubVel.x;
							}
							isColliding = true;
						}
					}
				}

				for (auto shark : m_entityManager.getEntities(EntityType::SHARK)) {
					if (shark->hasComponent<CTransform>()
						&& shark->hasComponent<CCollision>()) {

						auto sharkPos = shark->getComponent<CTransform>().pos;
						auto sharkCr = shark->getComponent<CCollision>().radius;
						auto sharkVel = shark->getComponent<CTransform>().vel;

						if (dist(sharkPos, diverPos) < (sharkCr + diverCr)) {
							if (diverVelX != sharkVel.x) {
								diverOrigVelX = diverVelX;
								diverVelX = sharkVel.x;
							}
							isColliding = true;
						}
					}
				}

				if (!isColliding)
					diverVelX = diverOrigVelX;
			}
		}
	}


}

void Scene_Play::sRemoveEntitiesOutOfGame()
{
	auto battlefield = m_worldBounds;
	float expandedArea = 200.f;
	battlefield.left -= expandedArea;
	battlefield.width += expandedArea * 2.f;
	float buffer = 100.f;

	for (auto e : m_entityManager.getEntities()) {
		if (e->hasComponent<CTransform>()) {
			auto pos = e->getComponent<CTransform>().pos;

			if (pos.x < (battlefield.left - buffer) ||
				pos.x >(battlefield.left + battlefield.width + buffer) ||
				pos.y < (battlefield.top - buffer) ||
				pos.y >(battlefield.top + battlefield.height + buffer)) {

				e->destroy();
			}
		}
	}
}

void Scene_Play::sAnimation(sf::Time dt)
{
	for (auto e : m_entityManager.getEntities()) {

		// draw the world
		if (e->getComponent<CAnimation>().has) {
			auto& anim = e->getComponent<CAnimation>();
			anim.animation.update(dt);
			if (anim.animation.hasEnded())
				e->destroy();
		}
	}
}

void Scene_Play::diverLoad()
{
	if (m_player->hasComponent<CDivers>()) {
		auto& diversCount = m_player->getComponent<CDivers>().diversCount;
		auto maxDivers = m_player->getComponent<CDivers>().MAX_DIVERS;

		if (diversCount < maxDivers) {
			diversCount++;
			if (diversCount == maxDivers)
				SoundPlayer::getInstance().play("LoadLastDiver");
			else
				SoundPlayer::getInstance().play("LoadDiver");

		}
	}
}

void Scene_Play::diverUnload()
{
	if (m_player->hasComponent<CDivers>()
		&& m_player->hasComponent<CState>()) {
		auto& diversCount = m_player->getComponent<CDivers>().diversCount;

		if (diversCount > 0) {
			diversCount--;
			//if (m_player->getComponent<CState>().state == State::UNLOAD)
			SoundPlayer::getInstance().play("UnloadDiver");
		}
	}
}

bool Scene_Play::isSubFullyLoaded()
{
	if (m_player->hasComponent<CDivers>()) {
		auto diversCount = m_player->getComponent<CDivers>().diversCount;
		auto maxDivers = m_player->getComponent<CDivers>().MAX_DIVERS;

		return diversCount == maxDivers;
	}
	return false;
}

bool Scene_Play::isSubEmpty()
{
	if (m_player->hasComponent<CDivers>()) {
		auto diversCount = m_player->getComponent<CDivers>().diversCount;

		return diversCount == 0;
	}
	return false;
}

void Scene_Play::sUpdateOxygenLevel(sf::Time dt)
{
	if (m_player->hasComponent<COxygen>()
		&& m_player->hasComponent<CState>()
		) {

		auto& playerState = m_player->getComponent<CState>().state;

		auto& cOxygen = m_player->getComponent<COxygen>();
		auto& oxgnLvl = cOxygen.oxygenLvl;

		if (playerState == State::PLAYING
			|| playerState == State::SPAWN
			|| playerState == State::REFILL) {

			if (m_isOnSurface)
				oxgnLvl += cOxygen.fillingRate * dt.asSeconds();
			else
				oxgnLvl -= cOxygen.drainRate * dt.asSeconds();

			oxgnLvl = std::min(oxgnLvl, MAX_OXGN_LVL);
			oxgnLvl = std::max(oxgnLvl, MIN_OXGN_LVL);

			if (oxgnLvl <= MIN_OXGN_LVL)
				playerState = State::DEAD;
		}
		else if (playerState == State::SCORE) {
			oxgnLvl -= cOxygen.fillingRate * dt.asSeconds();

			oxgnLvl = std::max(oxgnLvl, MIN_OXGN_LVL);

			if (oxgnLvl <= MIN_OXGN_LVL) {
				playerState = State::UNLOAD;
				//SoundPlayer::getInstance().stopAll();
			}
		}
	}
}

void Scene_Play::updateState()
{
	if (m_player->hasComponent<COxygen>() &&
		m_player->hasComponent<CTransform>() &&
		m_player->hasComponent<CState>()) {

		// only update state if player is not DEAD
		if (m_player->getComponent<CState>().state != State::DEAD) {

			auto& pState = m_player->getComponent<CState>().state;
			auto  oxgnLvl = m_player->getComponent<COxygen>().oxygenLvl;

			// if player was draining oxygen then it was submerged;
			bool wasSubmerged = m_player->getComponent<COxygen>().isDrainingOxygen;

			// if player got to surface now
			if (m_isOnSurface && wasSubmerged) {
				if (isSubEmpty()) {
					pState = State::DEAD;
				}
				else {
					if (isSubFullyLoaded()) {
						//if (pState == State::PLAYING) 
						pState = State::OXYGEN_BONUS;
					}
					else {
						pState = State::REFILL;
					}
					m_gameLevel++;
				}

				// TODO unload divers and give points per diver

				// play refill sound only when the player gets to the surface
				if (pState == State::REFILL)
					SoundPlayer::getInstance().play("OxygenRefill");
			}


			if ((pState == State::SPAWN)) {
				SoundPlayer::getInstance().play("OxygenRefill");
				pState = State::REFILL;
			}

			if (pState == State::REFILL) {
				if (oxgnLvl >= 100.f) {
					//SoundPlayer::getInstance().stopAll();
					diverUnload();
					pState = State::PLAYING;
				}
				else if (oxgnLvl <= 1.f) {
					SoundPlayer::getInstance().play("OxygenRefill");
				}
			}

			// updating isDrainingOxygen attribute
			m_player->getComponent<COxygen>().isDrainingOxygen = !m_isOnSurface;

			if (pState == State::OXYGEN_BONUS || pState == State::SCORE || pState == State::UNLOAD)
				updateScore();
		}
	}
}

void Scene_Play::updateScore()
{
	if (m_player->hasComponent<CState>()
		&& m_player->hasComponent<CDivers>()
		&& m_player->hasComponent<COxygen>()
		) {

		static sf::Clock scoreClock;
		static sf::Time timeSinceLastRestart;

		auto& pState = m_player->getComponent<CState>().state;


		// If player got to surface fully loaded starts the pass level procedure
		if (pState == State::OXYGEN_BONUS) {
			timeSinceLastRestart = sf::Time::Zero;
			pState = State::SCORE;
			scoreClock.restart();
			SoundPlayer::getInstance().play("DroppingOxygen");
		}
		// Get points for remaning oxygen 
		else if (pState == State::SCORE) {
			sf::Time elapsedTime = scoreClock.restart();
			timeSinceLastRestart += elapsedTime;
			sf::Time soundLength = sf::seconds(DROP_OXGN_SOUND_LENGTH);

			if (timeSinceLastRestart > soundLength) {
				timeSinceLastRestart -= soundLength;
				SoundPlayer::getInstance().play("DroppingOxygen");
			}

			gameScore += POINTS_PER_OXYGEN;
		}
		// Get points for every diver onboard
		else if (pState == State::UNLOAD) {
			sf::Time elapsedTime = scoreClock.restart();
			timeSinceLastRestart += elapsedTime;
			sf::Time soundLength = sf::seconds(UNLOAD_SOUND_LENGTH);

			if (timeSinceLastRestart > soundLength) {
				timeSinceLastRestart -= soundLength;
				diverUnload();
				gameScore += POINTS_PER_DIVER;
			}

			// after unloading all divers 
			if (isSubEmpty()) {
				pState = State::REFILL;
				//				m_gameLevel++;
			}
		}
	}

}

void Scene_Play::createBullet(NttPtr ntt)
{

	if (ntt->hasComponent<CTransform>()
		&& (ntt->hasComponent<CSprite>() || ntt->hasComponent<CAnimation>())) {

		auto facingLeft = ntt->getComponent<CTransform>().headingLeft;
		auto nttPos = ntt->getComponent<CTransform>().pos;

		EntityType tag = ntt->getTag() ==
			EntityType::PLAYER ? EntityType::PLAYER_BULLET : EntityType::ENEMY_BULLET;

		float xGap;
		float speed;

		std::string textureName;

		// only allows player bullets creation if the player state is PLAYING
		if (tag == EntityType::PLAYER_BULLET
			&& m_player->hasComponent<CState>()
			&& m_player->getComponent<CState>().state == State::PLAYING) {

			xGap = 36.f;
			nttPos.y += 15.f;
			SoundPlayer::getInstance().play("Shoot");

			speed = facingLeft ? -m_bulletSpeed : m_bulletSpeed;
			textureName = facingLeft ? "BulletL" : "BulletR";
		}
		else
		{
			const auto& gun = ntt->getComponent<CGun>();
			xGap = gun.fireOffsetX;
			nttPos.y += 10.f;
			speed = ntt->getComponent<CTransform>().vel.x * 1.75f;
			textureName = gun.bulletBaseName.empty()
				? ("EnemyBullet" + std::to_string(gun.baseBulletType))
				: gun.bulletBaseName;
			textureName += facingLeft ? "L" : "R";
			SoundPlayer::getInstance().play("EnemyShoot");
		}

		nttPos.x = facingLeft ? nttPos.x - xGap : nttPos.x + xGap;
		auto bullet = m_entityManager.addEntity(tag);
		bullet->addComponent<CTransform>(nttPos, sf::Vector2f(speed, 0.f));
		bullet->addComponent<CSprite>(m_game->assets().getTexture(textureName));
		bullet->addComponent<CCollision>(BULLET_COLLISION_RADIUS);

	}
}

bool Scene_Play::playerCanShoot()
{
	if (m_isOnSurface)
		return false;

	auto& pBullets = m_entityManager.getEntities(EntityType::PLAYER_BULLET);
	for (auto bul : pBullets) {
		auto bulPos = bul->getComponent<CTransform>().pos;
		if (bulPos.x <= m_worldBounds.width && bulPos.x >= 0.f)
			return false;
	}
	return true;
}

bool Scene_Play::subCanShoot(NttPtr ntt)
{
	auto nttHeadingLeft = ntt->getComponent<CTransform>().headingLeft;
	auto nttCurrentLane = ntt->getComponent<CTransform>().currentLane;
	auto nttPosX = ntt->getComponent<CTransform>().pos.x;

	for (auto e : m_entityManager.getEntities()) {
		if (e->getTag() == EntityType::DIVER || e->getTag() == EntityType::ENEMY_SUB) {
			auto eCurrentLane = e->getComponent<CTransform>().currentLane;
			auto ePosX = e->getComponent<CTransform>().pos.x;

			if (eCurrentLane == nttCurrentLane) {
				if ((nttHeadingLeft && (ePosX < nttPosX)) || (!nttHeadingLeft && (ePosX > nttPosX)))
					return false;
			}
		}
	}
	return true;
	return false;
}

void Scene_Play::lowOxygenWarning()
{
	if (m_player->hasComponent<COxygen>()
		&& m_player->hasComponent<CState>()
		&& m_player->getComponent<CState>().state == State::PLAYING
		) {

		static sf::Clock oxygenClock;
		static sf::Time timeSinceLastRestart{ sf::Time::Zero };

		auto& cOxygen = m_player->getComponent<COxygen>();
		auto wasLowOxygen = cOxygen.isLowOxygen;

		cOxygen.isLowOxygen = (cOxygen.oxygenLvl <= LOW_OXYGEN_LVL && !m_isOnSurface);

		if (cOxygen.isLowOxygen && !wasLowOxygen) {
			timeSinceLastRestart = sf::Time::Zero;
			oxygenClock.restart();
			SoundPlayer::getInstance().play("LowOxygenWarn");
		}
		else if (cOxygen.isLowOxygen) {

			sf::Time elapsedTime = oxygenClock.restart();
			timeSinceLastRestart += elapsedTime;
			sf::Time soundLength = sf::seconds(LOW_OXGN_SOUND_LENGTH);

			if (timeSinceLastRestart > soundLength) {
				timeSinceLastRestart -= soundLength;
				SoundPlayer::getInstance().play("LowOxygenWarn");
			}
		}
	}
}

void Scene_Play::checkIfDead()
{
	static sf::Clock deadClock;
	static sf::Time	 timeSinceLastRestart;

	if (m_player->hasComponent<CState>()
		&& m_player->hasComponent<CTransform>()
		&& (m_player->hasComponent<CSprite>() || m_player->hasComponent<CAnimation>())
		&& m_player->isActive()
		) {
		auto& pState = m_player->getComponent<CState>();
		auto& pTfm = m_player->getComponent<CTransform>();

		if (pState.state == State::DEAD) {
			if (timeSinceLastRestart == sf::Time::Zero)
				SoundPlayer::getInstance().play("PlayerDies");

			sf::Time elapsedTime = deadClock.restart();
			timeSinceLastRestart += elapsedTime;

			if (timeSinceLastRestart < sf::seconds(PLR_DEAD_SOUND_LENGTH)) {
				if (m_player->hasComponent<CAnimation>())
					m_player->removeComponent<CAnimation>();

				std::uniform_int_distribution left(0, 2); // first 3 indexes are sub facing-left textures
				std::uniform_int_distribution right(3, 5); // last 3 indexes are sub facing-right textures
				const auto& deadTexture = pTfm.headingLeft
					? deadSubTxtreMap.at(left(rng))
					: deadSubTxtreMap.at(right(rng));

				if (!m_player->hasComponent<CSprite>())
					m_player->addComponent<CSprite>(deadTexture);
				else
					m_player->getComponent<CSprite>().sprite.setTexture(deadTexture);
			}
			else {
				m_player->destroy();
				//std::cout << "Player Destroyed\n";
				deadClock.restart();
				timeSinceLastRestart = sf::Time::Zero;
			}
		}
		else // pState not equal DEAD
		{
			deadClock.restart();
			timeSinceLastRestart = sf::Time::Zero;
		}
	}
	else  // there is no player, which means it was destroyed
	{
		sf::Time elapsedDestroyedTime = deadClock.restart();
		timeSinceLastRestart += elapsedDestroyedTime;

		// a little delay before restarting the game
		if (timeSinceLastRestart > sf::seconds(DELAY_TO_RESTART)) {
			if (m_extraLivesCount > 0) {
				m_extraLivesCount--;
				restartGame(m_player->getComponent<CDivers>().diversCount);
			}
			else
			{
				//GAME OVER
				m_isGameOver = true;
				m_isHighScore = m_highScoreList.checkHighScore(gameScore);
				m_isTypingName = m_isHighScore;
				MusicPlayer::getInstance().stop();
				MusicPlayer::getInstance().play("GameOver");
			}
		}

	}
}

void Scene_Play::restartGame(size_t previousDiverCount)
{
	for (auto ntt : m_entityManager.getEntities()) {
		if (ntt->getTag() != EntityType::BACKGROUND
			&& ntt->getTag() != EntityType::FOREGROUND)
			ntt->destroy();
	}
	m_worldView.setCenter(m_spawnPosition);
	spawnPlayer();

	// passing the same amount of divers the player had before dying
	if (previousDiverCount > 0)
		m_player->getComponent<CDivers>().diversCount = previousDiverCount;

	//initializing lane controls (to avoid multiple entities spawning in the same lane)
	for (auto i = 0; i < virtualLaneCount; i++) {
		enemiesInLanes.push_back(EntityType::NONE);
		diversInLanes.push_back(EntityType::NONE);
	}

}

void Scene_Play::checkExtraLife()
{
	int countXtra = (gameScore / EXTRA_LIFE_SCORE) - m_extraLivesEarned;

	if (countXtra > 0) {
		m_extraLivesEarned += countXtra;
		m_extraLivesCount += countXtra;
		SoundPlayer::getInstance().play("XtraLife");
	}

}

int Scene_Play::laneFreeToSpawn(EntityType typeToCheck)
{
	std::vector<int> countNttInLanes(virtualLaneCount);

	// divers can spawn in any lane with no other diver present
	if (typeToCheck == EntityType::DIVER) {
		for (auto diver : m_entityManager.getEntities(typeToCheck)) {
			if (diver->hasComponent<CTransform>()) {
				auto currentLane = diver->getComponent<CTransform>().currentLane;
				countNttInLanes[currentLane - 1]++;
			}
		}
	}
	// sharks and subs cannot spawn if other sharks or subs are already in the same lane
	else if (typeToCheck == EntityType::ENEMY_SUB || typeToCheck == EntityType::SHARK) {
		for (auto sub : m_entityManager.getEntities(EntityType::ENEMY_SUB)) {
			if (sub->hasComponent<CTransform>()) {
				auto currentLane = sub->getComponent<CTransform>().currentLane;
				countNttInLanes[currentLane - 1]++;
			}
		}
		for (auto shark : m_entityManager.getEntities(EntityType::SHARK)) {
			if (shark->hasComponent<CTransform>()) {
				auto currentLane = shark->getComponent<CTransform>().currentLane;
				countNttInLanes[currentLane - 1]++;
			}
		}
	}

	// if no lane is available, return -1
	bool available = false;
	for (auto nttInLane : countNttInLanes)
		if (nttInLane == 0) available = true;

	// case exists at least one lane available, select one to return
	if (available) {
		std::uniform_int_distribution randomLane(1, virtualLaneCount);
		auto selectedLane = randomLane(rng);
		while (countNttInLanes[selectedLane - 1] != 0) {
			selectedLane = randomLane(rng);
		}

		return selectedLane;
	}
	// case there is no lane available, return -1
	else {
		return -1;
	}
}

bool Scene_Play::isLaneFree(EntityType typeToCheck, int laneNumber)
{
	// divers can spawn in any lane with no other diver present
	if (typeToCheck == EntityType::DIVER) {
		for (auto diver : m_entityManager.getEntities(typeToCheck)) {
			if (diver->hasComponent<CTransform>()) {
				auto currentLane = diver->getComponent<CTransform>().currentLane;
				if (laneNumber == currentLane)
					return false;
			}
		}
	}
	// sharks and subs cannot spawn if other sharks or subs are already in the same lane
	else if (typeToCheck == EntityType::ENEMY_SUB || typeToCheck == EntityType::SHARK) {
		for (auto sub : m_entityManager.getEntities(EntityType::ENEMY_SUB)) {
			if (sub->hasComponent<CTransform>()) {
				auto currentLane = sub->getComponent<CTransform>().currentLane;
				if (laneNumber == currentLane)
					return false;
			}
		}
		for (auto shark : m_entityManager.getEntities(EntityType::SHARK)) {
			if (shark->hasComponent<CTransform>()) {
				auto currentLane = shark->getComponent<CTransform>().currentLane;
				if (laneNumber == currentLane)
					return false;
			}
		}
	}
	return true;
}

bool Scene_Play::isHorizontalCollision(NttPtr diver, NttPtr ntt2)
{
	auto diverTfm = diver->getComponent<CTransform>();
	auto ntt2Tfm = ntt2->getComponent<CTransform>();

	auto diverLane = diverTfm.currentLane;
	auto ntt2Lane = ntt2Tfm.currentLane;

	if (diverLane != ntt2Lane)
		return false;

	auto diverPosX = diverTfm.pos.x;
	auto ntt2PosX = ntt2Tfm.pos.x;
	auto diverCr = diver->getComponent<CCollision>().radius;
	auto ntt2Cr = ntt2->getComponent<CCollision>().radius;
	auto ntt2HeadingLeft = ntt2Tfm.vel.x < 0 ? true : false;

	if (ntt2HeadingLeft && ((diverPosX + diverCr) < (ntt2PosX - ntt2Cr)))
		return true;

	if (!ntt2HeadingLeft && ((diverPosX - diverCr) > (ntt2PosX + ntt2Cr)))
		return true;


	return false;
}

void Scene_Play::askPlayerName()
{
	auto bounds = getViewBounds();

	sf::Text inputText;
	inputText.setFont(m_game->assets().getFont("SpecialElite"));
	inputText.setCharacterSize(30);
	inputText.setFillColor(sf::Color::Black);

	sf::RectangleShape inputBox(sf::Vector2f(600.f, 50.f));
	inputBox.setFillColor(sf::Color(122, 122, 122, 122));
	inputBox.setOutlineThickness(2.f);
	inputBox.setOutlineColor(sf::Color::Black);
	auto centerX = bounds.left + bounds.width / 2.f;
	auto centerY = bounds.top + bounds.height / 2.f;
	inputBox.setPosition(centerX - inputBox.getLocalBounds().width / 2.f, centerY + 200.f);

	inputText.setString(m_playerName);
	inputText.setPosition(centerX - inputText.getLocalBounds().width / 2.f, inputBox.getPosition().y + 5.f);

	sf::Text highScoreMsg;
	highScoreMsg.setFont(m_game->assets().getFont("Magneon"));
	highScoreMsg.setCharacterSize(30);
	highScoreMsg.setFillColor(sf::Color::Black);
	highScoreMsg.setOutlineColor(sf::Color::White);
	highScoreMsg.setString("New highscore! Enter your name:");
	highScoreMsg.setPosition(centerX - highScoreMsg.getLocalBounds().width / 2.f, inputBox.getPosition().y - 50.f);

	m_game->getWindow().draw(highScoreMsg);
	m_game->getWindow().draw(inputBox);
	m_game->getWindow().draw(inputText);
}


void Scene_Play::update(sf::Time dt)
{
	if (m_isPaused)											// if game is paused, we skip all method calls
		return;

	m_entityManager.update();								// Entity manager update

	sViewMovement(dt);										// adjust the view

	sAdjustPlayer();										// adjust player inside the world bounds
	sMovement(dt);											// adjust every entity movement
	sAdjustSharkSwimming();									// makes sharks to swim in a SIN-FORMAT path
	sUpdateOxygenLevel(dt);									// update the oxygen level according to player position (surface/sumerged)
	lowOxygenWarning();										// plays warning sound if the oxygen level is below a certain amount
	updateState();											// update the player state according to the game events

	// if the game is player or we are in the game over screen, the game keeps spawning divers, sharks and enemy subs
	if (m_player->getComponent<CState>().state == State::PLAYING || m_isGameOver) {
		spawnDivers();										// randomly spawn divers
		spawnEnemySubs();									// randomly enamy submarines
		spawnSharks();										// randomly spawn sharks
	}
	sCollisions();											// collision detection mechanism
	sAdjustPlayerTexture();									// change player texture according to its direction
	sAdjustDiverTexture();									// change diver texture according to its direction
	sGunUpdate(dt);											// update for entities that have CGun Component
	sAnimation(dt);											// update for entities that have CAnimation Component
	checkExtraLife();										// check if player got a certain amount of points or its multiple to get an extra life

	sRemoveEntitiesOutOfGame();								// remove every entity outside the game limits (view + offset) from the entity manager

	if (!m_isGameOver) checkIfDead();						// if game is not over, check if the player was killed
	SoundPlayer::getInstance().removeStoppedSounds();		// every cicle we must remove the stopped sounds from the soundPlayer buffer
}

void Scene_Play::sDoAction(const Action& action)
{
	// On Key Press
	if (action.getType() == ActionType::START) {

		if (action.getName() == ActionName::PAUSE) { if (!m_isGameOver) setPaused(!m_isPaused); }
		else if (action.getName() == ActionName::QUIT) { if (!m_isTypingName) m_game->quitLevel(); }
		else if (action.getName() == ActionName::BACK) { m_game->backLevel(); }

		else if (action.getName() == ActionName::TOGGLE_TEXTURE) { if (!m_isTypingName) m_drawTextures = !m_drawTextures; }
		else if (action.getName() == ActionName::TOGGLE_COLLISION) { if (!m_isTypingName) m_drawAABB = !m_drawAABB; }
		else if (action.getName() == ActionName::TOGGLE_GRID) { if (!m_isTypingName) m_drawGrid = !m_drawGrid; }

		// Player control
		else if (action.getName() == ActionName::LEFT) { if (!m_isTypingName) m_player->getComponent<CInput>().left = true; }
		else if (action.getName() == ActionName::RIGHT) { if (!m_isTypingName) m_player->getComponent<CInput>().right = true; }
		else if (action.getName() == ActionName::UP) { if (!m_isTypingName) m_player->getComponent<CInput>().up = true; }
		else if (action.getName() == ActionName::DOWN) { if (!m_isTypingName) m_player->getComponent<CInput>().down = true; }

		// firing weapons
		else if (action.getName() == ActionName::FIRE) { if (!m_isTypingName) m_player->getComponent<CInput>().shoot = true; }

		// testing
		//else if (action.getName() == ActionName::TEST_DIVER_UP) { if (!m_isTypingName) m_gameLevel++; } //diverLoad(); }
		//else if (action.getName() == ActionName::TEST_DIVER_DOWN) { if (!m_isTypingName) diverUnload(); }
		// else if (action.getName() == ActionName::TEST_SCORE_UP) { gameScore += 100; }
		// else if (action.getName() == ActionName::TEST_SCORE_DOWN) { gameScore -= 1; }

		// joystick inputs
		else if (action.getName() == ActionName::JOYSTICK_FIRE) { m_player->getComponent<CInput>().shoot = true; }
		else if (action.getName() == ActionName::JOYSTICK_PAUSE) { if (!m_isGameOver) setPaused(!m_isPaused); }
		else if (action.getName() == ActionName::JOYSTICK_QUIT) { m_game->quitLevel(); }
		else if (action.getName() == ActionName::JOYSTICK_MOVE) {
			m_player->getComponent<CInput>().joystickPos = action.getPos();
		}

	}

	// on Key Release
	else if (action.getType() == ActionType::END) {
		if (action.getName() == ActionName::LEFT) { m_player->getComponent<CInput>().left = false; }
		else if (action.getName() == ActionName::RIGHT) { m_player->getComponent<CInput>().right = false; }
		else if (action.getName() == ActionName::UP) { m_player->getComponent<CInput>().up = false; }
		else if (action.getName() == ActionName::DOWN) { m_player->getComponent<CInput>().down = false; }
		else if (action.getName() == ActionName::FIRE) { m_player->getComponent<CInput>().shoot = false; }
		else if (action.getName() == ActionName::JOYSTICK_FIRE) { m_player->getComponent<CInput>().shoot = false; }
	}
}

void Scene_Play::sRender()
{
	m_game->getWindow().setView(m_worldView);

	// draw world
	auto bgColor = sf::Color(100, 100, 255, 255);
	if (m_isPaused)
		bgColor = sf::Color(150, 50, 255, 255);

	m_game->getWindow().clear(bgColor);

	// draw bkg first
	for (auto e : m_entityManager.getEntities(EntityType::BACKGROUND)) {
		if (e->getComponent<CSprite>().has) {
			auto& sprite = e->getComponent<CSprite>().sprite;
			m_game->getWindow().draw(sprite);
		}
	}


	for (auto e : m_entityManager.getEntities()) {

		// draw all entities with Animations textures
		if (e->hasComponent<CAnimation>()) {
			auto& tfm = e->getComponent<CTransform>();
			auto& anim = e->getComponent<CAnimation>().animation;
			anim.getSprite().setPosition(tfm.pos);
			anim.getSprite().setRotation(tfm.rot);
			m_game->getWindow().draw(anim.getSprite());
		}

		// draw all entities with Sprite textures
		if (e->hasComponent<CSprite>() &&
			e->getTag() != EntityType::BACKGROUND &&
			e->getTag() != EntityType::FOREGROUND)
		{
			auto& tfm = e->getComponent<CTransform>();
			auto& sprite = e->getComponent<CSprite>().sprite;
			sprite.setPosition(tfm.pos);
			sprite.setRotation(tfm.rot);
			m_game->getWindow().draw(sprite);
		}
		// draw all entities with Shape
		if (e->hasComponent<CShape>())
		{
			auto& tfm = e->getComponent<CTransform>();
			auto& shape = e->getComponent<CShape>().shape;
			shape.setPosition(tfm.pos);
			shape.setRotation(tfm.rot);
			m_game->getWindow().draw(shape);
		}
	}

	// draw foreground last
	for (auto e : m_entityManager.getEntities(EntityType::FOREGROUND)) {
		if (e->getComponent<CSprite>().has) {
			auto& sprite = e->getComponent<CSprite>().sprite;
			m_game->getWindow().draw(sprite);
		}
	}

	if (m_isPaused) {
		sf::Text paused("PAUSED", m_game->assets().getFont("Magneon"), 128);
		centerOrigin(paused);
		paused.setFillColor(sf::Color::Black);
		paused.setOutlineThickness(2.f);
		paused.setOutlineColor(sf::Color::White);
		auto bounds = getViewBounds();
		paused.setPosition(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
		m_game->getWindow().draw(paused);
	}

	if (m_isGameOver) {
		sf::Text gameOver("Game Over", m_game->assets().getFont("Magneon"), 128);
		centerOrigin(gameOver);
		gameOver.setFillColor(sf::Color::Black);
		gameOver.setOutlineThickness(2.f);
		gameOver.setOutlineColor(sf::Color::White);
		auto bounds = getViewBounds();
		gameOver.setPosition(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
		m_game->getWindow().draw(gameOver);
	}

	if (m_isGameOver && m_isTypingName)
	{
		askPlayerName();
	}

	// draw bounding boxes
	if (m_drawAABB) {
		drawAABB();
	}

	sf::Color innerOxBar = INNER_OXGN_BAR_COLOR;
	static sf::Color lastColor;
	if (m_player->getComponent<COxygen>().isLowOxygen) {

		if (lastColor == sf::Color::White) {
			innerOxBar = sf::Color::Red;
		}
		else {
			innerOxBar = sf::Color::White;
		}
		lastColor = innerOxBar;
	}

	sDrawOxygenBar(innerOxBar);
	sDrawScore();
}

void Scene_Play::drawAABB()
{
	for (auto e : m_entityManager.getEntities()) {

		// draw the world
		if (e->getComponent<CCollision>().has) {

			auto& tfm = e->getComponent<CTransform>();
			auto cr = e->getComponent<CCollision>().radius;

			sf::CircleShape cir(cr);
			cir.setOutlineThickness(2);
			cir.setOutlineColor(sf::Color::Red);
			cir.setFillColor(sf::Color::Transparent);

			cir.setPosition(tfm.pos);
			centerOrigin(cir);

			m_game->getWindow().draw(cir);
		}
	}
}

sf::FloatRect Scene_Play::getViewBounds()
{
	sf::FloatRect bounds;
	bounds.left = m_worldView.getCenter().x - m_worldView.getSize().x / 2.f;
	bounds.top = m_worldView.getCenter().y - m_worldView.getSize().y / 2.f;
	bounds.width = m_worldView.getSize().x;
	bounds.height = m_worldView.getSize().y;
	return bounds;
}

void Scene_Play::registerActions()
{
	registerAction(sf::Keyboard::W, ActionName::UP);
	registerAction(sf::Keyboard::Up, ActionName::UP);

	registerAction(sf::Keyboard::S, ActionName::DOWN);
	registerAction(sf::Keyboard::Down, ActionName::DOWN);

	registerAction(sf::Keyboard::A, ActionName::LEFT);
	registerAction(sf::Keyboard::Left, ActionName::LEFT);

	registerAction(sf::Keyboard::D, ActionName::RIGHT);
	registerAction(sf::Keyboard::Right, ActionName::RIGHT);

	registerAction(sf::Keyboard::Space, ActionName::FIRE);
	registerAction(sf::Keyboard::LControl, ActionName::FIRE);

	registerAction(sf::Keyboard::Escape, ActionName::PAUSE);
	registerAction(sf::Keyboard::P, ActionName::PAUSE);

	registerAction(sf::Keyboard::Q, ActionName::QUIT);


	//registerAction(sf::Keyboard::T, ActionName::TOGGLE_TEXTURE);
	registerAction(sf::Keyboard::C, ActionName::TOGGLE_COLLISION);
	//registerAction(sf::Keyboard::G, ActionName::TOGGLE_GRID);

	//testing
	//registerAction(sf::Keyboard::I, ActionName::TEST_DIVER_UP);
	//registerAction(sf::Keyboard::O, ActionName::TEST_DIVER_DOWN);
	//registerAction(sf::Keyboard::K, ActionName::TEST_SCORE_UP);
	//registerAction(sf::Keyboard::L, ActionName::TEST_SCORE_DOWN);

}

void Scene_Play::spawnPlayer()
{
	m_player = m_entityManager.addEntity(EntityType::PLAYER);
	m_player->addComponent<CTransform>(
		m_spawnPosition,
		sf::Vector2f(0.f, 0.f),
		0, 0);

	m_player->addComponent<CAnimation>(m_game->assets().getAnimation(m_game->settings().playerSub + "L"));
	auto playerWidth = m_player->getComponent<CAnimation>().animation.getSprite().getLocalBounds().width;
	m_player->addComponent<CCollision>(playerWidth / 2.f * 0.65f);	// 65% of player texture width
	m_player->addComponent<CInput>();
	m_player->addComponent<COxygen>().oxygenLvl = 1.f;
	m_player->addComponent<CState>(State::SPAWN);
	m_player->addComponent<CDivers>();
}

void Scene_Play::spawnDivers()
{
	std::uniform_int_distribution spawnTime(1, 1000);
	std::uniform_int_distribution direction(0, 1);
	std::uniform_int_distribution texture(1, 2);

	auto doSpawn = spawnTime(rng) % 201 == 0;
	if (doSpawn) {
		auto lane = laneFreeToSpawn(EntityType::DIVER);
		if (lane >= 0) {
			auto headingLeft = direction(rng) == 0;
			auto xPos = headingLeft ? m_worldBounds.width + 100.f : -100.f;
			auto xSpeed = headingLeft ? -m_diverSpeed : m_diverSpeed;
			auto yPos = MIN_Y_POSITION + lane * virtualLaneHeight;

			auto vel = sf::Vector2f(xSpeed, 0.f);
			auto pos = sf::Vector2f(xPos, yPos);
			auto rot = 0.f;

			std::stringstream baseTextureName;
			baseTextureName << "Diver" << texture(rng);
			auto baseSpriteName = baseTextureName.str();
			if (headingLeft) baseTextureName << 'L'; else baseTextureName << 'R';

			auto textureName = baseTextureName.str();

			auto diver = m_entityManager.addEntity(EntityType::DIVER);
			diver->addComponent<CTransform>(pos, vel, rot);
			diver->addComponent<CAnimation>(m_game->assets().getAnimation(textureName));
			diver->addComponent<CCollision>(50);
			diver->getComponent<CTransform>().currentLane = lane;
			diver->getComponent<CTransform>().originalVel = vel;
			diver->getComponent<CTransform>().headingLeft = headingLeft;
			diver->getComponent<CAnimation>().baseAnimName = baseSpriteName;
		}
	}
}

void Scene_Play::spawnEnemySubs()
{
	std::uniform_int_distribution spawnTime(1, 1000);
	std::uniform_int_distribution direction(0, 1);
	std::uniform_int_distribution typeBullet(1, 3);

	// changing how many enemies are going to spawn as the games becomes harder
	size_t min{ 1 }, max{ 1 };
	if (m_gameLevel >= 3 && m_gameLevel < 6) { min += 1;  max += 1; }
	if (m_gameLevel >= 6 && m_gameLevel < 10) { min += 2; max += 3; }
	if (m_gameLevel >= 10 && m_gameLevel < 15) { min += 2;	max += 4; }
	if (m_gameLevel >= 15) { min += 3;	max += 5; }
	std::uniform_int_distribution qttyToSpawn(min, max);

	auto doSpawn = spawnTime(rng) % 133 == 0;
	if (doSpawn) {
		auto quantityToSpawn = qttyToSpawn(rng);
		int quantitySpawned = 0;
		auto lane = laneFreeToSpawn(EntityType::ENEMY_SUB);
		if (lane >= 0) {
			auto headingLeft = direction(rng) == 0;
			auto xPos = headingLeft ? m_worldBounds.width + 100.f : -100.f;
			auto xSpeed = headingLeft ? -m_enemySubSpeed : m_enemySubSpeed;

			// adjusting speed according to gameLevel
			xSpeed *= 1 + ((m_gameLevel - 1) / 10.f);
			auto yPos = MIN_Y_POSITION + lane * virtualLaneHeight;

			auto vel = sf::Vector2f(xSpeed, 0.f);
			auto pos = sf::Vector2f(xPos, yPos);
			auto rot = 0.f;

			const auto enabledSubs = m_game->settings().getEnabledEnemySubs();
			std::uniform_int_distribution<size_t> typeSubIdx(0, enabledSubs.size() - 1);
			std::string subModel = enabledSubs.at(typeSubIdx(rng));
			std::string textureName = subModel + (headingLeft ? "L" : "R");

			auto newLane = lane + quantitySpawned;
			while (quantityToSpawn > quantitySpawned) {
				if (isLaneFree(EntityType::ENEMY_SUB, newLane) && (newLane <= virtualLaneCount)) {
					auto nmeSub = m_entityManager.addEntity(EntityType::ENEMY_SUB);
					yPos = MIN_Y_POSITION + newLane * virtualLaneHeight;
					pos = sf::Vector2f(xPos, yPos);
					nmeSub->addComponent<CTransform>(pos, vel, headingLeft);
					nmeSub->addComponent<CAnimation>(m_game->assets().getAnimation(textureName));
					nmeSub->addComponent<CCollision>(50);
					nmeSub->addComponent<CGun>(true);
					nmeSub->getComponent<CGun>().baseBulletType = typeBullet(rng);
					if (subModel == "Sub03") {
						nmeSub->getComponent<CGun>().bulletBaseName = "EnemySingleBullet";
						nmeSub->getComponent<CGun>().fireOffsetX = 88.f;
					}
					nmeSub->getComponent<CTransform>().currentLane = newLane;
					quantitySpawned++;
				}
				// if the adjacent lane is occupied, interrupt the group spawning
				else {
					quantitySpawned = quantityToSpawn;
				}
				newLane = lane + quantitySpawned;
			}
		}
	}
}

void Scene_Play::spawnSharks()
{
	std::uniform_int_distribution spawnTime(1, 1000);
	std::uniform_int_distribution direction(0, 1);
	std::uniform_int_distribution typeShark(1, 4);


	// changing how many enemies are going to spawn as the games becomes harder
	size_t min{ 1 }, max{ 1 };
	if (m_gameLevel >= 3 && m_gameLevel < 6) { min += 1;  max += 1; }
	if (m_gameLevel >= 6 && m_gameLevel < 10) { min += 2; max += 3; }
	if (m_gameLevel >= 10 && m_gameLevel < 15) { min += 2;	max += 4; }
	if (m_gameLevel >= 15) { min += 3;	max += 5; }
	std::uniform_int_distribution qttyToSpawn(min, max);

	auto doSpawn = spawnTime(rng) % 133 == 0;
	if (doSpawn) {

		auto quantityToSpawn = qttyToSpawn(rng);
		int quantitySpawned = 0;

		auto lane = laneFreeToSpawn(EntityType::ENEMY_SUB);
		if (lane >= 0) {
			auto headingLeft = direction(rng) == 0;
			auto xPos = headingLeft ? m_worldBounds.width + 100.f : -100.f;
			auto xSpeed = headingLeft ? -m_sharkSpeed : m_sharkSpeed;

			// adjusting speed according to gameLevel
			xSpeed *= 1 + ((m_gameLevel - 1) / 10.f);
			auto yPos = MIN_Y_POSITION + lane * virtualLaneHeight;

			int chosenType = typeShark(rng);
			std::string textureName;
			sf::Vector2f vel;

			if (chosenType == 4) {
				// Pink fish swims in a straight horizontal line in both directions
				textureName = headingLeft ? "fishL" : "fish";
				vel = sf::Vector2f(xSpeed, 0.f);
			}
			else {
				textureName = "Shark" + std::to_string(chosenType) + (headingLeft ? "L" : "R");
				vel = sf::Vector2f(xSpeed, xSpeed / 2.f);
			}
			auto pos = sf::Vector2f(xPos, yPos);
			auto rot = 0.f;

			auto newLane = lane + quantitySpawned;
			while (quantityToSpawn > quantitySpawned) {
				// putting new entity in adjacent lanes (if not occupied)

				if (isLaneFree(EntityType::SHARK, newLane) && (newLane <= virtualLaneCount)) {
					auto newShark = m_entityManager.addEntity(EntityType::SHARK);
					yPos = MIN_Y_POSITION + newLane * virtualLaneHeight;
					pos = sf::Vector2f(xPos, yPos);
					newShark->addComponent<CTransform>(pos, vel, headingLeft);
					newShark->addComponent<CAnimation>(m_game->assets().getAnimation(textureName));
					newShark->addComponent<CCollision>(40);
					newShark->getComponent<CTransform>().currentLane = newLane;
					quantitySpawned++;
				}
				// if the adjacent lane is occupied, interrupt the group spawning
				else {
					quantitySpawned = quantityToSpawn;
				}
				newLane = lane + quantitySpawned;
			}
		}
	}
}

void Scene_Play::sGunUpdate(sf::Time dt)
{
	for (auto ntt : m_entityManager.getEntities(EntityType::ENEMY_SUB)) {
		if (ntt->isActive()) {
			auto& gun = ntt->getComponent<CGun>();

			gun.countdown -= dt;
			gun.isFiring = isNttInsideBounds(ntt) && subCanShoot(ntt);

			if (gun.isFiring && gun.countdown < sf::Time::Zero) {
				gun.isFiring = false;
				gun.countdown = sf::seconds(10.f) / (1.f + gun.fireRate);

				createBullet(ntt);
			}
		}
	}

}

void Scene_Play::loadInitialTextures()
{
	auto e = m_entityManager.addEntity(EntityType::BACKGROUND);

	auto& backgroundImage
		= e->addComponent<CSprite>(m_game->assets().getTexture("Sea")).sprite;

	backgroundImage.setOrigin(0.f, 0.f);

	m_worldBounds.width = backgroundImage.getLocalBounds().width;
	m_worldBounds.height = backgroundImage.getLocalBounds().height;


	auto waves = m_entityManager.addEntity(EntityType::FOREGROUND);
	auto& wavesSprite
		= waves->addComponent<CSprite>(m_game->assets().getTexture("Waves")).sprite;
	wavesSprite.setOrigin(0.f, 0.f);


	// loading player dead textures matching selected submarine
	const std::string& subBase = m_game->settings().playerSub;
	deadSubTxtreMap[0] = m_game->assets().getTexture(subBase + "La");
	deadSubTxtreMap[1] = m_game->assets().getTexture(subBase + "Lb");
	deadSubTxtreMap[2] = m_game->assets().getTexture(subBase + "Lc");
	deadSubTxtreMap[3] = m_game->assets().getTexture(subBase + "Ra");
	deadSubTxtreMap[4] = m_game->assets().getTexture(subBase + "Rb");
	deadSubTxtreMap[5] = m_game->assets().getTexture(subBase + "Rc");

}

// helper function. Just to visualize the virtual lanes. It shouldn't be called in the final version
void Scene_Play::drawVirtualLanes()
{
	for (size_t i = 1; i <= virtualLaneCount; i++) {
		auto newEntity = m_entityManager.addEntity(EntityType::NPC);

		newEntity->addComponent<CShape>(50);
		newEntity->addComponent<CTransform>(
			sf::Vector2f(200.f, MIN_Y_POSITION + virtualLaneHeight * i),
			sf::Vector2f(0.f, 0.f),
			0, 0);

	}
}

bool Scene_Play::isNttInsideBounds(NttPtr ntt)
{
	if (ntt->hasComponent<CTransform>()
		&& (ntt->hasComponent<CSprite>() || ntt->hasComponent<CAnimation>())) {

		auto nttTfm = ntt->getComponent<CTransform>();
		auto nttHalfWidth = ntt->hasComponent<CSprite>()
			? ntt->getComponent<CSprite>().sprite.getLocalBounds().width / 2.f
			: ntt->getComponent<CAnimation>().animation.getSprite().getLocalBounds().width / 2.f;

		auto nttLeftBound = nttTfm.pos.x - nttHalfWidth;
		auto nttRightBound = nttTfm.pos.x + nttHalfWidth;

		return (nttLeftBound > 0.f && nttRightBound < m_worldBounds.width);
	}
	return false;
}

void Scene_Play::sPassTextEnteredEvent(sf::Event event)
{
	static std::string inputText;

	if (m_isGameOver && m_isTypingName && m_isHighScore) {
		inputText = "";
		m_isHighScore = false;
	}
	if (m_isGameOver && m_isTypingName) {
		if (event.type == sf::Event::TextEntered) {
			if (event.text.unicode == 8 && !inputText.empty()) { // Backspace key
				inputText.pop_back();
			}
			else if (event.text.unicode < 128 && event.text.unicode != 13) { // 13 = Enter key
				if (inputText.size() < 20)
					inputText += static_cast<char>(event.text.unicode);
			}
			else if (event.text.unicode < 128 && event.text.unicode == 13) { // 13 = Enter key
				m_isTypingName = false;
				m_highScoreList.addHighScore(inputText, gameScore);
				m_highScoreList.saveToFile();
			}
		}
		// removing non characters
		m_playerName = m_highScoreList.clean_string(inputText);
	}
}


