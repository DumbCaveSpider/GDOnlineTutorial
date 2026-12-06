#include "RatingGuidePopup.hpp"
#include "Api.hpp"
#include <dankmeme.argon/argon.hpp>

static std::string ratedKey(int id) { return fmt::format("rated-{}", id); }

bool RatingGuidePopup::hasRated(int guideId) {
    return Mod::get()->getSavedValue<bool>(ratedKey(guideId), false);
}

RatingGuidePopup* RatingGuidePopup::create(int guideId, std::string const& title, std::function<void(int)> onRated) {
    auto ret = new RatingGuidePopup();
    if (ret && ret->init(guideId, title, std::move(onRated))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool RatingGuidePopup::init(int guideId, std::string const& title, std::function<void(int)> onRated) {
    if (!Popup::init(300.f, 160.f)) return false;
    m_guideId = guideId;
    m_onRated = std::move(onRated);
    m_submitted = hasRated(guideId);

    this->setTitle(title.empty() ? "Rate Guide" : title);
    m_title->setFont("bigFont.fnt");
    m_title->setLimitLabelWidth(260.f, 0.7f, 0.1f);

    addSideArt(m_mainLayer, SideArt::All, SideArtStyle::PopupGold, false);

    auto starMenu = CCMenu::create();
    starMenu->setContentSize({250.f, 40.f});
    starMenu->setLayout(RowLayout::create()->setGap(6.f)->setAxisAlignment(AxisAlignment::Center));
    for (int i = 1; i <= 5; i++) {
        auto btn = Button::createWithSpriteFrameName("GJ_starsIcon_gray_001.png", [this, i](auto) { this->selectStars(i); });
        btn->setScale(1.4f);
        btn->setEnabled(!m_submitted);
        starMenu->addChild(btn);
        m_starBtns.push_back(btn);
    }
    starMenu->updateLayout();
    m_mainLayer->addChildAtPosition(starMenu, Anchor::Center, {0.f, 5.f}, false);

    m_submitBtn = Button::createWithNode(
        ButtonSprite::create(m_submitted ? "Already Submitted" : "Submit", "goldFont.fnt", m_submitted ? "GJ_button_04.png" : "GJ_button_01.png", .8f),
        [this](auto) { this->onSubmit(); });
    m_buttonMenu->addChildAtPosition(m_submitBtn, Anchor::Bottom, {0.f, 25.f}, false);
    m_submitBtn->setEnabled(false);
    if (!m_submitted) m_submitBtn->setOpacity(150);

    return true;
}

void RatingGuidePopup::selectStars(int count) {
    if (m_submitted) return;
    m_selected = count;
    for (int i = 0; i < 5; i++) {
        auto spr = static_cast<CCSprite*>(m_starBtns[i]->getDisplayNode());
        auto frame = CCSpriteFrameCache::get()->spriteFrameByName(
            i < count ? "GJ_starsIcon_001.png" : "GJ_starsIcon_gray_001.png");
        if (spr && frame) spr->setDisplayFrame(frame);
    }
    m_submitBtn->setEnabled(true);
    m_submitBtn->setOpacity(255);
}

void RatingGuidePopup::onSubmit() {
    if (m_submitted || m_selected < 1 || m_process) return;

    auto process = ProcessPopup::create("Submitting rating...");
    process->setCloseCallback([this](ProcessPopup* process, ProcessPopup::State state) {
        if (state == ProcessPopup::State::Ongoing) {
            m_authTask.cancel();
            m_submitTask.cancel();
        }
        m_process = nullptr;
        process->removeFromParent();
    });
    process->show();
    m_process = process;

    m_authTask.spawn(argon::startAuth(), [this](Result<std::string> res) {
        if (res.isErr()) return this->finishSubmit(false, fmt::format("Argon authentication failed:\n{}", res.unwrapErr()));

        auto req = web::WebRequest();
        req.header("Authorization", "Bearer " + res.unwrap());
        req.bodyJSON(matjson::makeObject({{"id", m_guideId}, {"rating", m_selected}}));
        m_submitTask.spawn(req.post(api::baseUrl() + "/rateGuide"), [this](web::WebResponse res) {
            if (!res.ok()) {
                auto err = res.json().andThen([](auto j) { return j["error"].asString(); }).unwrapOr(fmt::format("HTTP {}", res.code()));
                return this->finishSubmit(false, err);
            }
            this->finishSubmit(true);
        });
    });
}

void RatingGuidePopup::finishSubmit(bool ok, std::string const& error) {
    if (!ok) {
        if (m_process) m_process->setFailure(error);
        return;
    }

    m_submitted = true;
    Mod::get()->setSavedValue(ratedKey(m_guideId), true);
    for (auto btn : m_starBtns) btn->setEnabled(false);
    m_submitBtn->setEnabled(false);
    //if (auto spr = typeinfo_cast<ButtonSprite*>(m_submitBtn->getDisplayNode())) spr->setString("Rated");

    if (m_process) {
        auto p = m_process;
        m_process = nullptr;
        p->resetCloseCallback();
        p->setSuccess("Rating submitted!");
        //p->removeFromParent();
    }
    this->onClose(nullptr);
    if (m_onRated) m_onRated(m_selected);
}
