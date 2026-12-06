#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <arc/time/Timeout.hpp>
#include <dankmeme.argon/argon.hpp>
#include <dankmeme.argon/argon/discord.hpp>
#include <cue/ListNode.hpp>
#include "Api.hpp"
#include "SortGuidePopup.hpp"

using namespace geode::prelude;

class ImprovedGuidePopup : public Popup, public SetTextPopupDelegate {
protected:
    bool init() override;
    void fetchGuides();
    void onGuidesLoaded(web::WebResponse const& res);
    void showPage(size_t page);
    void displayPage();
    void setTextPopupClosed(SetTextPopup* popup, std::string text) override;

    void startCreateFlow();
    void checkDiscordLink(std::string token);
    void registerWithServer(std::string token);
    void failCreateFlow(std::string message);
    void endCreateFlow();

    cue::ListNode* m_list = nullptr;
    std::vector<api::GuideInfo> m_guides;
    size_t m_page = 0;
    GuideSort m_sort = GuideSort::Recent;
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
    async::TaskHolder<arc::TimeoutResult<Result<std::optional<argon::discord::UserData>>>> m_linkTask;
    async::TaskHolder<web::WebResponse> m_registerTask;

public:
    static ImprovedGuidePopup* create();
};
