#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include "Api.hpp"
#include "SortGuidePopup.hpp"
#include <cue/ListNode.hpp>

using namespace geode::prelude;

class AdminGuidePopup : public Popup, public SetTextPopupDelegate {
protected:
    enum class Tab { Public, Pending, Reports, Users, Logs };

    Tab m_tab = Tab::Public;
    std::string m_token;  // Argon token, needed for the pending list and moderation actions
    std::vector<api::GuideInfo> m_guides;
    std::vector<api::GuideReport> m_reports;
    std::vector<api::UserInfo> m_users;
    std::vector<api::LogEntry> m_logs;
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
    Button* m_reportsTabBtn = nullptr;
    Button* m_usersTabBtn = nullptr;
    Button* m_logsTabBtn = nullptr;
    CCMenu* m_tabMenu = nullptr;
    Button* m_sortBtn = nullptr;
    Button* m_searchBtn = nullptr;
    GuideSort m_sort = GuideSort::Recent;
    std::string m_search;      // guide title filter (Public/Pending), empty = no filter
    std::string m_userSearch;  // username filter (Users tab), empty = no filter
    async::TaskHolder<web::WebResponse> m_listener;
    async::TaskHolder<Result<std::string>> m_authTask;
    async::TaskHolder<web::WebResponse> m_actionTask;

    bool init() override;
    void setTab(Tab tab);
    void setTextPopupClosed(SetTextPopup* popup, std::string text) override;
    void updateTabButtons();
    void fetchPage(size_t page);
    void addListParams(web::WebRequest& req, size_t page);
    void onLoaded(web::WebResponse const& res);
    void showError(std::string const& message);
    void rebuildList();
    void onReportsLoaded(web::WebResponse const& res);
    void onUsersLoaded(web::WebResponse const& res);
    void onLogsLoaded(web::WebResponse const& res);
    void dismissReport(api::GuideReport const& report);
    void sendAction(std::string method, std::string url, std::string doneMessage);
    void openEditor(int id);
    void withToken(std::function<void()> then);
    void moderate(api::GuideInfo const& info, std::string verb, std::string method, std::string endpoint, std::string doneMessage);

public:
    static AdminGuidePopup* create();
};
