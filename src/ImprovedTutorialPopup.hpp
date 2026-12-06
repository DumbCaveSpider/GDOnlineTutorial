#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <cue/ListNode.hpp>

using namespace geode::prelude;

class ImprovedTutorialPopup : public Popup {
protected:
    bool init();
    void fetchTutorials();
    void onTutorialsLoaded(web::WebResponse const& res);

    cue::ListNode* m_list = nullptr;
    LoadingSpinner* m_spinner = nullptr;
    Label* m_statusLabel = nullptr;
    async::TaskHolder<web::WebResponse> m_listener;

public:
    static ImprovedTutorialPopup* create();
};
