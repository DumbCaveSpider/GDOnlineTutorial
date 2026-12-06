#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <arc/time/Timeout.hpp>
#include <dankmeme.argon/argon.hpp>
#include <dankmeme.argon/argon/discord.hpp>
#include <cue/ListNode.hpp>

using namespace geode::prelude;

class ImprovedTutorialPopup : public Popup {
protected:
    bool init();
    void fetchTutorials();
    void onTutorialsLoaded(web::WebResponse const& res);

    void startCreateFlow();
    void checkDiscordLink(std::string token);
    void registerWithServer(std::string token);
    void failCreateFlow(std::string message);
    void endCreateFlow();

    cue::ListNode* m_list = nullptr;
    LoadingSpinner* m_spinner = nullptr;
    Label* m_statusLabel = nullptr;
    async::TaskHolder<web::WebResponse> m_listener;

    Ref<ProcessPopup> m_authProcess;
    async::TaskHolder<arc::TimeoutResult<Result<std::string>>> m_authTask;
    async::TaskHolder<arc::TimeoutResult<Result<std::optional<argon::discord::UserData>>>> m_linkTask;
    async::TaskHolder<web::WebResponse> m_registerTask;

public:
    static ImprovedTutorialPopup* create();
};
