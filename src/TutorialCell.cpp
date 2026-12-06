#include <Geode/Geode.hpp>
#include "TutorialCell.hpp"

using namespace geode::prelude;

TutorialCell* TutorialCell::create(CCSprite* icon, std::string title, std::string description, std::string username, int accountId, std::function<void()> viewCallback, std::function<void()> deleteCallback) {
    auto ret = new TutorialCell();
    if (ret && ret->init(icon, title, description, username, accountId, viewCallback, deleteCallback)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool TutorialCell::init(CCSprite* icon, std::string title, std::string description, std::string username, int accountId, std::function<void()> viewCallback, std::function<void()> deleteCallback) {
    if (!CCLayer::init()) return false;
    this->setContentSize({350.f, 90.f});

    // icon
    auto lazy = typeinfo_cast<LazySprite*>(icon);
    bool hasIcon = icon && (!lazy || lazy->isLoaded());
    if (hasIcon) {
        auto iconBox = CCNode::create();
        iconBox->setContentSize({25.f, 25.f});
        iconBox->setAnchorPoint({0.f, 0.5f});

        auto iconSize = icon->getContentSize();
        float maxDim = std::max(iconSize.width, iconSize.height);
        if (maxDim > 0.f) icon->setScale(25.f / maxDim);
        iconBox->addChildAtPosition(icon, Anchor::Center, CCPointZero, false);

        this->addChildAtPosition(iconBox, Anchor::TopLeft, {10.f, -20.f}, false);
    }

    // title
    auto label = Label::createRich(title, "bigFont.fnt");
    label->setAnchorPoint({0.f, 0.5f});
    label->setLimitLabelWidth(240.f, 0.75f, 0.1f);
    this->addChildAtPosition(label, Anchor::TopLeft, {hasIcon ? 45.f : 10.f, -15.f}, false);

    // author
    if (!username.empty()) {
        auto authorBtn = Button::createWithLabel(fmt::format("By {}", username), "goldFont.fnt", [accountId](auto) {
            if (accountId > 0) ProfilePage::create(accountId, false)->show();
        });
        authorBtn->setScale(0.5f);
        authorBtn->setAnchorPoint({0.f, 0.5f});
        this->addChildAtPosition(authorBtn, Anchor::TopLeft, {hasIcon ? 45.f : 10.f, -32.f}, false);
    }

    // description
    auto desc = Label::createRich(description, "chatFont.fnt");
    desc->setAnchorPoint({0.f, 1.f});
    desc->setFitBox({250.f, 48.f}, .75f);
    this->addChildAtPosition(desc, Anchor::Left, {10.f, 5.f}, false);

    //description shadow
    auto descShadow = Label::createRich(description, "chatFont.fnt");
    descShadow->setAnchorPoint({0.f, 1.f});
    descShadow->setFitBox({250.f, 48.f}, .75f);
    descShadow->setColor({0, 0, 0});
    descShadow->setOpacity(100);
    descShadow->setZOrder(-1);
    this->addChildAtPosition(descShadow, Anchor::Left, {11.f, 4.f}, false);

    auto viewBtn = Button::createWithNode(ButtonSprite::create("View", 50.f, true, "goldFont.fnt", "GJ_button_01.png", 0.f, .6f), [=](auto) {
        if (viewCallback) viewCallback();
    });
    this->addChildAtPosition(viewBtn, Anchor::BottomRight, {-40.f, 20.f}, false);

    // delete button (admin only), above the view button
    if (deleteCallback) {
        auto deleteBtn = Button::createWithNode(ButtonSprite::create("Delete", 50.f, true, "goldFont.fnt", "GJ_button_06.png", 0.f, .6f), [=](auto) {
            deleteCallback();
        });
        this->addChildAtPosition(deleteBtn, Anchor::BottomRight, {-40.f, 55.f}, false);
    }

    return true;
}