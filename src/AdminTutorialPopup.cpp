#include "AdminTutorialPopup.hpp"
#include "CustomTutorialPopup.hpp"
#include "TutorialCell.hpp"
#include "CreateTutorialPopup.hpp"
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
    if (!Popup::init(420.f, 285.f, "GJ_square02.png")) return false;
    this->setTitle("Admin: Manage Tutorials");

    addSideArt(m_mainLayer, SideArt::All, SideArtStyle::PopupGold, false);

    m_list = cue::ListNode::create(LIST_SIZE, cue::Brown, cue::ListBorderStyle::CommentsBlue);
    m_mainLayer->addChildAtPosition(m_list, Anchor::Center, {0.f, -25.f}, false);

    // tabs, sitting on top of the list
    m_tabMenu = CCMenu::create();
    m_tabMenu->setContentSize({LIST_SIZE.width, 25.f});
    m_tabMenu->setLayout(RowLayout::create()->setGap(10.f));
    m_publicTabBtn = Button::createWithNode(CCNode::create(), [this](auto) { this->setTab(Tab::Public); });
    m_pendingTabBtn = Button::createWithNode(CCNode::create(), [this](auto) { this->setTab(Tab::Pending); });
    m_tabMenu->addChild(m_publicTabBtn);
    m_tabMenu->addChild(m_pendingTabBtn);
    m_mainLayer->addChildAtPosition(m_tabMenu, Anchor::Top, {0.f, -50.f}, false);

    m_spinner = LoadingSpinner::create(40.f);
    m_mainLayer->addChildAtPosition(m_spinner, Anchor::Center, {0.f, -25.f}, false);

    m_statusLabel = Label::create("", "goldFont.fnt");
    m_statusLabel->setScale(0.5f);
    m_statusLabel->setVisible(false);
    m_mainLayer->addChildAtPosition(m_statusLabel, Anchor::Center, {0.f, -25.f}, false);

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

    this->updateTabButtons();
    this->fetchPage(0);
    return true;
}

void AdminTutorialPopup::updateTabButtons() {
    auto make = [](char const* text, bool selected) {
        auto spr = ButtonSprite::create(text, 70.f, true, "bigFont.fnt", selected ? "GJ_button_02.png" : "GJ_button_04.png", 0.f, .6f);
        return spr;
    };
    m_publicTabBtn->setDisplayNode(make("Public", m_tab == Tab::Public));
    m_pendingTabBtn->setDisplayNode(make("Pending", m_tab == Tab::Pending));
    m_tabMenu->updateLayout();
}

void AdminTutorialPopup::setTab(Tab tab) {
    if (m_tab == tab) return;
    m_tab = tab;
    m_listener.cancel();
    this->updateTabButtons();
    this->fetchPage(0);
}

void AdminTutorialPopup::withToken(std::function<void()> then) {
    if (!m_token.empty()) return then();
    m_authTask.spawn(argon::startAuth(), [this, then = std::move(then)](Result<std::string> res) {
        if (res.isErr()) {
            this->showError(fmt::format("Argon authentication failed:\n{}", res.unwrapErr()));
            return;
        }
        m_token = std::move(res).unwrap();
        then();
    });
}

void AdminTutorialPopup::fetchPage(size_t page) {
    m_page = page;
    m_prevBtn->setVisible(false);
    m_nextBtn->setVisible(false);
    m_spinner->setVisible(true);
    m_statusLabel->setVisible(false);

    if (m_tab == Tab::Public) {
        auto url = fmt::format("{}/getTutorials?page={}", api::baseUrl(), page);
        m_listener.spawn(web::WebRequest().get(url), [this](web::WebResponse res) { this->onLoaded(res); });
        return;
    }
    // pending list is admin-only on the server, so it needs the token
    this->withToken([this, page] {
        auto req = web::WebRequest();
        req.header("Authorization", "Bearer " + m_token);
        auto url = fmt::format("{}/getPendingTutorials?page={}", api::baseUrl(), page);
        m_listener.spawn(req.get(url), [this](web::WebResponse res) { this->onLoaded(res); });
    });
}

void AdminTutorialPopup::showError(std::string const& message) {
    m_spinner->setVisible(false);
    m_tutorials.clear();
    m_statusLabel->setString(message.c_str());
    m_statusLabel->setVisible(true);
    this->rebuildList();
}

void AdminTutorialPopup::onLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);
    if (res.code() == 401) {
        m_token.clear();
        argon::clearToken();
    }
    auto result = api::parseTutorialList(res);
    if (!result) return this->showError(fmt::format("Failed to load:\n{}", result.unwrapErr()));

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

    bool pending = m_tab == Tab::Pending;
    for (auto const& info : m_tutorials) {
        int id = info.id;
        TutorialCellCallbacks callbacks;
        callbacks.onView = [this, id, pending] {
            if (auto popup = CustomTutorialPopup::create(id, pending ? m_token : "")) popup->show();
        };
        if (pending) {
            callbacks.onApprove = [this, info] {
                this->moderate(info, "Approve", "POST", "approveTutorial", "Tutorial approved");
            };
            callbacks.onReject = [this, info] {
                this->moderate(info, "Reject", "POST", "rejectTutorial", "Tutorial rejected");
            };
        } else {
            callbacks.onEdit = [this, id] { this->openEditor(id); };
            callbacks.onDelete = [this, info] {
                this->moderate(info, "Delete", "DELETE", "deleteTutorial", "Tutorial deleted");
            };
        }

        auto cell = TutorialCell::create(
            pending ? TutorialCellState::Pending : TutorialCellState::Admin,
            api::createEmoteSprite(info.emote),
            fmt::format("#{} {}", info.id, info.title),
            info.description,
            info.username,
            info.accountId,
            std::move(callbacks));
        m_list->addCell(cell);
    }
    m_list->getScrollLayer()->scrollToTop();

    if (m_tutorials.empty() && !m_statusLabel->isVisible()) {
        m_statusLabel->setString(pending ? "No pending tutorials" : "No tutorials");
        m_statusLabel->setVisible(true);
    }
    m_pageLabel->setString(fmt::format("Page {} / {}", m_page + 1, m_totalPages).c_str());
    m_prevBtn->setVisible(m_page > 0);
    m_nextBtn->setVisible(m_page + 1 < m_totalPages);
}

void AdminTutorialPopup::moderate(api::TutorialInfo const& info, std::string verb, std::string method, std::string endpoint, std::string doneMessage) {
    int id = info.id;
    auto color = verb == "Approve" ? "cg" : "cr";
    createQuickPopup(
        fmt::format("{} Tutorial", verb).c_str(),
        fmt::format("<{}>{}</c> <cy>{}</c> by <cg>{}</c>?", color, verb, info.title, info.username),
        "Cancel",
        verb.c_str(),
        [this, id, method, endpoint, doneMessage](auto, bool confirmed) {
            if (!confirmed) return;
            this->withToken([this, id, method, endpoint, doneMessage] {
                auto req = web::WebRequest();
                req.header("Authorization", "Bearer " + m_token);
                auto url = fmt::format("{}/{}?id={}", api::baseUrl(), endpoint, id);
                m_actionTask.spawn(req.send(method, url), [this, doneMessage](web::WebResponse res) {
                    if (res.ok()) {
                        Notification::create(doneMessage, NotificationIcon::Success)->show();
                        this->fetchPage(m_page);
                        return;
                    }
                    if (res.code() == 401) {
                        m_token.clear();
                        argon::clearToken();
                    }
                    std::string msg = fmt::format("HTTP {}", res.code());
                    if (auto json = res.json(); json && (*json)["error"].isString()) msg = (*json)["error"].asString().unwrap();
                    FLAlertLayer::create("Action Failed", msg, "OK")->show();
                });
            });
        });
}

void AdminTutorialPopup::openEditor(int id) {
    this->withToken([this, id] {
        auto req = web::WebRequest();
        req.header("Authorization", "Bearer " + m_token);
        auto url = fmt::format("{}/getTutorial?id={}", api::baseUrl(), id);
        m_actionTask.spawn(req.get(url), [this](web::WebResponse res) {
            auto result = api::parseTutorial(res);
            if (!result) {
                FLAlertLayer::create("Error", fmt::format("Failed to load tutorial:\n{}", result.unwrapErr()), "OK")->show();
                return;
            }
            auto tutorial = std::move(result).unwrap();
            if (auto popup = CreateTutorialPopup::createEdit(m_token, tutorial, [self = Ref(this)] { self->fetchPage(self->m_page); })) {
                popup->show();
            }
        });
    });
}
