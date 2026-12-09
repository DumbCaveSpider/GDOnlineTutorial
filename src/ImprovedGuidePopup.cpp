#include "ImprovedGuidePopup.hpp"
#include "Geode/utils/web.hpp"
#include "GuideCell.hpp"
#include "CustomGuidePopup.hpp"
#include "CreateGuidePopup.hpp"
#include "AdminGuidePopup.hpp"
#include "Api.hpp"
#include <cue/Colors.hpp>
#include <cue/ListBorder.hpp>
#include <cue/ListNode.hpp>

using namespace geode::prelude;

static constexpr size_t SAVED_PER_PAGE = 10;
static constexpr auto ARGON_TIMEOUT = asp::Duration::fromSecs(180);

ImprovedGuidePopup* ImprovedGuidePopup::create() {
    auto ret = new ImprovedGuidePopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool ImprovedGuidePopup::init() {
    if (!Popup::init(420.f, 260.f, "GJ_square02.png")) return false;

    this->setTitle("Online Guide");

    CCSize listSize = {350.f, 200.f};
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    m_list = cue::ListNode::create(listSize, cue::Brown, cue::ListBorderStyle::CommentsBlue);
    m_mainLayer->addChildAtPosition(m_list, Anchor::Center, {0.f, -10.f}, false);
    addSideArt(m_buttonMenu, SideArt::All, SideArtStyle::PopupGold, false);

    auto scrollBar = Scrollbar::create(m_list->getScrollLayer());
    m_mainLayer->addChildAtPosition(scrollBar, Anchor::Right, {-30.f, -10.f}, false);

    auto sortBtn = Button::createWithNode(EditorButtonSprite::createWithSpriteFrameName("GJ_sortIcon_001.png", 1.f, EditorBaseColor::Gray), [this](auto) {
        auto popup = SortGuidePopup::create(m_sort, [self = Ref(this)](GuideSort sort) {
            self->m_sort = sort;
            self->m_page = 0;
            self->fetchGuides();
        });
        if (popup) popup->show();
    });
    sortBtn->setScale(0.7f);
    m_buttonMenu->addChildAtPosition(sortBtn, Anchor::TopLeft, {19.f, -60.f}, false);

    auto searchBtn = Button::createWithNode(EditorButtonSprite::createWithSpriteFrameName("GJ_searchIcon_001.png", 1.f, EditorBaseColor::Gray), [this](auto) {
        auto popup = SetTextPopup::create(m_search, "Guide name", 64, "Search Guides", "Apply", true, 60.f, false, 0, 0);
        popup->m_delegate = this;
        popup->show();
    });
    searchBtn->setScale(0.7f);
    m_buttonMenu->addChildAtPosition(searchBtn, Anchor::TopLeft, {19.f, -90.f}, false);

    auto offSaved = EditorButtonSprite::createWithSpriteFrameName("gj_heartOff_001.png", 1.f, EditorBaseColor::Gray);
    auto onSaved = EditorButtonSprite::createWithSpriteFrameName("gj_heartOn_001.png", 1.f, EditorBaseColor::Cyan);
    m_savedToggler = Toggler::create(offSaved, onSaved, [this](Toggler*, bool on) {
        m_showSaved = on;
        if (on && m_showPending) {  // the two lists are exclusive
            m_showPending = false;
            m_pendingToggler->setToggled(false);
        }
        m_page = 0;
        this->fetchGuides();
    });
    m_savedToggler->setScale(0.7f);
    m_buttonMenu->addChildAtPosition(m_savedToggler, Anchor::TopLeft, {19.f, -120.f}, false);

    auto discordBtn = Button::createWithSpriteFrameName("gj_discordIcon_001.png", [](auto) {
        web::openLinkInBrowser("https://discord.gg/gXcppxTNxC");
        Notification::create("Opening Discord server in your browser...", NotificationIcon::Info)->show();
    });
    discordBtn->setScale(0.8f);
    m_buttonMenu->addChildAtPosition(discordBtn, Anchor::BottomLeft, {19.f, 60.f}, false);

    auto kofiBtn = Button::createWithSpriteFrameName("btn_kofi.png"_spr, [](auto) {
        web::openLinkInBrowser("https://ko-fi.com/arcticwoof");
        Notification::create("Opening Ko-fi page in your browser...", NotificationIcon::Info)->show();
    });
    kofiBtn->setScale(0.8f);
    m_buttonMenu->addChildAtPosition(kofiBtn, Anchor::BottomLeft, {19.f, 90.f}, false);

    auto infoBtn = InfoAlertButton::create(
        "Online Guide Info",
        "You can find <cy>user-created guides</c> for <cg>Geometry Dash</c> here!\n"
        "You can <cg>create your own guides</c> by clicking the <cy>+</c> button in the bottom right.\n"
        "You can also <cr>report</c> any issues or <cl>feedback</c> you have about the guides.\n\n"
        "<cc>For rules and tutorial on how to use this mod, Search guides created by ArcticWoof</c>.",
        0.9f);
    m_buttonMenu->addChildAtPosition(infoBtn, Anchor::TopRight, {-20.f, -20.f}, false);
    
    m_pendingToggler = Toggler::create(
        EditorButtonSprite::createWithSpriteFrameName("particle_197_001.png", 1.f, EditorBaseColor::Gray),
        EditorButtonSprite::createWithSpriteFrameName("particle_197_001.png", 1.f, EditorBaseColor::Cyan),
        [this](Toggler*, bool on) { this->setPendingMode(on); });
    m_pendingToggler->setScale(0.8f);
    m_buttonMenu->addChildAtPosition(m_pendingToggler, Anchor::TopRight, {-50.f, -20.f}, false);

    auto adminBtn = Button::createWithNode(EditorButtonSprite::createWithSpriteFrameName("GJ_hammerIcon_001.png", 1.f, EditorBaseColor::Gray), [](auto) {
        if (auto popup = AdminGuidePopup::create()) popup->show();
    });
    adminBtn->setScale(0.8f);
    adminBtn->setVisible(false);  // moderators and up
    m_buttonMenu->addChildAtPosition(adminBtn, Anchor::TopRight, {-80.f, -20.f}, false);
    api::fetchRole(GJAccountManager::sharedState()->m_accountID, [adminBtn = Ref(adminBtn)](int role) {
        adminBtn->setVisible(api::isModRole(role));
    });

    // add guide
    auto addBtn = Button::createWithSpriteFrameName("GJ_plusBtn_001.png", [this](auto) {
        this->startCreateFlow();
    });
    m_buttonMenu->addChildAtPosition(addBtn, Anchor::BottomRight, CCPointZero, false);

    auto refreshBtn = Button::createWithSpriteFrameName("GJ_updateBtn_001.png", [this](auto) {
        this->fetchGuides();
    });
    m_buttonMenu->addChildAtPosition(refreshBtn, Anchor::BottomLeft, CCPointZero, false);

    m_spinner = LoadingSpinner::create(60.f);
    m_list->addChildAtPosition(m_spinner, Anchor::Center, CCPointZero, false);

    m_statusLabel = Label::create("Failed to load guides", "goldFont.fnt");
    m_statusLabel->setScale(0.4f);
    m_statusLabel->setVisible(false);
    m_list->addChildAtPosition(m_statusLabel, Anchor::Center, CCPointZero, false);

    // pagination
    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    m_prevPageBtn = Button::createWithNode(prevSpr, [this](auto) {
        if (m_page > 0) this->showPage(m_page - 1);
    });
    m_buttonMenu->addChildAtPosition(m_prevPageBtn, Anchor::Left, {-20.f, 0}, false);

    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    m_nextPageBtn = Button::createWithNode(nextSpr, [this](auto) {
        this->showPage(m_page + 1);
    });
    m_buttonMenu->addChildAtPosition(m_nextPageBtn, Anchor::Right, {20.f, 0}, false);

    m_pageLabel = Label::create("", "goldFont.fnt");
    m_pageLabel->setScale(0.45f);
    m_mainLayer->addChildAtPosition(m_pageLabel, Anchor::Bottom, {0.f, -10.f}, false);

    this->fetchGuides();

    return true;
}

void ImprovedGuidePopup::setTextPopupClosed(SetTextPopup* popup, std::string text) {
    if (popup->m_cancelled) return;  // only Apply searches
    auto search = std::string(utils::string::trim(text));
    if (search == m_search) return;
    m_search = std::move(search);
    m_page = 0;
    this->fetchGuides();
}

void ImprovedGuidePopup::showPage(size_t page) {
    m_page = page;
    this->fetchGuides();
}

void ImprovedGuidePopup::displayPage() {
    m_list->clear();

    // vanilla guide cell, pinned to the first page
    if (m_page == 0 && !m_showSaved && !m_showPending && !Mod::get()->getSettingValue<bool>("hide-vanilla-guides")) {
        auto cell = GuideCell::create(GuideCellState::Public, CCSprite::createWithSpriteFrameName("particle_213_001.png"), "How To Play", "Original guide/Tutorial by RobTop Games.\nTeaches the very basics of Geometry Dash.", "RobTop", 71, {
                                                                                                                                                                                                                                                   .onView = [] { TutorialLayer::create()->show(); },
                                                                                                                                                                                                                                               });
        m_list->addCell(cell);
    }

    for (auto const& guide : m_guides) {
        int id = guide.id;
        CCSprite* icon = api::createEmoteSprite(guide.emote);
        auto cell = GuideCell::create(
            m_showPending ? GuideCellState::MyPending : GuideCellState::Public,
            icon,
            guide.title,
            guide.description,
            guide.username,
            guide.accountId,
            {.onView = [id, token = m_showPending ? m_token : std::string()] {
                if (auto popup = CustomGuidePopup::create(id, token)) popup->show();
            },
             .onDelete = [this, id, title = guide.title] { this->deletePendingGuide(id, title); }},
            guide.rating);
        m_list->addCell(cell);
    }

    m_list->getScrollLayer()->scrollToTop();

    m_pageLabel->setString(fmt::format("Page {} / {}", m_page + 1, m_totalPages).c_str());
    m_pageLabel->setVisible(m_totalPages > 1);
    m_prevPageBtn->setVisible(m_page > 0);
    m_nextPageBtn->setVisible(m_page + 1 < m_totalPages);
}

void ImprovedGuidePopup::fetchGuides() {
    if (m_showSaved) return this->showSavedGuides();
    if (m_showPending) return this->fetchPendingGuides();
    m_prevPageBtn->setVisible(false);
    m_nextPageBtn->setVisible(false);
    m_spinner->setVisible(true);
    m_statusLabel->setVisible(false);
    auto req = web::WebRequest();
    req.param("page", m_page);
    req.param("sort", std::string(guideSortQuery(m_sort)));
    if (!m_search.empty()) req.param("search", m_search);  // param() handles URL encoding
    m_listener.spawn(req.get(api::baseUrl() + "/getGuides"), [this](web::WebResponse res) {
        this->onGuidesLoaded(res);
    });
}

void ImprovedGuidePopup::showSavedGuides() {
    m_listener.cancel();
    m_spinner->setVisible(false);
    m_statusLabel->setVisible(false);

    auto saved = api::savedGuides();
    if (!m_search.empty()) {
        auto needle = utils::string::toLower(m_search);
        std::erase_if(saved, [&](api::GuideInfo const& g) {
            return utils::string::toLower(g.title).find(needle) == std::string::npos;
        });
    }

    m_totalPages = std::max<size_t>(1, (saved.size() + SAVED_PER_PAGE - 1) / SAVED_PER_PAGE);
    m_page = std::min(m_page, m_totalPages - 1);
    auto begin = std::min(saved.size(), m_page * SAVED_PER_PAGE);
    auto end = std::min(saved.size(), begin + SAVED_PER_PAGE);
    m_guides.assign(saved.begin() + begin, saved.begin() + end);
    this->displayPage();

    if (m_guides.empty()) {
        m_statusLabel->setString(m_search.empty() ? "No saved guides yet" : "No saved guides match your search");
        m_statusLabel->setVisible(true);
    }
}

void ImprovedGuidePopup::setPendingMode(bool on) {
    m_showPending = on;
    if (on && m_showSaved) {  // the two lists are exclusive
        m_showSaved = false;
        m_savedToggler->setToggled(false);
    }
    m_page = 0;
    if (!on || !m_token.empty()) return this->fetchGuides();

    // first time: the server needs an Argon token to know whose guides to list
    auto process = ProcessPopup::create("Authenticating with <cy>Argon</c>...");
    process->show();
    m_pendingToggler->setEnabled(false);
    m_pendingAuthTask.spawn(arc::timeout(ARGON_TIMEOUT, argon::startAuth()), [this, process = Ref(process)](arc::TimeoutResult<Result<std::string>> res) {
        m_pendingToggler->setEnabled(true);
        std::string error;
        if (res.isErr()) {
            error = "Argon authentication timed out. Please try again.";
        } else if (auto inner = std::move(res).unwrap(); inner.isErr()) {
            argon::clearToken();
            error = fmt::format("Argon authentication failed:\n{}", inner.unwrapErr());
        } else {
            m_token = std::move(inner).unwrap();
        }
        if (!error.empty()) {
            process->setFailure(std::move(error));
            m_showPending = false;
            m_pendingToggler->setToggled(false);
            return;
        }
        process->setSuccess("Authenticated!");
        if (process->getParent()) static_cast<Popup*>(process.data())->onClose(nullptr);
        if (m_showPending) this->fetchGuides();
    });
}

void ImprovedGuidePopup::fetchPendingGuides() {
    m_prevPageBtn->setVisible(false);
    m_nextPageBtn->setVisible(false);
    m_spinner->setVisible(true);
    m_statusLabel->setVisible(false);
    auto req = web::WebRequest();
    req.header("Authorization", "Bearer " + m_token);
    m_listener.spawn(req.get(api::baseUrl() + "/getMyPendingGuides"), [this](web::WebResponse res) {
        if (res.code() == 401) {
            m_token.clear();
            argon::clearToken();
        }
        this->onGuidesLoaded(res);
        if (m_showPending && m_guides.empty() && !m_statusLabel->isVisible()) {
            m_statusLabel->setString("You have no pending guides");
            m_statusLabel->setVisible(true);
        }
    });
}

void ImprovedGuidePopup::onGuidesLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);

    auto result = api::parseGuideList(res);
    if (!result) {
        log::error("Failed to load guides: {}", result.unwrapErr());
        m_statusLabel->setString("Failed to load guides");
        m_guides.clear();
        m_totalPages = std::max<size_t>(m_totalPages, 1);
        this->displayPage();
        m_statusLabel->setVisible(true);
        return;
    }

    auto page = std::move(result).unwrap();
    m_totalPages = static_cast<size_t>(page.totalPages);
    if (page.guides.empty() && m_page > 0 && m_page >= m_totalPages) {
        return this->showPage(m_totalPages - 1);
    }
    m_guides = std::move(page.guides);
    this->displayPage();
}

void ImprovedGuidePopup::startCreateFlow() {
    if (m_authProcess) return;  // already running

    auto process = ProcessPopup::create("Authenticating with <cy>Argon</c>...");
    process->setCloseCallback([this](ProcessPopup* p, ProcessPopup::State state) {
        if (state == ProcessPopup::State::Ongoing) {
            m_authTask.cancel();
            m_registerTask.cancel();
        }
        this->endCreateFlow();
    });
    process->show();
    m_authProcess = process;

    m_authTask.spawn(arc::timeout(ARGON_TIMEOUT, argon::startAuth()), [this](arc::TimeoutResult<Result<std::string>> res) {
        if (res.isErr()) return this->failCreateFlow("Argon authentication timed out. Please try again.");
        auto inner = std::move(res).unwrap();
        if (inner.isErr()) {
            log::warn("Argon auth failed: {}", inner.unwrapErr());
            argon::clearToken();
            return this->failCreateFlow(fmt::format("Argon authentication failed:\n{}", inner.unwrapErr()));
        }
        this->registerWithServer(std::move(inner).unwrap());
    });
}

void ImprovedGuidePopup::registerWithServer(std::string token) {
    if (m_authProcess) m_authProcess->updateMessage("Logging in...");

    auto req = web::WebRequest();
    req.header("Authorization", "Bearer " + token);
    req.bodyJSON(matjson::makeObject({{"icon", api::currentIconJson()}}));  // shown next to the player in creator lists
    m_registerTask.spawn(req.post(api::baseUrl() + "/auth"), [this, token](web::WebResponse res) {
        if (!res.ok()) {
            if (res.code() == 401) argon::clearToken();
            return this->failCreateFlow(fmt::format("Server rejected the login (HTTP {}).", res.code()));
        }
        if (m_authProcess) m_authProcess->setSuccess("Logged in!");
        this->endCreateFlow();  // closes the process popup

        auto open = [self = Ref(this), token](std::optional<api::GuideDraft> draft) {
            if (auto popup = CreateGuidePopup::create(token, [self]() { self->showPage(0); }, std::move(draft))) {
                popup->show();
            }
        };
        auto draft = api::loadDraft();
        if (!draft) return open(std::nullopt);
        createQuickPopup(
            "Unfinished Guide",
            fmt::format("You have an <cy>unfinished guide</c>{}.\nDo you want to <cg>open</c> it or <cr>discard</c> it?",
                        draft->title.empty() ? "" : fmt::format(" (<cy>{}</c>)", draft->title)),
            "Discard",
            "Open",
            [open, draft](auto, bool openDraft) mutable {
                if (openDraft) return open(std::move(draft));
                api::clearDraft();
                open(std::nullopt);
            });
    });
}

void ImprovedGuidePopup::failCreateFlow(std::string message) {
    if (!m_authProcess) {
        auto process = ProcessPopup::create("");
        process->show();
        return process->setFailure(std::move(message));
    }
    m_authProcess->setFailure(std::move(message));
}

void ImprovedGuidePopup::endCreateFlow() {
    if (m_authProcess) {
        auto p = m_authProcess;
        m_authProcess = nullptr;
        p->resetCloseCallback();
        // only close if still on screen (setCloseCallback requires closing it ourselves)
        if (p->getParent()) static_cast<Popup*>(p.data())->onClose(nullptr);
    }
}

void ImprovedGuidePopup::deletePendingGuide(int id, std::string const& title) {
    createQuickPopup(
        "Delete Guide",
        fmt::format("Are you sure you want to <cr>delete</c> <cy>{}</c>?\nThis <cr>cannot be undone</c>.", title),
        "Cancel",
        "Delete",
        [self = Ref(this), id](auto, bool confirmed) {
            if (!confirmed) return;
            auto process = ProcessPopup::create("Deleting guide...");
            process->show();
            auto req = web::WebRequest();
            req.header("Authorization", "Bearer " + self->m_token);
            req.param("id", id);
            self->m_deleteTask.spawn(req.send("DELETE", api::baseUrl() + "/deleteGuide"), [self, process = Ref(process)](web::WebResponse res) {
                if (!res.ok()) {
                    if (res.code() == 401) {
                        self->m_token.clear();
                        argon::clearToken();
                    }
                    return process->setFailure(fmt::format("Delete failed:\n{}", api::errorMessage(res)));
                }
                process->setSuccess("Guide deleted");
                self->fetchGuides();
            });
        });
}
