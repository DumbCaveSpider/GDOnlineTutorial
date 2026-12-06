#include "CustomTutorialPopup.hpp"

using namespace geode::prelude;

CustomTutorialPopup* CustomTutorialPopup::create(int tutorialId) {
    auto ret = new CustomTutorialPopup();
    if (ret && ret->init(tutorialId)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool CustomTutorialPopup::init(int tutorialId) {
    if (!Popup::init(420.f, 260.f)) return false;
    m_tutorialId = tutorialId;

    this->setTitle("Loading...");

    m_spinner = LoadingSpinner::create(40.f);
    m_mainLayer->addChildAtPosition(m_spinner, Anchor::Center, CCPointZero, false);

    m_statusLabel = Label::create("", "bigFont.fnt");
    m_statusLabel->setScale(0.5f);
    m_statusLabel->setVisible(false);
    m_mainLayer->addChildAtPosition(m_statusLabel, Anchor::Center, CCPointZero, false);

    // page navigation
    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    m_prevBtn = Button::createWithNode(prevSpr, [this](auto) { this->onPrev(nullptr); });
    m_buttonMenu->addChildAtPosition(m_prevBtn, Anchor::Left, {-5.f, 0.f}, false);

    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    m_nextBtn = Button::createWithNode(nextSpr, [this](auto) { this->onNext(nullptr); });
    m_buttonMenu->addChildAtPosition(m_nextBtn, Anchor::Right, {5.f, 0.f}, false);

    m_pageLabel = Label::create("", "goldFont.fnt");
    m_pageLabel->setScale(0.5f);
    m_mainLayer->addChildAtPosition(m_pageLabel, Anchor::Bottom, {0.f, 12.f}, false);

    m_prevBtn->setVisible(false);
    m_nextBtn->setVisible(false);

    auto url = fmt::format("{}/getTutorial?id={}", api::baseUrl(), tutorialId);
    m_listener.spawn(web::WebRequest().get(url), [this](web::WebResponse res) {
        this->onLoaded(res);
    });

    return true;
}

void CustomTutorialPopup::onLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);

    auto result = api::parseTutorial(res);
    if (!result) {
        this->setTitle("Error");
        m_statusLabel->setString(fmt::format("Failed to load tutorial:\n{}", result.unwrapErr()).c_str());
        m_statusLabel->setVisible(true);
        return;
    }

    auto tutorial = std::move(result).unwrap();
    this->setTitle(tutorial.info.title);
    m_pages = std::move(tutorial.pages);

    if (m_pages.empty()) {
        m_statusLabel->setString("This tutorial has no pages.");
        m_statusLabel->setVisible(true);
        return;
    }
    this->showPage(0);
}

void CustomTutorialPopup::showPage(size_t index) {
    if (index >= m_pages.size()) return;
    m_page = index;

    if (m_content) m_content->removeFromParent();
    m_content = MDTextArea::create(m_pages[index].content, {370.f, 190.f});
    m_mainLayer->addChildAtPosition(m_content, Anchor::Center, {0.f, -5.f}, false);

    m_pageLabel->setString(fmt::format("Page {} / {}", index + 1, m_pages.size()).c_str());
    m_prevBtn->setVisible(index > 0);
    m_nextBtn->setVisible(index + 1 < m_pages.size());
}

void CustomTutorialPopup::onPrev(CCObject*) {
    if (m_page > 0) this->showPage(m_page - 1);
}

void CustomTutorialPopup::onNext(CCObject*) {
    this->showPage(m_page + 1);
}
