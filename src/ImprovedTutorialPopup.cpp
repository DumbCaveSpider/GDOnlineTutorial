#include "ImprovedTutorialPopup.hpp"
#include "TutorialCell.hpp"
#include "CustomTutorialPopup.hpp"
#include "CreateTutorialPopup.hpp"
#include "AdminTutorialPopup.hpp"
#include "Api.hpp"
#include <cue/Colors.hpp>
#include <cue/ListBorder.hpp>
#include <cue/ListNode.hpp>

using namespace geode::prelude;

static constexpr auto ARGON_TIMEOUT = asp::Duration::fromSecs(180);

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

    this->setTitle("Online Guide");

    CCSize listSize = {350.f, 200.f};
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    m_list = cue::ListNode::create(listSize, cue::Brown, cue::ListBorderStyle::CommentsBlue);
    m_mainLayer->addChildAtPosition(m_list, Anchor::Center, {0.f, -10.f}, false);
    addSideArt(m_mainLayer, SideArt::All, SideArtStyle::PopupGold, false);

    auto scrollBar = Scrollbar::create(m_list->getScrollLayer());
    m_mainLayer->addChildAtPosition(scrollBar, Anchor::Right, {-30.f, -10.f}, false);

    auto infoBtn = InfoAlertButton::create(
        "Online Guide Info",
        "You can find user-created tutorials for Geometry Dash here! You can find guides, tutorials and many more!",
        0.9f);
    m_buttonMenu->addChildAtPosition(infoBtn, Anchor::TopRight, {-20.f, -20.f}, false);

    auto adminBtn = Button::createWithNode(CCSprite::createWithSpriteFrameName("GJ_hammerIcon_001.png"), [](auto) {
        if (auto popup = AdminTutorialPopup::create()) popup->show();
    });
    adminBtn->setScale(0.8f);
    adminBtn->setVisible(false);  // only for roles 3-5
    m_buttonMenu->addChildAtPosition(adminBtn, Anchor::TopRight, {-50.f, -20.f}, false);
    api::fetchRole(GJAccountManager::sharedState()->m_accountID, [adminBtn = Ref(adminBtn)](int role) {
        adminBtn->setVisible(api::isAdminRole(role));
    });

    // add tutorial
    auto addBtn = Button::createWithSpriteFrameName("GJ_plusBtn_001.png", [this](auto) {
        this->startCreateFlow();
    });
    m_buttonMenu->addChildAtPosition(addBtn, Anchor::BottomRight, CCPointZero, false);

    auto refreshBtn = Button::createWithSpriteFrameName("GJ_updateBtn_001.png", [this](auto) {
        this->fetchTutorials();
    });
    m_buttonMenu->addChildAtPosition(refreshBtn, Anchor::BottomLeft, CCPointZero, false);

    m_spinner = LoadingSpinner::create(60.f);
    m_mainLayer->addChildAtPosition(m_spinner, Anchor::Center, CCPointZero, false);

    m_statusLabel = Label::create("Failed to load tutorials", "bigFont.fnt");
    m_statusLabel->setScale(0.4f);
    m_statusLabel->setVisible(false);
    m_mainLayer->addChildAtPosition(m_statusLabel, Anchor::Center, {0.f, -40.f}, false);

    // pagination
    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    m_prevPageBtn = Button::createWithNode(prevSpr, [this](auto) {
        if (m_page > 0) this->showPage(m_page - 1);
    });
    m_buttonMenu->addChildAtPosition(m_prevPageBtn, Anchor::Left, {-20.f, -10.f}, false);

    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    m_nextPageBtn = Button::createWithNode(nextSpr, [this](auto) {
        this->showPage(m_page + 1);
    });
    m_buttonMenu->addChildAtPosition(m_nextPageBtn, Anchor::Right, {20.f, -10.f}, false);

    m_pageLabel = Label::create("", "goldFont.fnt");
    m_pageLabel->setScale(0.45f);
    m_mainLayer->addChildAtPosition(m_pageLabel, Anchor::Bottom, {0.f, -10.f}, false);

    this->fetchTutorials();

    return true;
}

void ImprovedTutorialPopup::showPage(size_t page) {
    // pages come from the server; the request result calls displayPage()
    m_page = page;
    this->fetchTutorials();
}

void ImprovedTutorialPopup::displayPage() {
    m_list->clear();

    // vanilla tutorial cell, pinned to the first page
    if (m_page == 0) {
        auto cell = TutorialCell::create(TutorialCellState::Public, CCSprite::createWithSpriteFrameName("particle_213_001.png"), "How To Play", "Original tutorial by RobTop Games. Teaches the outdated basics of the game.", "RobTop", 71, {
            .onView = [] { TutorialLayer::create()->show(); },
        });
        m_list->addCell(cell);
    }

    for (auto const& tutorial : m_tutorials) {
        int id = tutorial.id;
        CCSprite* icon = api::createEmoteSprite(tutorial.emote);
        auto cell = TutorialCell::create(
            TutorialCellState::Public,
            icon,
            tutorial.title,
            tutorial.description,
            tutorial.username,
            tutorial.accountId,
            {.onView = [id] {
                if (auto popup = CustomTutorialPopup::create(id)) popup->show();
            }},
            tutorial.rating);
        m_list->addCell(cell);
    }

    m_list->getScrollLayer()->scrollToTop();

    m_pageLabel->setString(fmt::format("Page {} / {}", m_page + 1, m_totalPages).c_str());
    m_pageLabel->setVisible(m_totalPages > 1);
    m_prevPageBtn->setVisible(m_page > 0);
    m_nextPageBtn->setVisible(m_page + 1 < m_totalPages);
}

void ImprovedTutorialPopup::fetchTutorials() {
    m_prevPageBtn->setVisible(false);
    m_nextPageBtn->setVisible(false);
    m_spinner->setVisible(true);
    m_statusLabel->setVisible(false);
    auto url = fmt::format("{}/getTutorials?page={}", api::baseUrl(), m_page);
    m_listener.spawn(web::WebRequest().get(url), [this](web::WebResponse res) {
        this->onTutorialsLoaded(res);
    });
}

void ImprovedTutorialPopup::onTutorialsLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);

    auto result = api::parseTutorialList(res);
    if (!result) {
        log::error("Failed to load tutorials: {}", result.unwrapErr());
        m_tutorials.clear();
        m_totalPages = std::max<size_t>(m_totalPages, 1);
        this->displayPage();
        m_statusLabel->setVisible(true);
        return;
    }

    auto page = std::move(result).unwrap();
    m_totalPages = static_cast<size_t>(page.totalPages);
    if (page.tutorials.empty() && m_page > 0 && m_page >= m_totalPages) {
        return this->showPage(m_totalPages - 1);
    }
    m_tutorials = std::move(page.tutorials);
    this->displayPage();
}

void ImprovedTutorialPopup::startCreateFlow() {
    if (m_authProcess) return;  // already running

    auto process = ProcessPopup::create("Authenticating with <cy>Argon</c>...");
    process->setCloseCallback([this](ProcessPopup* p, ProcessPopup::State state) {
        if (state == ProcessPopup::State::Ongoing) {
            m_authTask.cancel();
            m_linkTask.cancel();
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
        this->checkDiscordLink(std::move(inner).unwrap());
    });
}

void ImprovedTutorialPopup::checkDiscordLink(std::string token) {
    if (m_authProcess) m_authProcess->updateMessage("Checking <cb>Discord</c> link...");

    m_linkTask.spawn(arc::timeout(ARGON_TIMEOUT, argon::discord::getLinkState()),
        [this, token = std::move(token)](arc::TimeoutResult<Result<std::optional<argon::discord::UserData>>> res) mutable {
            if (res.isErr()) return this->failCreateFlow("Checking the Discord link timed out. Please try again.");
            auto inner = std::move(res).unwrap();
            if (inner.isErr()) {
                return this->failCreateFlow(fmt::format("Failed to check Discord link:\n{}", inner.unwrapErr()));
            }
            if (!inner.unwrap().has_value()) {
                this->failCreateFlow("Your account is not linked to Discord.");
                createQuickPopup(
                    "Link Discord",
                    "You need to link your <cb>Discord</c> account to <cy>Argon</c> before creating tutorials. Open the account page now?",
                    "Cancel",
                    "Open",
                    [](auto, bool open) {
                        if (open) async::spawn(argon::openAccountPage(), [](Result<std::string>) {});
                    });
                return;
            }
            this->registerWithServer(std::move(token));
        });
}

void ImprovedTutorialPopup::registerWithServer(std::string token) {
    if (m_authProcess) m_authProcess->updateMessage("Logging in...");

    auto req = web::WebRequest();
    req.header("Authorization", "Bearer " + token);
    m_registerTask.spawn(req.post(api::baseUrl() + "/auth"), [this, token](web::WebResponse res) {
        if (!res.ok()) {
            if (res.code() == 401) argon::clearToken();
            return this->failCreateFlow(fmt::format("Server rejected the login (HTTP {}).", res.code()));
        }
        if (m_authProcess) m_authProcess->setSuccess("Logged in!");
        this->endCreateFlow();  // closes the process popup

        if (auto popup = CreateTutorialPopup::create(token, [self = Ref(this)]() { self->showPage(0); })) {
            popup->show();
        }
    });
}

void ImprovedTutorialPopup::failCreateFlow(std::string message) {
    if (m_authProcess)
        m_authProcess->setFailure(std::move(message));
    else
        FLAlertLayer::create("Error", message, "OK")->show();
}

void ImprovedTutorialPopup::endCreateFlow() {
    if (m_authProcess) {
        auto p = m_authProcess;
        m_authProcess = nullptr;
        p->resetCloseCallback();
        // only close if still on screen (setCloseCallback requires closing it ourselves)
        if (p->getParent()) static_cast<Popup*>(p.data())->onClose(nullptr);
    }
}
