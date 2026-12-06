#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include "Api.hpp"
#include <cue/ListNode.hpp>

using namespace geode::prelude;

class AdminTutorialPopup : public Popup {
protected:
    enum class Tab { Public, Pending };

    Tab m_tab = Tab::Public;
    std::string m_token;  // Argon token, needed for the pending list and moderation actions
    std::vector<api::TutorialInfo> m_tutorials;
    size_t m_page = 0;
    size_t m_totalPages = 1;

    cue::ListNode* m_list = nullptr;
    LoadingSpinner* m_spinner = nullptr;
    Label* m_pageLabel = nullptr;
    Label* m_statusLabel = nullptr;
    Button* m_prevBtn = nullptr;
    Button* m_nextBtn = nullptr;
    Button* m_publicTabBtn = nullptr;
    Button* m_pendingTabBtn = nullptr;
    CCMenu* m_tabMenu = nullptr;
    async::TaskHolder<web::WebResponse> m_listener;
    async::TaskHolder<Result<std::string>> m_authTask;
    async::TaskHolder<web::WebResponse> m_actionTask;

    bool init();
    void setTab(Tab tab);
    void updateTabButtons();
    void fetchPage(size_t page);
    void onLoaded(web::WebResponse const& res);
    void showError(std::string const& message);
    void rebuildList();
    /// Loads the full tutorial (with pages) and opens CreateTutorialPopup in Edit mode.
    void openEditor(int id);
    /// Runs `then` with a valid Argon token (cached after the first login).
    void withToken(std::function<void()> then);
    /// Confirms, then sends an authenticated moderation request and reloads the page.
    void moderate(api::TutorialInfo const& info, std::string verb, std::string method, std::string endpoint, std::string doneMessage);

public:
    static AdminTutorialPopup* create();
};
