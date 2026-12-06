#pragma once
#include <Geode/Geode.hpp>
#include "Api.hpp"

using namespace geode::prelude;

class CustomTutorialPopup : public Popup {
protected:
    int m_tutorialId = 0;
    std::vector<api::TutorialPage> m_pages;
    size_t m_page = 0;

    MDTextArea* m_content = nullptr;
    LoadingSpinner* m_spinner = nullptr;
    Label* m_pageLabel = nullptr;
    Label* m_statusLabel = nullptr;
    Button* m_prevBtn = nullptr;
    Button* m_nextBtn = nullptr;
    async::TaskHolder<web::WebResponse> m_listener;

    bool init(int tutorialId);
    void onLoaded(web::WebResponse const& res);
    void showPage(size_t index);
    void onPrev(CCObject*);
    void onNext(CCObject*);

public:
    static CustomTutorialPopup* create(int tutorialId);
};
