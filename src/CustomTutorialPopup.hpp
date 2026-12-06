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
    bool initPreview(std::string title, std::vector<api::TutorialPage> pages);
    bool setupUI();
    void onLoaded(web::WebResponse const& res);
    void showTutorial(std::string const& title, std::vector<api::TutorialPage> pages);
    void showPage(size_t index);
    void showAuthor(std::string const& username, int accountId);
    void onPrev(CCObject*);
    void onNext(CCObject*);

public:
    static CustomTutorialPopup* create(int tutorialId);
    /// Shows local, unsaved pages (used by CreateTutorialPopup's preview button). No network request.
    static CustomTutorialPopup* createPreview(std::string title, std::vector<api::TutorialPage> pages);
};
