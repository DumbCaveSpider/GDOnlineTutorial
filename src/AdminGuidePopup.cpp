#include "AdminGuidePopup.hpp"
#include "CustomGuidePopup.hpp"
#include "GuideCell.hpp"
#include "UserCell.hpp"
#include "LogCell.hpp"
#include "AdminUserGuidePopup.hpp"
#include "CreateGuidePopup.hpp"
#include <dankmeme.argon/argon.hpp>
#include <cue/Colors.hpp>
#include <cue/ListBorder.hpp>

using namespace geode::prelude;

static constexpr CCSize LIST_SIZE = {350.f, 190.f};

AdminGuidePopup* AdminGuidePopup::create() {
    auto ret = new AdminGuidePopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool AdminGuidePopup::init() {
    if (!Popup::init(420.f, 285.f, "GJ_square02.png")) return false;
    this->setTitle("Admin: Manage Guides");

    addSideArt(m_buttonMenu, SideArt::All, SideArtStyle::PopupGold, false);

    m_list = cue::ListNode::create(LIST_SIZE, cue::Brown, cue::ListBorderStyle::CommentsBlue);
    m_mainLayer->addChildAtPosition(m_list, Anchor::Center, {0.f, -25.f}, false);

    auto scrollBar = Scrollbar::create(m_list->getScrollLayer());
    m_mainLayer->addChildAtPosition(scrollBar, Anchor::Right, {-30.f, -25.f}, false);

    // tabs, sitting on top of the list
    m_tabMenu = CCMenu::create();
    m_tabMenu->setContentSize({LIST_SIZE.width, 25.f});
    m_tabMenu->setLayout(RowLayout::create()->setGap(10.f));
    m_publicTabBtn = Button::createWithNode(CCNode::create(), [this](auto) { this->setTab(Tab::Public); });
    m_pendingTabBtn = Button::createWithNode(CCNode::create(), [this](auto) { this->setTab(Tab::Pending); });
    m_tabMenu->addChild(m_publicTabBtn);
    m_reportsTabBtn = Button::createWithNode(CCNode::create(), [this](auto) { this->setTab(Tab::Reports); });
    m_tabMenu->addChild(m_pendingTabBtn);
    m_usersTabBtn = Button::createWithNode(CCNode::create(), [this](auto) { this->setTab(Tab::Users); });
    m_tabMenu->addChild(m_reportsTabBtn);
    m_tabMenu->addChild(m_usersTabBtn);
    m_logsTabBtn = Button::createWithNode(CCNode::create(), [this](auto) { this->setTab(Tab::Logs); });
    m_tabMenu->addChild(m_logsTabBtn);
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

    // sort applies to Public and Pending; search to Public, Pending (titles) and Users (usernames)
    m_sortBtn = Button::createWithNode(EditorButtonSprite::createWithSpriteFrameName("GJ_sortIcon_001.png", 1.f, EditorBaseColor::Gray), [this](auto) {
        auto popup = SortGuidePopup::create(m_sort, [self = Ref(this)](GuideSort sort) {
            self->m_sort = sort;
            self->fetchPage(0);
        });
        if (popup) popup->show();
    });
    m_sortBtn->setScale(0.7f);
    m_buttonMenu->addChildAtPosition(m_sortBtn, Anchor::TopLeft, {19.f, -60.f}, false);

    m_searchBtn = Button::createWithNode(EditorButtonSprite::createWithSpriteFrameName("GJ_searchIcon_001.png", 1.f, EditorBaseColor::Gray), [this](auto) {
        bool users = m_tab == Tab::Users;
        auto popup = users
            ? SetTextPopup::create(m_userSearch, "Username", 32, "Search Users", "Apply", true, 60.f, false, 0, 0)
            : SetTextPopup::create(m_search, "Guide name", 64, "Search Guides", "Apply", true, 60.f, false, 0, 0);
        popup->m_delegate = this;
        popup->show();
    });
    m_searchBtn->setScale(0.7f);
    m_buttonMenu->addChildAtPosition(m_searchBtn, Anchor::TopLeft, {19.f, -90.f}, false);

    this->updateTabButtons();
    this->fetchPage(0);
    return true;
}

void AdminGuidePopup::updateTabButtons() {
    auto make = [](char const* text, bool selected) {
        auto spr = ButtonSprite::create(text, "bigFont.fnt", selected ? "GJ_button_02.png" : "GJ_button_04.png", .6f);
        return spr;
    };
    m_publicTabBtn->setDisplayNode(make("Public", m_tab == Tab::Public));
    m_pendingTabBtn->setDisplayNode(make("Pending", m_tab == Tab::Pending));
    m_reportsTabBtn->setDisplayNode(make("Reports", m_tab == Tab::Reports));
    m_usersTabBtn->setDisplayNode(make("Users", m_tab == Tab::Users));
    m_logsTabBtn->setDisplayNode(make("Logs", m_tab == Tab::Logs));
    m_tabMenu->updateLayout();
    bool filterable = m_tab == Tab::Public || m_tab == Tab::Pending;
    if (m_sortBtn) m_sortBtn->setVisible(filterable);
    if (m_searchBtn) m_searchBtn->setVisible(filterable || m_tab == Tab::Users);
}

void AdminGuidePopup::setTab(Tab tab) {
    if (m_tab == tab) return;
    m_tab = tab;
    m_listener.cancel();
    this->updateTabButtons();
    this->fetchPage(0);
}

void AdminGuidePopup::withToken(std::function<void()> then) {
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

void AdminGuidePopup::fetchPage(size_t page) {
    m_page = page;
    m_prevBtn->setVisible(false);
    m_nextBtn->setVisible(false);
    m_spinner->setVisible(true);
    m_statusLabel->setVisible(false);

    if (m_tab == Tab::Users) {
        auto req = web::WebRequest();
        req.param("page", page);
        if (!m_userSearch.empty()) req.param("search", m_userSearch);
        m_listener.spawn(req.get(api::baseUrl() + "/getUsers"), [this](web::WebResponse res) { this->onUsersLoaded(res); });
        return;
    }
    if (m_tab == Tab::Public) {
        auto req = web::WebRequest();
        this->addListParams(req, page);
        m_listener.spawn(req.get(api::baseUrl() + "/getGuides"), [this](web::WebResponse res) { this->onLoaded(res); });
        return;
    }
    if (m_tab == Tab::Logs) {
        this->withToken([this, page] {
            auto req = web::WebRequest();
            req.header("Authorization", "Bearer " + m_token);
            req.param("page", page);
            m_listener.spawn(req.get(api::baseUrl() + "/getLogs"), [this](web::WebResponse res) { this->onLogsLoaded(res); });
        });
        return;
    }
    // pending and reports lists are admin-only on the server, so they need the token
    bool reports = m_tab == Tab::Reports;
    this->withToken([this, page, reports] {
        auto req = web::WebRequest();
        req.header("Authorization", "Bearer " + m_token);
        if (reports) req.param("page", page);
        else this->addListParams(req, page);
        m_listener.spawn(req.get(fmt::format("{}/{}", api::baseUrl(), reports ? "getReports" : "getPendingGuides")), [this, reports](web::WebResponse res) {
            if (reports) this->onReportsLoaded(res);
            else this->onLoaded(res);
        });
    });
}

void AdminGuidePopup::addListParams(web::WebRequest& req, size_t page) {
    req.param("page", page);
    req.param("sort", std::string(guideSortQuery(m_sort)));
    if (!m_search.empty()) req.param("search", m_search);
}

void AdminGuidePopup::setTextPopupClosed(SetTextPopup* popup, std::string text) {
    if (popup->m_cancelled) return;  // only Apply searches
    auto search = std::string(utils::string::trim(text));
    auto& current = m_tab == Tab::Users ? m_userSearch : m_search;
    if (search == current) return;
    current = std::move(search);
    this->fetchPage(0);
}

void AdminGuidePopup::showError(std::string const& message) {
    m_spinner->setVisible(false);
    m_guides.clear();
    m_reports.clear();
    m_users.clear();
    m_logs.clear();
    m_statusLabel->setString(message.c_str());
    m_statusLabel->setVisible(true);
    this->rebuildList();
}

void AdminGuidePopup::onLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);
    if (res.code() == 401) {
        m_token.clear();
        argon::clearToken();
    }
    auto result = api::parseGuideList(res);
    if (!result) return this->showError(fmt::format("Failed to load:\n{}", result.unwrapErr()));

    auto page = std::move(result).unwrap();
    m_totalPages = static_cast<size_t>(page.totalPages);
    if (page.guides.empty() && m_page > 0 && m_page >= m_totalPages) {
        return this->fetchPage(m_totalPages - 1);
    }
    m_guides = std::move(page.guides);
    this->rebuildList();
}

void AdminGuidePopup::onReportsLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);
    if (res.code() == 401) {
        m_token.clear();
        argon::clearToken();
    }
    auto result = api::parseReportList(res);
    if (!result) return this->showError(fmt::format("Failed to load:\n{}", result.unwrapErr()));

    auto page = std::move(result).unwrap();
    m_totalPages = static_cast<size_t>(page.totalPages);
    if (page.reports.empty() && m_page > 0 && m_page >= m_totalPages) {
        return this->fetchPage(m_totalPages - 1);
    }
    m_reports = std::move(page.reports);
    m_guides.clear();
    this->rebuildList();
}

void AdminGuidePopup::onUsersLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);
    auto result = api::parseUserList(res);
    if (!result) return this->showError(fmt::format("Failed to load:\n{}", result.unwrapErr()));

    auto page = std::move(result).unwrap();
    m_totalPages = static_cast<size_t>(page.totalPages);
    if (page.users.empty() && m_page > 0 && m_page >= m_totalPages) {
        return this->fetchPage(m_totalPages - 1);
    }
    m_users = std::move(page.users);
    this->rebuildList();
}

void AdminGuidePopup::onLogsLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);
    if (res.code() == 401) {
        m_token.clear();
        argon::clearToken();
    }
    auto result = api::parseLogList(res);
    if (!result) return this->showError(fmt::format("Failed to load:\n{}", result.unwrapErr()));

    auto page = std::move(result).unwrap();
    m_totalPages = static_cast<size_t>(page.totalPages);
    if (page.logs.empty() && m_page > 0 && m_page >= m_totalPages) {
        return this->fetchPage(m_totalPages - 1);
    }
    m_logs = std::move(page.logs);
    this->rebuildList();
}

void AdminGuidePopup::rebuildList() {
    m_list->clear();

    if (m_tab == Tab::Logs) {
        for (auto const& entry : m_logs) m_list->addCell(LogCell::create(entry));
        m_list->getScrollLayer()->scrollToTop();
        if (m_logs.empty() && !m_statusLabel->isVisible()) {
            m_statusLabel->setString("No logs yet");
            m_statusLabel->setVisible(true);
        }
        m_pageLabel->setString(fmt::format("Page {} / {}", m_page + 1, m_totalPages).c_str());
        m_prevBtn->setVisible(m_page > 0);
        m_nextBtn->setVisible(m_page + 1 < m_totalPages);
        return;
    }

    if (m_tab == Tab::Users) {
        for (auto const& user : m_users) {
            int id = user.accountId;
            auto name = user.username;
            m_list->addCell(UserCell::create(user, [this, id, name] {
                this->withToken([this, id, name] {
                    if (auto popup = AdminUserGuidePopup::create(m_token, id, name)) popup->show();
                });
            }));
        }
        m_list->getScrollLayer()->scrollToTop();
        if (m_users.empty() && !m_statusLabel->isVisible()) {
            m_statusLabel->setString(m_userSearch.empty() ? "No users" : "No users found");
            m_statusLabel->setVisible(true);
        }
        m_pageLabel->setString(fmt::format("Page {} / {}", m_page + 1, m_totalPages).c_str());
        m_prevBtn->setVisible(m_page > 0);
        m_nextBtn->setVisible(m_page + 1 < m_totalPages);
        return;
    }

    if (m_tab == Tab::Reports) {
        for (auto const& report : m_reports) {
            auto const& info = report.guide;
            int id = info.id;
            GuideCellCallbacks callbacks;
            callbacks.onView = [this, id] {
                if (auto popup = CustomGuidePopup::create(id, m_token)) popup->show();
            };
            callbacks.onDismiss = [this, report] { this->dismissReport(report); };
            callbacks.onDelete = [this, info] {
                this->moderate(info, "Delete", "DELETE", "deleteGuide", "Guide deleted");
            };
            auto cell = GuideCell::create(
                GuideCellState::Report,
                api::createEmoteSprite(info.emote),
                fmt::format("#{} {}", info.id, info.title),
                info.description,
                info.username,
                info.accountId,
                std::move(callbacks),
                -1.f,
                GuideCellReport{report.reporterUsername, report.reporterId, report.reason});
            m_list->addCell(cell);
        }
        m_list->getScrollLayer()->scrollToTop();
        if (m_reports.empty() && !m_statusLabel->isVisible()) {
            m_statusLabel->setString("No reports");
            m_statusLabel->setVisible(true);
        }
        m_pageLabel->setString(fmt::format("Page {} / {}", m_page + 1, m_totalPages).c_str());
        m_prevBtn->setVisible(m_page > 0);
        m_nextBtn->setVisible(m_page + 1 < m_totalPages);
        return;
    }

    bool pending = m_tab == Tab::Pending;
    for (auto const& info : m_guides) {
        int id = info.id;
        GuideCellCallbacks callbacks;
        callbacks.onView = [this, id, pending] {
            if (auto popup = CustomGuidePopup::create(id, pending ? m_token : "")) popup->show();
        };
        if (pending) {
            callbacks.onApprove = [this, info] {
                this->moderate(info, "Approve", "POST", "approveGuide", "Guide approved");
            };
            callbacks.onReject = [this, info] {
                this->moderate(info, "Reject", "POST", "rejectGuide", "Guide rejected");
            };
        } else {
            callbacks.onEdit = [this, id] { this->openEditor(id); };
            callbacks.onDelete = [this, info] {
                this->moderate(info, "Delete", "DELETE", "deleteGuide", "Guide deleted");
            };
        }

        auto cell = GuideCell::create(
            pending ? GuideCellState::Pending : GuideCellState::Admin,
            api::createEmoteSprite(info.emote),
            fmt::format("#{} {}", info.id, info.title),
            info.description,
            info.username,
            info.accountId,
            std::move(callbacks));
        m_list->addCell(cell);
    }
    m_list->getScrollLayer()->scrollToTop();

    if (m_guides.empty() && !m_statusLabel->isVisible()) {
        m_statusLabel->setString(pending ? "No pending guides" : "No guides");
        m_statusLabel->setVisible(true);
    }
    m_pageLabel->setString(fmt::format("Page {} / {}", m_page + 1, m_totalPages).c_str());
    m_prevBtn->setVisible(m_page > 0);
    m_nextBtn->setVisible(m_page + 1 < m_totalPages);
}

void AdminGuidePopup::moderate(api::GuideInfo const& info, std::string verb, std::string method, std::string endpoint, std::string doneMessage) {
    int id = info.id;
    auto color = verb == "Approve" ? "cg" : "cr";
    createQuickPopup(
        fmt::format("{} Guide", verb).c_str(),
        fmt::format("<{}>{}</c> <cy>{}</c> by <cg>{}</c>?", color, verb, info.title, info.username),
        "Cancel",
        verb.c_str(),
        [this, id, method, endpoint, doneMessage](auto, bool confirmed) {
            if (!confirmed) return;
            this->sendAction(method, fmt::format("{}/{}?id={}", api::baseUrl(), endpoint, id), doneMessage);
        });
}

void AdminGuidePopup::dismissReport(api::GuideReport const& report) {
    int id = report.id;
    createQuickPopup(
        "Dismiss Report",
        fmt::format("Dismiss the report on <cy>{}</c> by <cg>{}</c>?\nThe guide stays public.", report.guide.title, report.reporterUsername),
        "Cancel",
        "Dismiss",
        [this, id](auto, bool confirmed) {
            if (!confirmed) return;
            this->sendAction("DELETE", fmt::format("{}/dismissReport?id={}", api::baseUrl(), id), "Report dismissed");
        });
}

void AdminGuidePopup::sendAction(std::string method, std::string url, std::string doneMessage) {
    this->withToken([this, method, url, doneMessage] {
        auto req = web::WebRequest();
        req.header("Authorization", "Bearer " + m_token);
        auto process = ProcessPopup::create("Sending request...");
        process->show();
        m_actionTask.spawn(req.send(method, url), [this, doneMessage, process = Ref(process)](web::WebResponse res) {
            if (res.ok()) {
                process->setSuccess(doneMessage);
                this->fetchPage(m_page);
                return;
            }
            if (res.code() == 401) {
                m_token.clear();
                argon::clearToken();
            }
            process->setFailure(fmt::format("Action failed:\n{}", api::errorMessage(res)));
        });
    });
}

void AdminGuidePopup::openEditor(int id) {
    this->withToken([this, id] {
        auto req = web::WebRequest();
        req.header("Authorization", "Bearer " + m_token);
        auto url = fmt::format("{}/getGuide?id={}", api::baseUrl(), id);
        auto process = ProcessPopup::create("Loading guide...");
        process->show();
        m_actionTask.spawn(req.get(url), [this, process = Ref(process)](web::WebResponse res) {
            auto result = api::parseGuide(res);
            if (!result) return process->setFailure(fmt::format("Failed to load guide:\n{}", result.unwrapErr()));
            process->setSuccess("Loaded!");
            if (process->getParent()) static_cast<Popup*>(process.data())->onClose(nullptr);
            auto guide = std::move(result).unwrap();
            if (auto popup = CreateGuidePopup::createEdit(m_token, guide, [self = Ref(this)] { self->fetchPage(self->m_page); })) {
                popup->show();
            }
        });
    });
}
