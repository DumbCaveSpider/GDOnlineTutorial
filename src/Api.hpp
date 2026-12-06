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

    std::string baseUrl();

    geode::Result<std::vector<TutorialInfo>> parseTutorialList(geode::utils::web::WebResponse const& res);
    geode::Result<Tutorial> parseTutorial(geode::utils::web::WebResponse const& res);
}
