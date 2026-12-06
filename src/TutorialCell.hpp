#pragma once
#include <Geode/Geode.hpp>

using namespace geode::prelude;

class TutorialCell : public CCLayer {
public:
    static TutorialCell* create(CCSprite* icon, std::string title, std::string description, std::string username = "", int accountId = 0, std::function<void()> viewCallback = nullptr, std::function<void()> deleteCallback = nullptr);

private:
    bool init(CCSprite* icon, std::string title, std::string description, std::string username = "", int accountId = 0, std::function<void()> viewCallback = nullptr, std::function<void()> deleteCallback = nullptr);
};