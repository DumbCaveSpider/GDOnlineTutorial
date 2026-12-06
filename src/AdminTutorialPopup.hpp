#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include "Api.hpp"
#include <cue/ListNode.hpp>

using namespace geode::prelude;

/// Moderation popup, only opened for roles 3-5 (checked via api::fetchRole).
/// The server still enforces permissions on every action.
class AdminTutorialPopup : public Popup {
protected:
    std::vector<api::TutorialInfo> m_tutorials;
    size_t m_page = 0;
    size_t m_totalPages = 1;

    cue::ListNode* m_list = nullptr;
    LoadingSpinner* m_spinner = nullptr;
    Label* m_pageLabel = nullptr;
    Label* m_statusLabel = nullptr;
    Button* m_prevBtn = nullptr;
    Button* m_nextBtn = nullptr;
    async::TaskHolder<web::WebResponse> m_listener;
    async::TaskHolder<Result<std::string>> m_authTask;
    async::TaskHolder<web::WebResponse> m_deleteTask;

    bool init();
    void fetchPage(size_t page);
    void onLoaded(web::WebResponse const& res);
    void rebuildList();
    void confirmDelete(api::TutorialInfo const& info);
    void deleteTutorial(int id);

public:
    static AdminTutorialPopup* create();
};
