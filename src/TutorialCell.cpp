#include <Geode/Geode.hpp>
#include "TutorialCell.hpp"

using namespace geode::prelude;

TutorialCell* TutorialCell::create(CCSprite* icon, std::string title, std::string description, std::function<void()> viewCallback) {
    auto ret = new TutorialCell();
    if (ret && ret->init(icon, title, description, viewCallback)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool TutorialCell::init(CCSprite* icon, std::string title, std::string description, std::function<void()> viewCallback) {
    if (!CCLayer::init()) return false;
    this->setContentSize({350.f, 90.f});

    // icon
    auto lazy = typeinfo_cast<LazySprite*>(icon);
    bool hasIcon = icon && (!lazy || lazy->isLoaded());
    if (hasIcon) {
        // 25x25 box; icon is scaled to fit inside it, keeping aspect ratio
        auto iconBox = CCNode::create();
        iconBox->setContentSize({25.f, 25.f});
        iconBox->setAnchorPoint({0.f, 0.5f});

        auto iconSize = icon->getContentSize();
        float maxDim = std::max(iconSize.width, iconSize.height);
        if (maxDim > 0.f) icon->setScale(25.f / maxDim);
        iconBox->addChildAtPosition(icon, Anchor::Center, CCPointZero, false);

        this->addChildAtPosition(iconBox, Anchor::TopLeft, {10.f, -15.f}, false);
    }

    // title
    auto label = Label::createRich(title, "bigFont.fnt");
    label->setAnchorPoint({0.f, 0.5f});
    label->setLimitLabelWidth(250.f, 0.75f, 0.3f);
    this->addChildAtPosition(label, Anchor::TopLeft, {hasIcon ? 45.f : 10.f, -15.f}, false);

    // description
    auto desc = Label::createRich(description, "chatFont.fnt");
    desc->setAnchorPoint({0.f, 1.f});
    desc->setFitBox({250.f, 55.f}, .75f);
    this->addChildAtPosition(desc, Anchor::Left, {10.f, 15.f}, false);

    //description shadow
    auto descShadow = Label::createRich(description, "chatFont.fnt");
    descShadow->setAnchorPoint({0.f, 1.f});
    descShadow->setFitBox({250.f, 55.f}, .75f);
    descShadow->setColor({0, 0, 0});
    descShadow->setOpacity(100);
    descShadow->setZOrder(-1);
    this->addChildAtPosition(descShadow, Anchor::Left, {11.f, 14.f}, false);

    // button callback
    auto viewBtn = Button::createWithNode(ButtonSprite::create("View", "goldFont.fnt", "GJ_button_01.png", .6f), [=](auto) {
        if (viewCallback) viewCallback();
    });
    this->addChildAtPosition(viewBtn, Anchor::BottomRight, {-35.f, 20.f}, false);

    return true;
}