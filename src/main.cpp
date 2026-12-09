#include <Geode/Geode.hpp>
#include <Geode/modify/OptionsLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include "ImprovedGuidePopup.hpp"
using namespace geode::prelude;

class $modify(HookOptionsLayer, OptionsLayer) {
    void customSetup() {
        OptionsLayer::customSetup();

        auto help = typeinfo_cast<CCMenuItemSpriteExtra*>(m_mainLayer->getChildByIDRecursive("how-to-play-button"));
        if (!help) return;
        auto label = findFirstChildRecursive<CCLabelBMFont>(help, [](CCLabelBMFont*) { return true; });
        if (!label) return;

        label->setString("Online Guide");
        label->setScale(0.8f);
    }
    void onHelp(CCObject* sender) {
        ImprovedGuidePopup::create()->show();
    }
};

class $modify(HookEditLevelLayer, EditLevelLayer) {
    bool init(GJGameLevel* level) {
        if (!EditLevelLayer::init(level)) return false;

        auto folderMenu = typeinfo_cast<CCMenu*>(this->getChildByIDRecursive("folder-menu"));
        if (!folderMenu) return true;
        auto guideBtn = Button::createWithSpriteFrameName("btn_guide.png"_spr, [this](auto) {
            ImprovedGuidePopup::create()->show();
        });
        folderMenu->addChild(guideBtn);
        folderMenu->updateLayout();
        return true;
    }
};

class $modify(HookLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        auto otherMenu = typeinfo_cast<CCMenu*>(this->getChildByIDRecursive("other-menu"));
        if (!otherMenu) return true;
        auto favoriteBtn = typeinfo_cast<CCMenuItemSpriteExtra*>(otherMenu->getChildByIDRecursive("favorite-button"));
        if (!favoriteBtn) return true;
        auto guideBtn = Button::createWithSpriteFrameName("btn_guide.png"_spr, [this](auto) {
            ImprovedGuidePopup::create()->show();
        });
        otherMenu->addChild(guideBtn);
        guideBtn->setID("online-guide-button");
        guideBtn->setPosition(favoriteBtn->getPosition() + CCPoint(0.f, 40.f));

        return true;
    }
};