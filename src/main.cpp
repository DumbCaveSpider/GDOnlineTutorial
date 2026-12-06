#include <Geode/Geode.hpp>
#include <Geode/modify/OptionsLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include "ImprovedTutorialPopup.hpp"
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
        ImprovedTutorialPopup::create()->show();
    }
};

class $modify(HookEditLevelLayer, EditLevelLayer) {
    bool init(GJGameLevel* level) {
        if (!EditLevelLayer::init(level)) return false;

        auto folderMenu = typeinfo_cast<CCMenu*>(this->getChildByIDRecursive("folder-menu"));
        if (!folderMenu) return true;
        auto guideBtn = Button::createWithSpriteFrameName("sideBtn_quests_001.png", [this](auto) {
            ImprovedTutorialPopup::create()->show();
        });
        folderMenu->addChild(guideBtn);
        folderMenu->updateLayout();
        return true;
    }
};