#pragma once
#include <Geode/Geode.hpp>
#include "Api.hpp"
#include "GuideRating.hpp"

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
    async::TaskHolder<Result<std::string>> m_authTask;
    std::optional<api::Tutorial> m_tutorial;  // loaded tutorial, kept for editing
    Button* m_editBtn = nullptr;
    GuideRating* m_rating = nullptr;

    void showRating(api::TutorialInfo const& info);

    bool init(int tutorialId, std::string token);
    bool initPreview(std::string title, std::vector<api::TutorialPage> pages);
    bool setupUI();
    void onLoaded(web::WebResponse const& res);
    void showTutorial(std::string const& title, std::vector<api::TutorialPage> pages);
    void showPage(size_t index);
    void showAuthor(std::string const& username, int accountId);
    void onPrev(CCObject*);
    void onNext(CCObject*);
    void onEdit();

public:
    /// @param token Optional Argon token; needed to view pending tutorials (owner/admin only)
    static CustomTutorialPopup* create(int tutorialId, std::string token = "");
    /// Shows local, unsaved pages (used by CreateTutorialPopup's preview button). No network request.
    static CustomTutorialPopup* createPreview(std::string title, std::vector<api::TutorialPage> pages);
};
