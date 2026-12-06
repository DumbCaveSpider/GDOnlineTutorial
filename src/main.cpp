#include <Geode/Geode.hpp>
#include <Geode/modify/OptionsLayer.hpp>
#include "ImprovedTutorialPopup.hpp"
using namespace geode::prelude;

class $modify(HookOptionsLayer, OptionsLayer) {
    void customSetup() {
        OptionsLayer::customSetup();

        auto help = typeinfo_cast<CCMenuItemSpriteExtra*>(m_mainLayer->getChildByIDRecursive("how-to-play-button"));
        if (!help) return;
        auto label = findFirstChildRecursive<CCLabelBMFont>(help, [](CCLabelBMFont*) { return true; });
        if (!label) return;

        label->setString("Online Tutorial");
        label->limitLabelWidth(200.f, .65f, .5f);
    }
    void onHelp(CCObject* sender) {
        ImprovedTutorialPopup::create()->show();
    }
};