#pragma once
#include <Geode/Geode.hpp>
#include "Api.hpp"
#include "GuideRating.hpp"
#include <Geode/ui/Toggler.hpp>

using namespace geode::prelude;

class CustomGuidePopup : public Popup {
protected:
    int m_guideId = 0;
    std::vector<api::GuidePage> m_pages;
    size_t m_page = 0;

    MDTextArea* m_content = nullptr;
    LoadingSpinner* m_spinner = nullptr;
    Label* m_pageLabel = nullptr;
    Label* m_statusLabel = nullptr;
    Button* m_prevBtn = nullptr;
    Button* m_nextBtn = nullptr;
    async::TaskHolder<web::WebResponse> m_listener;
    async::TaskHolder<Result<std::string>> m_authTask;
    std::optional<api::Guide> m_guide;  // loaded guide, kept for editing
    Button* m_editBtn = nullptr;
    Button* m_reportBtn = nullptr;
    GuideRating* m_rating = nullptr;
    Toggler* m_savedToggler = nullptr;

    void showRating(api::GuideInfo const& info);

    bool init(int guideId, std::string token);
    bool initPreview(std::string title, std::vector<api::GuidePage> pages);
    bool setupUI();
    void onLoaded(web::WebResponse const& res);
    void showGuide(std::string const& title, std::vector<api::GuidePage> pages);
    void showPage(size_t index);
    void showAuthor(std::string const& username, int accountId);
    void onPrev(CCObject*);
    void onNext(CCObject*);
    void onEdit();

public:
    /// @param token Optional Argon token; needed to view pending guides (owner/admin only)
    static CustomGuidePopup* create(int guideId, std::string token = "");
    /// Shows local, unsaved pages (used by CreateGuidePopup's preview button). No network request.
    static CustomGuidePopup* createPreview(std::string title, std::vector<api::GuidePage> pages);
};
