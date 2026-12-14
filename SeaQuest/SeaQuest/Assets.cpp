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


#include "Assets.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include "json.h"

void Assets::loadFromFile(const std::string& path)
{
    using json = nlohmann::json;

    std::ifstream confFile(path);
    if (!confFile.is_open()) {
        throw std::runtime_error("Could not open config file: " + path);
    }

    json config = json::parse(confFile);

    if (config.contains("fonts") && config["fonts"].is_object()) {
        for (const auto& [name, fontPath] : config["fonts"].items()) {
            addFont(name, fontPath.get<std::string>());
        }
    }

    if (config.contains("textures") && config["textures"].is_object()) {
        for (const auto& [name, texPath] : config["textures"].items()) {
            addTexture(name, texPath.get<std::string>());
        }
    }

    if (config.contains("spriteSheets") && config["spriteSheets"].is_array()) {
        for (const auto& sheetPath : config["spriteSheets"]) {
            loadSpriteSheet(sheetPath.get<std::string>());
        }
    }

    if (config.contains("animations") && config["animations"].is_object()) {
        for (const auto& [name, animCfg] : config["animations"].items()) {
            std::string texture = animCfg.at("texture").get<std::string>();
            std::string frameSet = animCfg.value("frames", name);
            float speed = animCfg.at("speed").get<float>();
            bool repeat = animCfg.value("repeats", true);

            Animation a(name,
                getTexture(texture),
                m_frameSets.at(frameSet),
                sf::seconds(1.f / speed),
                repeat);

            m_animationMap[name] = a;
        }
    }
}


void Assets::addFont(const std::string& fontName, const std::string& path)
{
    m_fontMap[fontName] = sf::Font();
    if (!m_fontMap[fontName].loadFromFile(path))
    {
        std::cerr << "Could not load Font from file: " << path << std::endl;
        m_fontMap.erase(fontName);
    }
    else
    {
        std::cout << "Loaded font: " << path << std::endl;
    }
}


const sf::Texture& Assets::getTexture(const std::string& textureName) const
{
    return m_textureMap.at(textureName);
}

const sf::Font& Assets::getFont(const std::string& fontName) const
{
    return m_fontMap.at(fontName);
}


void Assets::addTexture(const std::string& textureName, const std::string& path, bool smooth)
{
    m_textureMap[textureName] = sf::Texture();
    if (!m_textureMap[textureName].loadFromFile(path))
    {
        std::cerr << "Could not load texture file: " << path << std::endl;
        m_textureMap.erase(textureName);
    }
    else
    {
        m_textureMap.at(textureName).setSmooth(smooth);
        std::cout << "Loaded texture: " << path << std::endl;
    }
}


void Assets::loadSpriteSheet(const std::string& path)
{
    using json = nlohmann::json;

    std::ifstream f(path);
    if (!f.is_open()) {
        throw std::runtime_error("Could not open sprite sheet JSON: " + path);
    }

    json data = json::parse(f).at("frames");

    for (const auto& i : data) {
        std::string tmp = i.at("filename").get<std::string>();
        std::string::size_type n = tmp.find(" (");
        if (n == std::string::npos)
            n = tmp.find(".png");

        auto ir = sf::IntRect(
            i["frame"]["x"].get<int>(),
            i["frame"]["y"].get<int>(),
            i["frame"]["w"].get<int>(),
            i["frame"]["h"].get<int>());

        m_frameSets[tmp.substr(0, n)].push_back(ir);
    }
}


const Animation& Assets::getAnimation(const std::string& name) const
{
    return m_animationMap.at(name);
}
