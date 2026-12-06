#include "CustomTutorialPopup.hpp"
#include "CreateTutorialPopup.hpp"
#include "RatingGuidePopup.hpp"
#include <dankmeme.argon/argon.hpp>

using namespace geode::prelude;

CustomTutorialPopup* CustomTutorialPopup::create(int tutorialId, std::string token) {
    auto ret = new CustomTutorialPopup();
    if (ret && ret->init(tutorialId, std::move(token))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

CustomTutorialPopup* CustomTutorialPopup::createPreview(std::string title, std::vector<api::TutorialPage> pages) {
    auto ret = new CustomTutorialPopup();
    if (ret && ret->initPreview(std::move(title), std::move(pages))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool CustomTutorialPopup::init(int tutorialId, std::string token) {
    if (!this->setupUI()) return false;
    m_tutorialId = tutorialId;

    auto url = fmt::format("{}/getTutorial?id={}", api::baseUrl(), tutorialId);
    auto req = web::WebRequest();
    if (!token.empty()) req.header("Authorization", "Bearer " + token);
    m_listener.spawn(req.get(url), [this](web::WebResponse res) {
        this->onLoaded(res);
    });

    return true;
}

bool CustomTutorialPopup::initPreview(std::string title, std::vector<api::TutorialPage> pages) {
    if (!this->setupUI()) return false;
    m_spinner->setVisible(false);
    this->showTutorial(title.empty() ? "Untitled Tutorial" : title, std::move(pages));
    return true;
}

bool CustomTutorialPopup::setupUI() {
    if (!Popup::init(420.f, 260.f)) return false;

    this->setTitle("");
    m_title->setFont("bigFont.fnt");

    m_spinner = LoadingSpinner::create(40.f);
    m_mainLayer->addChildAtPosition(m_spinner, Anchor::Center, CCPointZero, false);

    m_statusLabel = Label::create("", "goldFont.fnt");
    m_statusLabel->setScale(0.5f);
    m_statusLabel->setVisible(false);
    m_statusLabel->setZOrder(1);
    m_mainLayer->addChildAtPosition(m_statusLabel, Anchor::Center, CCPointZero, false);

    // page navigation
    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    m_prevBtn = Button::createWithNode(prevSpr, [this](auto) { this->onPrev(nullptr); });
    m_buttonMenu->addChildAtPosition(m_prevBtn, Anchor::Left, {-20.f, 0.f}, false);

    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    m_nextBtn = Button::createWithNode(nextSpr, [this](auto) { this->onNext(nullptr); });
    m_buttonMenu->addChildAtPosition(m_nextBtn, Anchor::Right, {20.f, 0.f}, false);

    m_pageLabel = Label::create("", "goldFont.fnt");
    m_pageLabel->setScale(0.5f);
    m_mainLayer->addChildAtPosition(m_pageLabel, Anchor::Bottom, {0.f, 15.f}, false);

    m_prevBtn->setVisible(false);
    m_nextBtn->setVisible(false);

    // edit, only shown to the tutorial's owner once it has loaded
    auto editBtn = Button::createWithSpriteFrameName("GJ_viewLevelsBtn_001.png", [this](auto) { this->onEdit(); });
    editBtn->setVisible(false);
    m_buttonMenu->addChildAtPosition(editBtn, Anchor::BottomRight, CCPointZero, false);
    m_editBtn = editBtn;

    return true;
}

void CustomTutorialPopup::onLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);
    m_title->setFont("bigFont.fnt");

    auto result = api::parseTutorial(res);
    if (!result) {
        m_statusLabel->setString(fmt::format("Failed to load tutorial:\n{}", result.unwrapErr()).c_str());
        m_statusLabel->setVisible(true);
        return;
    }

    auto tutorial = std::move(result).unwrap();
    m_tutorial = tutorial;
    int myAccountId = GJAccountManager::sharedState()->m_accountID;
    m_editBtn->setVisible(myAccountId > 0 && myAccountId == tutorial.info.accountId);
    this->showAuthor(tutorial.info.username, tutorial.info.accountId);
    this->showRating(tutorial.info);
    this->showTutorial(tutorial.info.title, std::move(tutorial.pages));
}

void CustomTutorialPopup::showAuthor(std::string const& username, int accountId) {
    if (username.empty()) return;
    auto authorBtn = Button::createWithLabel(fmt::format("By {}", username), "goldFont.fnt", [accountId](auto) {
        if (accountId > 0) ProfilePage::create(accountId, false)->show();
    });
    authorBtn->setScale(0.5f);
    m_mainLayer->addChildAtPosition(authorBtn, Anchor::Top, {0.f, -38.f}, false);
}

void CustomTutorialPopup::showRating(api::TutorialInfo const& info) {
    m_rating = GuideRating::create(info.rating, info.ratingCount);
    m_rating->setScale(0.8f);

    // tap the stars to rate the guide
    auto btn = Button::createWithNode(m_rating, [this, id = info.id, title = info.title](auto) {
        auto popup = RatingGuidePopup::create(id, title, [self = Ref(this)](int stars) {
            if (!self->m_tutorial) return;
            auto& info = self->m_tutorial->info;
            info.rating = (info.rating * info.ratingCount + stars) / (info.ratingCount + 1);
            info.ratingCount++;
            self->m_rating->setRating(info.rating, info.ratingCount);
        });
        if (popup) popup->show();
    });
    if (RatingGuidePopup::hasRated(m_tutorialId)) btn->setEnabled(false);
    btn->setAnchorPoint({0.f, 0.f});
    m_buttonMenu->addChildAtPosition(btn, Anchor::BottomLeft, {10.f, 8.f}, false);
}

void CustomTutorialPopup::showTutorial(std::string const& title, std::vector<api::TutorialPage> pages) {
    this->setTitle(title);
    m_title->setFont("bigFont.fnt");
    m_pages = std::move(pages);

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
    m_content = MDTextArea::create(m_pages[index].content, {370.f, 180.f});
    m_mainLayer->addChildAtPosition(m_content, Anchor::Center, {0.f, -10.f}, false);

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

void CustomTutorialPopup::onEdit() {
    if (!m_tutorial) return;
    m_editBtn->setEnabled(false);
    m_authTask.spawn(argon::startAuth(), [this](Result<std::string> res) {
        m_editBtn->setEnabled(true);
        if (res.isErr()) {
            FLAlertLayer::create("Error", fmt::format("Argon authentication failed:\n{}", res.unwrapErr()), "OK")->show();
            return;
        }
        // owner edits go back to pending review
        auto popup = CreateTutorialPopup::createEdit(std::move(res).unwrap(), *m_tutorial, [self = Ref(this)] {
            self->onClose(nullptr);
        }, true);
        if (popup) popup->show();
    });
}
