#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>

namespace api {
    struct GuideInfo {
        int id = 0;
        std::string title;
        std::string description;
        std::string emote;
        int accountId = 0;
        std::string username;
        int pageCount = 0;
        int status = 1;  // 0 pending, 1 approved
        float rating = 0.f;  // average, 0-5
        int ratingCount = 0;
    };

    struct GuidePage {
        int index = 0;
        std::string content;
    };

    struct Guide {
        GuideInfo info;
        std::vector<GuidePage> pages;
    };

    struct GuideListPage {
        std::vector<GuideInfo> guides;
        int page = 0;
        int totalPages = 1;
        int total = 0;
    };

    struct GuideReport {
        int id = 0;
        GuideInfo guide;  // id, title, description, emote, creator
        int reporterId = 0;
        std::string reporterUsername;
        std::string reason;
        std::string createdAt;
    };

    struct GuideReportPage {
        std::vector<GuideReport> reports;
        int page = 0;
        int totalPages = 1;
    };

    struct UserIcon {
        int id = 1;
        int color1 = 1;
        int color2 = 3;
        int glowColor = -1;
    };

    struct UserInfo {
        int accountId = 0;
        std::string username;
        int guideCount = 0;
        UserIcon icon;
    };

    struct UserListPage {
        std::vector<UserInfo> users;
        int page = 0;
        int totalPages = 1;
    };

    matjson::Value currentIconJson();
    geode::Result<UserListPage> parseUserList(geode::utils::web::WebResponse const& res);

    std::string baseUrl();

    //0 user, 1 supporter, 2 staff, 3 admin, 4 owner (5 reserved)
    constexpr int ROLE_ADMIN = 3;
    inline bool isAdminRole(int role) { return role >= ROLE_ADMIN && role <= 5; }

    void fetchRole(int accountId, std::function<void(int)> callback);

    constexpr char const* DEFAULT_EMOTE = "easy";
    EmoteSprite* createEmoteSprite(std::string const& emote);

    geode::Result<GuideListPage> parseGuideList(geode::utils::web::WebResponse const& res);
    geode::Result<GuideReportPage> parseReportList(geode::utils::web::WebResponse const& res);
    geode::Result<Guide> parseGuide(geode::utils::web::WebResponse const& res);
}
