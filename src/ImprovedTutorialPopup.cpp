#include "ImprovedTutorialPopup.hpp"
#include "TutorialCell.hpp"
#include <cue/Colors.hpp>
#include <cue/ListBorder.hpp>
#include <cue/ListNode.hpp>

using namespace geode::prelude;

ImprovedTutorialPopup* ImprovedTutorialPopup::create() {
    auto ret = new ImprovedTutorialPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool ImprovedTutorialPopup::init() {
    if (!Popup::init(420.f, 260.f, "GJ_square02.png")) return false;

    this->setTitle("Online Tutorial");

    CCSize listSize = {350.f, 200.f};
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    m_list = cue::ListNode::create(listSize, cue::Brown, cue::ListBorderStyle::CommentsBlue);
    m_mainLayer->addChildAtPosition(m_list, Anchor::Center, {0.f, -10.f}, false);

    auto scrollBar = Scrollbar::create(m_list->getScrollLayer());
    m_mainLayer->addChildAtPosition(scrollBar, Anchor::Right, {-30.f, -10.f}, false);

    auto infoBtn = InfoAlertButton::create(
        "Online Tutorial Info",
        "You can find user-created tutorials for Geometry Dash here! You can find guides, tutorials and many more!",
        0.9f);
    m_buttonMenu->addChildAtPosition(infoBtn, Anchor::TopRight, {-20.f, -20.f}, false);

    // add tutorial
    auto addBtn = Button::createWithSpriteFrameName("GJ_plusBtn_001.png", [=](auto) {
        //todo: add user adding tutorial popup with preview and such cuz im nice
    });
    m_buttonMenu->addChildAtPosition(addBtn, Anchor::BottomRight, CCPointZero, false);

    // vanilla tutorial cell
    auto cell = TutorialCell::create(CCSprite::createWithSpriteFrameName("particle_213_001.png"), "How To Play", "Original tutorial by RobTop Games. Teaches the outdated basics of the game.", [=]() {
        TutorialLayer::create()->show();
    });
    m_list->addCell(cell);

    // test cell
    for (int i = 0; i < 10; i++) {
        auto cell = TutorialCell::create(CCSprite::createWithSpriteFrameName("geode.loader/pin.png"), "tutorial title", "goog goog goog gog gog gog gog gog gog gog gog gog gog gog gog gog gog gog gog gog gog gog gog goog goog goog gog gog gog gog gog gog gog gog gog gog gog gog goog goog goog goog goog goog goog goog goog goog gog gog gog gog gog gog gog gog gog gog gog gog gog gog gog gog gog gog gog gog goog goog goog gog gog gog gog gog gog gog gog gog gog gog gog goog goog goog goog goog goog goog");
        auto listCell = m_list->addCell(cell);
    }

    return true;
}