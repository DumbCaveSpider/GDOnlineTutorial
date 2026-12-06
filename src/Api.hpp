#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>

namespace api {
    struct TutorialInfo {
        int id = 0;
        std::string title;
        std::string description;
        std::string emote;
        int accountId = 0;
        std::string username;
        int pageCount = 0;
    };

    struct TutorialPage {
        int index = 0;
        std::string content;
    };

    struct Tutorial {
        TutorialInfo info;
        std::vector<TutorialPage> pages;
    };

    struct TutorialListPage {
        std::vector<TutorialInfo> tutorials;
        int page = 0;
        int totalPages = 1;
        int total = 0;
    };

    std::string baseUrl();

    //0 user, 1 supporter, 2 staff, 3 admin, 4 owner (5 reserved)
    constexpr int ROLE_ADMIN = 3;
    inline bool isAdminRole(int role) { return role >= ROLE_ADMIN && role <= 5; }

    void fetchRole(int accountId, std::function<void(int)> callback);

    EmoteSprite* createEmoteSprite(std::string const& emote);

    geode::Result<TutorialListPage> parseTutorialList(geode::utils::web::WebResponse const& res);
    geode::Result<Tutorial> parseTutorial(geode::utils::web::WebResponse const& res);
}
