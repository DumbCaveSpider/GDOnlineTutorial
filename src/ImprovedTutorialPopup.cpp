#include "ImprovedTutorialPopup.hpp"
#include "TutorialCell.hpp"
#include "CustomTutorialPopup.hpp"
#include "Api.hpp"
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

    m_spinner = LoadingSpinner::create(30.f);
    m_mainLayer->addChildAtPosition(m_spinner, Anchor::Center, {0.f, -40.f}, false);

    m_statusLabel = Label::create("Failed to load tutorials", "bigFont.fnt");
    m_statusLabel->setScale(0.4f);
    m_statusLabel->setVisible(false);
    m_mainLayer->addChildAtPosition(m_statusLabel, Anchor::Center, {0.f, -40.f}, false);

    this->fetchTutorials();

    return true;
}

void ImprovedTutorialPopup::fetchTutorials() {
    m_spinner->setVisible(true);
    m_statusLabel->setVisible(false);
    m_listener.spawn(web::WebRequest().get(api::baseUrl() + "/getTutorials"), [this](web::WebResponse res) {
        this->onTutorialsLoaded(res);
    });
}

void ImprovedTutorialPopup::onTutorialsLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);

    auto result = api::parseTutorialList(res);
    if (!result) {
        log::error("Failed to load tutorials: {}", result.unwrapErr());
        m_statusLabel->setVisible(true);
        return;
    }

    for (auto const& tutorial : result.unwrap()) {
        auto desc = fmt::format("{}\n<cy>by {}</c>", tutorial.description, tutorial.username);
        int id = tutorial.id;
        auto cell = TutorialCell::create(
            CCSprite::createWithSpriteFrameName("geode.loader/pin.png"),
            tutorial.title,
            desc,
            [id]() {
                if (auto popup = CustomTutorialPopup::create(id)) popup->show();
            });
        m_list->addCell(cell);
    }
}
