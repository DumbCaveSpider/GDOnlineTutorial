#include <Geode/Geode.hpp>
#include "TutorialCell.hpp"
#include "Api.hpp"
#include "GuideRating.hpp"

using namespace geode::prelude;

TutorialCell* TutorialCell::create(TutorialCellState state, CCSprite* icon, std::string title, std::string description, std::string username, int accountId, TutorialCellCallbacks callbacks, float rating) {
    auto ret = new TutorialCell();
    if (ret && ret->init(state, icon, std::move(title), std::move(description), std::move(username), accountId, std::move(callbacks), rating)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool TutorialCell::init(TutorialCellState state, CCSprite* icon, std::string title, std::string description, std::string username, int accountId, TutorialCellCallbacks callbacks, float rating) {
    if (!CCLayer::init()) return false;
    this->setContentSize({350.f, 90.f});

    // icon: always present, falls back to the default emote
    auto lazy = typeinfo_cast<LazySprite*>(icon);
    if (!icon || (lazy && !lazy->isLoaded())) icon = api::createEmoteSprite(api::DEFAULT_EMOTE);
    bool hasIcon = icon != nullptr;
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
    label->setLimitLabelWidth(hasIcon ? 200.f : 240.f, 0.75f, 0.1f);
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

    // action buttons, stacked top to bottom
    auto btnMenu = CCMenu::create();
    btnMenu->setContentSize({60.f, 80.f});
    btnMenu->setLayout(ColumnLayout::create()
        ->setGap(4.f)
        ->setAxisReverse(true)  // first added = top
        ->setAxisAlignment(AxisAlignment::Center));

    auto makeBtn = [btnMenu](char const* text, char const* bg, std::function<void()> cb) {
        auto btn = Button::createWithNode(ButtonSprite::create(text, 50.f, true, "bigFont.fnt", bg, 0.f, .6f), [cb](auto) {
            if (cb) cb();
        });
        btnMenu->addChild(btn);
    };

    switch (state) {
        case TutorialCellState::Public:
            makeBtn("View", "GJ_button_01.png", callbacks.onView);
            break;
        case TutorialCellState::Admin:
            makeBtn("Delete", "GJ_button_06.png", callbacks.onDelete);
            makeBtn("Edit", "GJ_button_01.png", callbacks.onEdit);
            break;
        case TutorialCellState::Pending:
            makeBtn("Approve", "GJ_button_02.png", callbacks.onApprove);
            makeBtn("Reject", "GJ_button_06.png", callbacks.onReject);
            makeBtn("View", "GJ_button_01.png", callbacks.onView);
            break;
    }
    btnMenu->updateLayout();

    // star rating, public cells only; a negative rating means "unrated / don't show"
    if (state == TutorialCellState::Public && rating >= 0.f) {
        auto stars = GuideRating::create(rating, 0, false);
        stars->setScale(0.6f);
        stars->setAnchorPoint({1.f, 0.5f});
        this->addChildAtPosition(stars, Anchor::TopRight, {-8.f, -12.f}, false);
    }
    this->addChildAtPosition(btnMenu, Anchor::Right, {-40.f, 0.f}, false);

    return true;
}