#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <asp/fs.hpp>

namespace api {
    struct GuideInfo {
        int id = 0;
        std::string title;
        std::string description;
        std::string emote;
        int accountId = 0;
        std::string username;
        int pageCount = 0;
        int status = 1;      // 0 pending, 1 approved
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
        int role = 0;
        bool supporter = false;  // separate from role, so a supporter can also be a moderator/admin
        UserIcon icon;
    };

    struct UserListPage {
        std::vector<UserInfo> users;
        int page = 0;
        int totalPages = 1;
    };

    struct LogEntry {
        int id = 0;
        std::string action;  // create, edit, delete, approve, reject, report, dismiss_report, set_role, set_bans
        int actorId = 0;
        std::string actorUsername;
        int guideId = 0;
        std::string guideTitle;
        int targetId = 0;
        std::string targetUsername;
        std::string details;
        std::string createdAt;
    };

    struct LogPage {
        std::vector<LogEntry> logs;
        int page = 0;
        int totalPages = 1;
    };
    geode::Result<LogPage> parseLogList(geode::utils::web::WebResponse const& res);

    matjson::Value currentIconJson();

    struct UserGuides {
        int accountId = 0;
        std::string username;
        int role = 0;
        bool supporter = false;
        bool reportBanned = false;
        bool uploadBanned = false;
        std::vector<GuideInfo> guides;
    };
    geode::Result<UserGuides> parseUserGuides(geode::utils::web::WebResponse const& res);

    geode::Result<UserListPage> parseUserList(geode::utils::web::WebResponse const& res);

    std::string baseUrl();

    // 0 user, 1 moderator, 2 admin, 3 owner. Supporter is a separate flag, not a role.
    constexpr int ROLE_STAFF = 1;  // shown as "Moderator"
    constexpr int ROLE_ADMIN = 2;
    constexpr int ROLE_OWNER = 3;
    /// Display name and color tag for a role, e.g. {"Moderator", "cg"}
    std::pair<char const*, char const*> roleName(int role);
    /// Role plus the supporter badge as rich text, e.g. "<cg>Moderator</c> <cp>Supporter</c>"
    std::string roleText(int role, bool supporter);
    inline bool isAdminRole(int role) { return role >= ROLE_ADMIN && role <= ROLE_OWNER; }
    /// moderators and up: can open the admin popup (review, reports, users, blacklist)
    inline bool isModRole(int role) { return role >= ROLE_STAFF && role <= ROLE_OWNER; }

    void fetchRole(int accountId, std::function<void(int)> callback);

    constexpr char const* DEFAULT_EMOTE = "easy";
    EmoteSprite* createEmoteSprite(std::string const& emote);

    geode::Result<GuideListPage> parseGuideList(geode::utils::web::WebResponse const& res);
    geode::Result<GuideReportPage> parseReportList(geode::utils::web::WebResponse const& res);
    geode::Result<Guide> parseGuide(geode::utils::web::WebResponse const& res);

    /// Server error text from a response ("error" field), or "HTTP <code>"
    std::string errorMessage(geode::utils::web::WebResponse const& res);

    // saved (favorited) guides, stored in <mods save dir>/<mod id>/saved_guides.json
    std::vector<GuideInfo> savedGuides();
    bool isGuideSaved(int id);
    void setGuideSaved(GuideInfo const& info, bool saved);

    // unfinished guide draft, stored in <mods save dir>/<mod id>/draft_guide.json
    struct GuideDraft {
        std::string title;
        std::string description;
        std::string emote;
        std::vector<std::string> pages;
    };
    std::optional<GuideDraft> loadDraft();
    void saveDraft(GuideDraft const& draft);
    void clearDraft();
}
