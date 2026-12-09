#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <arc/time/Timeout.hpp>
#include <dankmeme.argon/argon.hpp>
#include <cue/ListNode.hpp>
#include "Api.hpp"
#include "SortGuidePopup.hpp"

using namespace geode::prelude;

class ImprovedGuidePopup : public Popup, public SetTextPopupDelegate {
protected:
    bool init() override;
    void fetchGuides();
    void onGuidesLoaded(web::WebResponse const& res);
    void showSavedGuides();
    void setPendingMode(bool on);
    void fetchPendingGuides();
    void deletePendingGuide(int id, std::string const& title);
    void showPage(size_t page);
    void displayPage();
    void setTextPopupClosed(SetTextPopup* popup, std::string text) override;

    void startCreateFlow();
    void registerWithServer(std::string token);
    void failCreateFlow(std::string message);
    void endCreateFlow();

    cue::ListNode* m_list = nullptr;
    std::vector<api::GuideInfo> m_guides;
    size_t m_page = 0;
    GuideSort m_sort = GuideSort::Recent;
    bool m_showSaved = false;    // list local saved guides instead of the server
    bool m_showPending = false;  // list the user's own pending guides (needs m_token)
    std::string m_token;         // Argon token, fetched when pending mode is first opened
    Toggler* m_savedToggler = nullptr;
    Toggler* m_pendingToggler = nullptr;
    std::string m_search;  // title filter, empty = no filter
    size_t m_totalPages = 1;
    Button* m_prevPageBtn = nullptr;
    Button* m_nextPageBtn = nullptr;
    Label* m_pageLabel = nullptr;
    LoadingSpinner* m_spinner = nullptr;
    Label* m_statusLabel = nullptr;
    async::TaskHolder<web::WebResponse> m_listener;

    Ref<ProcessPopup> m_authProcess;
    async::TaskHolder<arc::TimeoutResult<Result<std::string>>> m_authTask;
    async::TaskHolder<web::WebResponse> m_registerTask;
    async::TaskHolder<arc::TimeoutResult<Result<std::string>>> m_pendingAuthTask;
    async::TaskHolder<web::WebResponse> m_deleteTask;

public:
    static ImprovedGuidePopup* create();
};
