#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Toggler.hpp>
#include <Geode/utils/web.hpp>
#include <cue/ListNode.hpp>
#include "Api.hpp"

using namespace geode::prelude;

/// Admin view of one user: their guides on the left (GuideCellState::Admin),
/// blacklist toggles on the right.
class AdminUserGuidePopup : public Popup {
protected:
    std::string m_token;  // Argon token of the admin (the endpoints are admin-only)
    int m_accountId = 0;
    std::string m_username;
    api::UserGuides m_data;

    cue::ListNode* m_list = nullptr;
    LoadingSpinner* m_spinner = nullptr;
    Label* m_statusLabel = nullptr;
    Label* m_countLabel = nullptr;
    Toggler* m_reportToggle = nullptr;
    Toggler* m_uploadToggle = nullptr;
    Toggler* m_staffToggle = nullptr;  // promote/demote moderator, for admins and owners
    Toggler* m_adminToggle = nullptr;  // promote/demote admin, for owners
    CCMenu* m_btnMenu = nullptr;
    int m_myRole = 0;
    bool m_loaded = false;
    async::TaskHolder<web::WebResponse> m_roleTask;
    async::TaskHolder<web::WebResponse> m_listener;
    async::TaskHolder<web::WebResponse> m_banTask;
    async::TaskHolder<web::WebResponse> m_actionTask;

    bool init(std::string token, int accountId, std::string username);
    void fetch();
    void onLoaded(web::WebResponse const& res);
    void rebuildList();
    void sendBans();
    void sendRole(int role);
    /// shows the role toggles the viewer is allowed to use and syncs them with the user's role
    void updateRoleToggles();
    void openEditor(int id);
    void deleteGuide(api::GuideInfo const& info);
    /// creates a blacklist toggle (stored in `out`) for adding straight to the button menu
    Toggler* makeToggle(char const* text, Toggler*& out, std::function<void(bool)> onToggle = nullptr);

public:
    static AdminUserGuidePopup* create(std::string token, int accountId, std::string username);
};
