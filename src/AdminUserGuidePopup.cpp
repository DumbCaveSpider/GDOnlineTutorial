#include "AdminUserGuidePopup.hpp"
#include "CustomGuidePopup.hpp"
#include "CreateGuidePopup.hpp"
#include "Geode/ui/Layout.hpp"
#include "GuideCell.hpp"
#include <cue/Colors.hpp>
#include <cue/ListBorder.hpp>

static constexpr CCSize POPUP_SIZE = {420.f, 285.f};
static constexpr CCSize LIST_SIZE = {280.f, 210.f};

AdminUserGuidePopup* AdminUserGuidePopup::create(std::string token, int accountId, std::string username) {
    auto ret = new AdminUserGuidePopup();
    if (ret && ret->init(std::move(token), accountId, std::move(username))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool AdminUserGuidePopup::init(std::string token, int accountId, std::string username) {
    if (!Popup::init(POPUP_SIZE.width, POPUP_SIZE.height, "GJ_square02.png")) return false;
    m_token = std::move(token);
    m_accountId = accountId;
    m_username = std::move(username);

    this->setTitle(fmt::format("Manage: {}", m_username.empty() ? fmt::format("#{}", accountId) : m_username));
    addSideArt(m_buttonMenu, SideArt::All, SideArtStyle::PopupGold, false);

    // the user's guides
    m_list = cue::ListNode::create(LIST_SIZE, cue::Brown, cue::ListBorderStyle::CommentsBlue);
    m_list->setAnchorPoint({0.f, 0.5f});
    m_mainLayer->addChildAtPosition(m_list, Anchor::Left, {15.f, -15.f}, false);

    m_spinner = LoadingSpinner::create(40.f);
    m_list->addChildAtPosition(m_spinner, Anchor::Center, CCPointZero, false);

    m_statusLabel = Label::create("", "goldFont.fnt");
    m_statusLabel->setScale(0.5f);
    m_statusLabel->setVisible(false);
    m_statusLabel->setZOrder(10);
    m_list->addChildAtPosition(m_statusLabel, Anchor::Center, CCPointZero, false);

    auto profileBtn = Button::createWithNode(ButtonSprite::create("View Profile", 100.f, true, "bigFont.fnt", "GJ_button_01.png", 0.f, 0.5f), [id = accountId](auto) {
        if (id > 0) ProfilePage::create(id, false)->show();
    });
    profileBtn->setScale(0.5f);

    m_countLabel = Label::create("", "bigFont.fnt");
    m_countLabel->setScale(0.35f);
    m_mainLayer->addChildAtPosition(m_countLabel, Anchor::Top, {0.f, -40.f}, false);

    auto btnMenu = CCMenu::create();
    btnMenu->setContentSize({100.f, 200.f});
    btnMenu->setLayout(ColumnLayout::create()
            ->setGap(8.f)
            ->setGrowCrossAxis(true)
            ->setCrossAxisOverflow(false)
            ->setAxisReverse(true)
            ->setAxisAlignment(AxisAlignment::Center)
            ->ignoreInvisibleChildren(true));  // hidden role toggles take no space
    btnMenu->addChild(profileBtn);
    btnMenu->addChild(this->makeToggle("Reporting", m_reportToggle));
    btnMenu->addChild(this->makeToggle("Creating", m_uploadToggle));
    btnMenu->addChild(this->makeToggle("Moderator", m_staffToggle, [this](bool on) {
        this->sendRole(on ? api::ROLE_STAFF : 0);
    }));
    btnMenu->addChild(this->makeToggle("Admin", m_adminToggle, [this](bool on) {
        this->sendRole(on ? api::ROLE_ADMIN : api::ROLE_STAFF);  // demoted admins stay moderators
    }));
    m_staffToggle->setVisible(false);
    m_adminToggle->setVisible(false);
    btnMenu->updateLayout();
    m_btnMenu = btnMenu;

    // which role toggles show depends on the viewer's own role
    api::fetchRole(GJAccountManager::sharedState()->m_accountID, [self = Ref(this)](int role) {
        self->m_myRole = role;
        self->updateRoleToggles();
    });
    m_mainLayer->addChildAtPosition(btnMenu, Anchor::Right, {-65.f, -15.f}, false);

    this->fetch();
    return true;
}

// couldve make this a static function but idk
Toggler* AdminUserGuidePopup::makeToggle(char const* text, Toggler*& out, std::function<void(bool)> onToggle) {
    out = Toggler::create(
        ButtonSprite::create(text, 100.f, true, "bigFont.fnt", "GJ_button_04.png", 0.f, .8f),
        ButtonSprite::create(text, 100.f, true, "bigFont.fnt", "GJ_button_02.png", 0.f, .8f),
        [this, onToggle = std::move(onToggle)](Toggler*, bool on) {
            if (onToggle) onToggle(on);
            else this->sendBans();
        });
    out->setEnabled(false);  // until the current state has loaded
    return out;
}

void AdminUserGuidePopup::fetch() {
    m_spinner->setVisible(true);
    m_statusLabel->setVisible(false);
    auto req = web::WebRequest();
    req.header("Authorization", "Bearer " + m_token);
    req.param("accountid", m_accountId);
    m_listener.spawn(req.get(api::baseUrl() + "/getUserGuides"), [this](web::WebResponse res) { this->onLoaded(res); });
}

void AdminUserGuidePopup::onLoaded(web::WebResponse const& res) {
    m_spinner->setVisible(false);
    auto result = api::parseUserGuides(res);
    if (!result) {
        m_list->clear();
        m_statusLabel->setString(fmt::format("Failed to load:\n{}", result.unwrapErr()).c_str());
        m_statusLabel->setVisible(true);
        return;
    }
    m_data = std::move(result).unwrap();
    m_reportToggle->setToggled(m_data.reportBanned);
    m_uploadToggle->setToggled(m_data.uploadBanned);
    m_reportToggle->setEnabled(true);
    m_uploadToggle->setEnabled(true);
    m_loaded = true;
    this->updateRoleToggles();
    m_countLabel->setString(fmt::format("{} {}", m_data.guides.size(), m_data.guides.size() == 1 ? "guide" : "guides").c_str());
    this->rebuildList();
}

void AdminUserGuidePopup::rebuildList() {
    m_list->clear();
    for (auto const& info : m_data.guides) {
        int id = info.id;
        GuideCellCallbacks callbacks;
        callbacks.onView = [this, id] {
            if (auto popup = CustomGuidePopup::create(id, m_token)) popup->show();
        };
        callbacks.onEdit = [this, id] { this->openEditor(id); };
        callbacks.onDelete = [this, info] { this->deleteGuide(info); };

        auto title = info.status == 0 ? fmt::format("#{} {} <co>(pending)</c>", info.id, info.title) : fmt::format("#{} {}", info.id, info.title);
        auto cell = GuideCell::create(
            GuideCellState::Admin,
            api::createEmoteSprite(info.emote),
            title,
            info.description,
            "",  // every guide here is by this user
            info.accountId,
            std::move(callbacks),
            -1.f,
            std::nullopt,
            LIST_SIZE.width);
        m_list->addCell(cell);
    }
    m_list->getScrollLayer()->scrollToTop();
    if (m_data.guides.empty()) {
        m_statusLabel->setString("No guides");
        m_statusLabel->setVisible(true);
    }
}

void AdminUserGuidePopup::sendBans() {
    bool report = m_reportToggle->isToggled();
    bool upload = m_uploadToggle->isToggled();
    m_reportToggle->setEnabled(false);
    m_uploadToggle->setEnabled(false);

    auto req = web::WebRequest();
    req.header("Authorization", "Bearer " + m_token);
    req.bodyJSON(matjson::makeObject({{"accountid", m_accountId}, {"reportBanned", report}, {"uploadBanned", upload}}));
    m_banTask.spawn(req.post(api::baseUrl() + "/setUserBans"), [this, report, upload](web::WebResponse res) {
        m_reportToggle->setEnabled(true);
        m_uploadToggle->setEnabled(true);
        if (!res.ok()) {
            // put the toggles back to the last saved state
            m_reportToggle->setToggled(m_data.reportBanned);
            m_uploadToggle->setToggled(m_data.uploadBanned);
            std::string msg = fmt::format("HTTP {}", res.code());
            if (auto json = res.json(); json && (*json)["error"].isString()) msg = (*json)["error"].asString().unwrap();
            Notification::create(msg, NotificationIcon::Error)->show();
            return;
        }
        m_data.reportBanned = report;
        m_data.uploadBanned = upload;
        Notification::create("Blacklist updated", NotificationIcon::Success)->show();
    });
}

void AdminUserGuidePopup::updateRoleToggles() {
    // the server only allows changing users below your own role, to a role below your own
    bool canManage = m_loaded && m_data.role < m_myRole;
    m_staffToggle->setVisible(canManage && api::isAdminRole(m_myRole));
    m_adminToggle->setVisible(canManage && m_myRole >= api::ROLE_OWNER);
    m_staffToggle->setToggled(m_data.role >= api::ROLE_STAFF);
    m_adminToggle->setToggled(m_data.role >= api::ROLE_ADMIN);
    m_staffToggle->setEnabled(true);
    m_adminToggle->setEnabled(true);
    // an admin can't be demoted to user directly; demote from admin first
    if (m_data.role >= api::ROLE_ADMIN) m_staffToggle->setEnabled(false);
    m_btnMenu->updateLayout();
}

void AdminUserGuidePopup::sendRole(int role) {
    m_staffToggle->setEnabled(false);
    m_adminToggle->setEnabled(false);

    auto req = web::WebRequest();
    req.header("Authorization", "Bearer " + m_token);
    req.bodyJSON(matjson::makeObject({{"accountid", m_accountId}, {"role", role}}));
    m_roleTask.spawn(req.post(api::baseUrl() + "/setUserRole"), [this, role](web::WebResponse res) {
        if (!res.ok()) {
            std::string msg = fmt::format("HTTP {}", res.code());
            if (auto json = res.json(); json && (*json)["error"].isString()) msg = (*json)["error"].asString().unwrap();
            Notification::create(msg, NotificationIcon::Error)->show();
        } else {
            m_data.role = role;
            Notification::create(fmt::format("{} is now {}", m_username, api::roleName(role).first), NotificationIcon::Success)->show();
        }
        this->updateRoleToggles();  // resyncs the toggles either way
    });
}

void AdminUserGuidePopup::openEditor(int id) {
    auto req = web::WebRequest();
    req.header("Authorization", "Bearer " + m_token);
    req.param("id", id);
    auto process = ProcessPopup::create("Loading guide...");
    process->show();
    m_actionTask.spawn(req.get(api::baseUrl() + "/getGuide"), [this, process = Ref(process)](web::WebResponse res) {
        auto result = api::parseGuide(res);
        if (!result) return process->setFailure(fmt::format("Failed to load guide:\n{}", result.unwrapErr()));
        process->setSuccess("Loaded!");
        if (process->getParent()) static_cast<Popup*>(process.data())->onClose(nullptr);
        auto guide = std::move(result).unwrap();
        if (auto popup = CreateGuidePopup::createEdit(m_token, guide, [self = Ref(this)] { self->fetch(); })) popup->show();
    });
}

void AdminUserGuidePopup::deleteGuide(api::GuideInfo const& info) {
    int id = info.id;
    createQuickPopup(
        "Delete Guide",
        fmt::format("<cr>Delete</c> <cy>{}</c>?", info.title),
        "Cancel",
        "Delete",
        [self = Ref(this), id](auto, bool confirmed) {
            if (!confirmed) return;
            auto req = web::WebRequest();
            req.header("Authorization", "Bearer " + self->m_token);
            req.param("id", id);
            auto process = ProcessPopup::create("Deleting guide...");
            process->show();
            self->m_actionTask.spawn(req.send("DELETE", api::baseUrl() + "/deleteGuide"), [self, process = Ref(process)](web::WebResponse res) {
                if (!res.ok()) return process->setFailure(fmt::format("Delete failed:\n{}", api::errorMessage(res)));
                process->setSuccess("Guide deleted");
                self->fetch();
            });
        });
}
