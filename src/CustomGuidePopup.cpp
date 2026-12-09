#include "CustomGuidePopup.hpp"
#include "CreateGuidePopup.hpp"
#include "RatingGuidePopup.hpp"
#include "ReportGuidePopup.hpp"
#include <dankmeme.argon/argon.hpp>

using namespace geode::prelude;

CustomGuidePopup* CustomGuidePopup::create(int guideId, std::string token) {
    auto ret = new CustomGuidePopup();
    if (ret && ret->init(guideId, std::move(token))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

CustomGuidePopup* CustomGuidePopup::createPreview(std::string title, std::vector<api::GuidePage> pages) {
    auto ret = new CustomGuidePopup();
    if (ret && ret->initPreview(std::move(title), std::move(pages))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool CustomGuidePopup::init(int guideId, std::string token) {
    if (!this->setupUI()) return false;
    m_guideId = guideId;

    auto url = fmt::format("{}/getGuide?id={}", api::baseUrl(), guideId);
    auto req = web::WebRequest();
    if (!token.empty()) req.header("Authorization", "Bearer " + token);
    m_listener.spawn(req.get(url), [this](web::WebResponse res) {
        this->onLoaded(res);
    });

    return true;
}

bool CustomGuidePopup::initPreview(std::string title, std::vector<api::GuidePage> pages) {
    if (!this->setupUI()) return false;
    m_spinner->setVisible(false);
    this->showGuide(title.empty() ? "Untitled Guide" : title, std::move(pages));
    return true;
}

bool CustomGuidePopup::setupUI() {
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

    auto editBtn = Button::createWithSpriteFrameName("GJ_viewLevelsBtn_001.png", [this](auto) { this->onEdit(); });
    editBtn->setVisible(false);
    m_buttonMenu->addChildAtPosition(editBtn, Anchor::BottomRight, CCPointZero, false);
    m_editBtn = editBtn;

    m_reportBtn = Button::createWithSpriteFrameName("GJ_reportBtn_001.png", [this](auto) {
        if (auto popup = ReportGuidePopup::create(m_guideId, m_guide ? m_guide->info.title : "")) popup->show();
    });
    m_reportBtn->setVisible(false);
    m_buttonMenu->addChildAtPosition(m_reportBtn, Anchor::BottomRight, CCPointZero, false);

    auto offSaved = EditorButtonSprite::createWithSpriteFrameName("gj_heartOff_001.png", 1.f, EditorBaseColor::Gray);
    auto onSaved = EditorButtonSprite::createWithSpriteFrameName("gj_heartOn_001.png", 1.f, EditorBaseColor::Cyan);
    m_savedToggler = Toggler::create(offSaved, onSaved, [this](Toggler*, bool on) {
        if (!m_guide) return;
        api::setGuideSaved(m_guide->info, on);
        Notification::create(on ? "Guide saved" : "Guide removed from saved", NotificationIcon::Success)->show();
    });
    m_savedToggler->setScale(0.7f);
    m_savedToggler->setVisible(false);  // shown once a real guide loads (not in preview)
    m_buttonMenu->addChildAtPosition(m_savedToggler, Anchor::TopLeft, {17.f, -60.f}, false);

    return true;
}

void CustomGuidePopup::onLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);
    m_title->setFont("bigFont.fnt");

    auto result = api::parseGuide(res);
    if (!result) {
        m_statusLabel->setString(fmt::format("Failed to load guide:\n{}", result.unwrapErr()).c_str());
        m_statusLabel->setVisible(true);
        return;
    }

    auto guide = std::move(result).unwrap();
    m_guide = guide;
    int myAccountId = GJAccountManager::sharedState()->m_accountID;
    bool isOwner = myAccountId > 0 && myAccountId == guide.info.accountId;
    m_editBtn->setVisible(isOwner);
    m_reportBtn->setVisible(!isOwner && guide.info.status == 1);
    bool saved = api::isGuideSaved(guide.info.id);
    if (saved) api::setGuideSaved(guide.info, true);  // refresh cached title/rating
    m_savedToggler->setToggled(saved);
    m_savedToggler->setVisible(true);
    this->showAuthor(guide.info.username, guide.info.accountId);
    this->showRating(guide.info);
    this->showGuide(guide.info.title, std::move(guide.pages));
}

void CustomGuidePopup::showAuthor(std::string const& username, int accountId) {
    if (username.empty()) return;
    auto authorBtn = Button::createWithLabel(fmt::format("By {}", username), "goldFont.fnt", [accountId](auto) {
        if (accountId > 0) ProfilePage::create(accountId, false)->show();
    });
    authorBtn->setScale(0.5f);
    m_mainLayer->addChildAtPosition(authorBtn, Anchor::Top, {0.f, -38.f}, false);
}

void CustomGuidePopup::showRating(api::GuideInfo const& info) {
    m_rating = GuideRating::create(info.rating, info.ratingCount);
    m_rating->setScale(0.8f);

    // tap the stars to rate the guide
    auto btn = Button::createWithNode(m_rating, [this, id = info.id, title = info.title](auto) {
        auto popup = RatingGuidePopup::create(id, title, [self = Ref(this)](int stars) {
            if (!self->m_guide) return;
            auto& info = self->m_guide->info;
            info.rating = (info.rating * info.ratingCount + stars) / (info.ratingCount + 1);
            info.ratingCount++;
            self->m_rating->setRating(info.rating, info.ratingCount);
        });
        if (popup) popup->show();
    });
    if (RatingGuidePopup::hasRated(m_guideId)) btn->setEnabled(false);
    btn->setAnchorPoint({0.f, 0.f});
    m_buttonMenu->addChildAtPosition(btn, Anchor::BottomLeft, {10.f, 8.f}, false);
}

void CustomGuidePopup::showGuide(std::string const& title, std::vector<api::GuidePage> pages) {
    this->setTitle(title);
    m_title->setFont("bigFont.fnt");
    m_pages = std::move(pages);

    if (m_pages.empty()) {
        m_statusLabel->setString("This guide has no pages.");
        m_statusLabel->setVisible(true);
        return;
    }
    this->showPage(0);
}

void CustomGuidePopup::showPage(size_t index) {
    if (index >= m_pages.size()) return;
    m_page = index;

    if (m_content) m_content->removeFromParent();
    m_content = MDTextArea::create(m_pages[index].content, {360.f, 180.f});
    m_mainLayer->addChildAtPosition(m_content, Anchor::Center, {0.f, -10.f}, false);

    m_pageLabel->setString(fmt::format("Page {} / {}", index + 1, m_pages.size()).c_str());
    m_prevBtn->setVisible(index > 0);
    m_nextBtn->setVisible(index + 1 < m_pages.size());
}

void CustomGuidePopup::onPrev(CCObject*) {
    if (m_page > 0) this->showPage(m_page - 1);
}

void CustomGuidePopup::onNext(CCObject*) {
    this->showPage(m_page + 1);
}

void CustomGuidePopup::onEdit() {
    if (!m_guide) return;
    m_editBtn->setEnabled(false);
    auto process = ProcessPopup::create("Authenticating with <cy>Argon</c>...");
    process->show();
    m_authTask.spawn(argon::startAuth(), [this, process = Ref(process)](Result<std::string> res) {
        m_editBtn->setEnabled(true);
        if (res.isErr()) {
            process->setFailure(fmt::format("Argon authentication failed:\n{}", res.unwrapErr()));
            return;
        }
        process->setSuccess("Authenticated!");
        if (process->getParent()) static_cast<Popup*>(process.data())->onClose(nullptr);
        // owner edits go back to pending review
        auto popup = CreateGuidePopup::createEdit(std::move(res).unwrap(), *m_guide, [self = Ref(this)] { self->onClose(nullptr); }, true);
        if (popup) popup->show();
    });
}
