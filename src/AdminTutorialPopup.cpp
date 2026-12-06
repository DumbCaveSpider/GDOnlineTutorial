#include "AdminTutorialPopup.hpp"
#include "CustomTutorialPopup.hpp"
#include "TutorialCell.hpp"
#include <dankmeme.argon/argon.hpp>
#include <cue/Colors.hpp>
#include <cue/ListBorder.hpp>

using namespace geode::prelude;

static constexpr CCSize LIST_SIZE = {350.f, 190.f};

AdminTutorialPopup* AdminTutorialPopup::create() {
    auto ret = new AdminTutorialPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool AdminTutorialPopup::init() {
    if (!Popup::init(420.f, 260.f, "GJ_square02.png")) return false;
    this->setTitle("Admin: Manage Tutorials");

    addSideArt(m_mainLayer, SideArt::All, SideArtStyle::PopupGold, false);

    m_list = cue::ListNode::create(LIST_SIZE, cue::Brown, cue::ListBorderStyle::CommentsBlue);
    m_mainLayer->addChildAtPosition(m_list, Anchor::Center, {0.f, -5.f}, false);

    m_spinner = LoadingSpinner::create(40.f);
    m_mainLayer->addChildAtPosition(m_spinner, Anchor::Center, {0.f, -5.f}, false);

    m_statusLabel = Label::create("", "goldFont.fnt");
    m_statusLabel->setScale(0.5f);
    m_statusLabel->setVisible(false);
    m_mainLayer->addChildAtPosition(m_statusLabel, Anchor::Center, {0.f, -5.f}, false);

    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    m_prevBtn = Button::createWithNode(prevSpr, [this](auto) {
        if (m_page > 0) this->fetchPage(m_page - 1);
    });
    m_buttonMenu->addChildAtPosition(m_prevBtn, Anchor::Left, {-20.f, -5.f}, false);

    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    m_nextBtn = Button::createWithNode(nextSpr, [this](auto) { this->fetchPage(m_page + 1); });
    m_buttonMenu->addChildAtPosition(m_nextBtn, Anchor::Right, {20.f, -5.f}, false);

    m_pageLabel = Label::create("", "goldFont.fnt");
    m_pageLabel->setScale(0.45f);
    m_mainLayer->addChildAtPosition(m_pageLabel, Anchor::Bottom, {0.f, 15.f}, false);

    this->fetchPage(0);
    return true;
}

void AdminTutorialPopup::fetchPage(size_t page) {
    m_page = page;
    m_prevBtn->setVisible(false);
    m_nextBtn->setVisible(false);
    m_spinner->setVisible(true);
    m_statusLabel->setVisible(false);
    auto url = fmt::format("{}/getTutorials?page={}", api::baseUrl(), page);
    m_listener.spawn(web::WebRequest().get(url), [this](web::WebResponse res) { this->onLoaded(res); });
}

void AdminTutorialPopup::onLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);
    auto result = api::parseTutorialList(res);
    if (!result) {
        m_tutorials.clear();
        this->rebuildList();
        m_statusLabel->setString(fmt::format("Failed to load:\n{}", result.unwrapErr()).c_str());
        m_statusLabel->setVisible(true);
        return;
    }
    auto page = std::move(result).unwrap();
    m_totalPages = static_cast<size_t>(page.totalPages);
    if (page.tutorials.empty() && m_page > 0 && m_page >= m_totalPages) {
        return this->fetchPage(m_totalPages - 1);
    }
    m_tutorials = std::move(page.tutorials);
    this->rebuildList();
}

void AdminTutorialPopup::rebuildList() {
    m_list->clear();

    for (auto const& info : m_tutorials) {
        int id = info.id;
        auto cell = TutorialCell::create(
            api::createEmoteSprite(info.emote),
            fmt::format("#{} {}", info.id, info.title),
            info.description,
            info.username,
            info.accountId,
            [id]() {
                if (auto popup = CustomTutorialPopup::create(id)) popup->show();
            },
            [this, info]() { this->confirmDelete(info); });
        m_list->addCell(cell);
    }
    m_list->getScrollLayer()->scrollToTop();

    if (m_tutorials.empty() && !m_statusLabel->isVisible()) {
        m_statusLabel->setString("No tutorials");
        m_statusLabel->setVisible(true);
    }
    m_pageLabel->setString(fmt::format("Page {} / {}", m_page + 1, m_totalPages).c_str());
    m_prevBtn->setVisible(m_page > 0);
    m_nextBtn->setVisible(m_page + 1 < m_totalPages);
}

void AdminTutorialPopup::confirmDelete(api::TutorialInfo const& info) {
    int id = info.id;
    createQuickPopup(
        "Delete Tutorial",
        fmt::format("Delete <cy>{}</c> by <cg>{}</c>? This cannot be undone.", info.title, info.username),
        "Cancel",
        "Delete",
        [this, id](auto, bool confirmed) {
            if (confirmed) this->deleteTutorial(id);
        });
}

void AdminTutorialPopup::deleteTutorial(int id) {
    m_authTask.spawn(argon::startAuth(), [this, id](Result<std::string> res) {
        if (res.isErr()) {
            FLAlertLayer::create("Error", fmt::format("Argon authentication failed:\n{}", res.unwrapErr()), "OK")->show();
            return;
        }
        auto req = web::WebRequest();
        req.header("Authorization", "Bearer " + res.unwrap());
        auto url = fmt::format("{}/deleteTutorial?id={}", api::baseUrl(), id);
        m_deleteTask.spawn(req.send("DELETE", url), [this](web::WebResponse res) {
            if (res.ok()) {
                Notification::create("Tutorial deleted", NotificationIcon::Success)->show();
                this->fetchPage(m_page);
                return;
            }
            if (res.code() == 401) argon::clearToken();
            std::string msg = fmt::format("HTTP {}", res.code());
            if (auto json = res.json(); json && (*json)["error"].isString()) msg = (*json)["error"].asString().unwrap();
            FLAlertLayer::create("Delete Failed", msg, "OK")->show();
        });
    });
}
