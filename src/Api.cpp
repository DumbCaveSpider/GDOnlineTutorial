#include "Api.hpp"

using namespace geode::prelude;

namespace api {
    std::string baseUrl() {
        return "https://gdtutorial.arcticwoof.xyz";
    }

    void fetchRole(int accountId, std::function<void(int)> callback) {
        if (accountId <= 0) return callback(0);
        auto url = fmt::format("{}/getRole?accountid={}", baseUrl(), accountId);
        async::spawn(web::WebRequest().get(url), [callback = std::move(callback)](web::WebResponse res) {
            int role = 0;
            if (res.ok()) {
                if (auto json = res.json()) role = static_cast<int>((*json)["role"].asInt().unwrapOr(0));
            }
            callback(role);
        });
    }

    static Result<matjson::Value> checkedJson(web::WebResponse const& res) {
        if (!res.ok()) {
            auto body = res.string().unwrapOr("");
            auto json = matjson::parse(body);
            if (json && (*json)["error"].isString()) {
                return Err(fmt::format("{} (HTTP {})", (*json)["error"].asString().unwrap(), res.code()));
            }
            return Err(fmt::format("Request failed (HTTP {})", res.code()));
        }
        return res.json();
    }

    static GuideInfo parseInfo(matjson::Value const& v) {
        GuideInfo t;
        t.id = v["id"].asInt().unwrapOr(0);
        t.title = v["title"].asString().unwrapOr("");
        t.description = v["description"].asString().unwrapOr("");
        t.emote = v["emote"].asString().unwrapOr("");
        t.accountId = v["accountid"].asInt().unwrapOr(0);
        t.username = v["username"].asString().unwrapOr("");
        t.pageCount = v["pageCount"].asInt().unwrapOr(0);
        t.status = static_cast<int>(v["status"].asInt().unwrapOr(1));
        t.rating = static_cast<float>(v["rating"].asDouble().unwrapOr(0.0));
        t.ratingCount = static_cast<int>(v["ratingCount"].asInt().unwrapOr(0));
        return t;
    }

    Result<GuideListPage> parseGuideList(web::WebResponse const& res) {
        GEODE_UNWRAP_INTO(auto json, checkedJson(res));
        if (!json.isObject() || !json["guides"].isArray()) return Err("Invalid response from server");
        GuideListPage out;
        for (auto const& v : json["guides"]) out.guides.push_back(parseInfo(v));
        out.page = static_cast<int>(json["page"].asInt().unwrapOr(0));
        out.totalPages = std::max(1, static_cast<int>(json["totalPages"].asInt().unwrapOr(1)));
        out.total = static_cast<int>(json["total"].asInt().unwrapOr(0));
        return Ok(std::move(out));
    }

    static EmoteSprite* createEmoteSpriteRaw(std::string const& emote) {
        if (emote.empty()) return nullptr;
        if (emote.starts_with("particle:")) {
            auto index = numFromString<unsigned int>(emote.substr(9));
            if (!index) return nullptr;
            for (int i = 0; i < EmoteSprite::defCount(); i++) {
                auto def = EmoteSprite::defAtIndex(i);
                if (def && def->m_particleIndex == *index) return EmoteSprite::createWithDef(def);
            }
            return nullptr;
        }
        return EmoteSprite::createWithName(emote);
    }

    EmoteSprite* createEmoteSprite(std::string const& emote) {
        if (auto spr = createEmoteSpriteRaw(emote)) return spr;
        return createEmoteSpriteRaw(DEFAULT_EMOTE);
    }

    Result<Guide> parseGuide(web::WebResponse const& res) {
        GEODE_UNWRAP_INTO(auto json, checkedJson(res));
        if (!json.isObject()) return Err("Invalid response from server");
        Guide t;
        t.info = parseInfo(json);
        for (auto const& p : json["pages"]) {
            t.pages.push_back({
                static_cast<int>(p["index"].asInt().unwrapOr(0)),
                p["content"].asString().unwrapOr(""),
            });
        }
        t.info.pageCount = static_cast<int>(t.pages.size());
        return Ok(std::move(t));
    }

    Result<GuideReportPage> parseReportList(web::WebResponse const& res) {
        GEODE_UNWRAP_INTO(auto json, checkedJson(res));
        if (!json.isObject() || !json["reports"].isArray()) return Err("Invalid response from server");
        GuideReportPage out;
        for (auto const& v : json["reports"]) {
            GuideReport r;
            r.id = static_cast<int>(v["id"].asInt().unwrapOr(0));
            r.guide = parseInfo(v);
            r.guide.id = static_cast<int>(v["guideId"].asInt().unwrapOr(0));
            r.reporterId = static_cast<int>(v["reporterId"].asInt().unwrapOr(0));
            r.reporterUsername = v["reporterUsername"].asString().unwrapOr("");
            r.reason = v["reason"].asString().unwrapOr("");
            r.createdAt = v["createdAt"].asString().unwrapOr("");
            out.reports.push_back(std::move(r));
        }
        out.page = static_cast<int>(json["page"].asInt().unwrapOr(0));
        out.totalPages = std::max(1, static_cast<int>(json["totalPages"].asInt().unwrapOr(1)));
        return Ok(std::move(out));
    }

    Result<LogPage> parseLogList(web::WebResponse const& res) {
        GEODE_UNWRAP_INTO(auto json, checkedJson(res));
        if (!json.isObject() || !json["logs"].isArray()) return Err("Invalid response from server");
        LogPage out;
        for (auto const& v : json["logs"]) {
            LogEntry e;
            e.id = static_cast<int>(v["id"].asInt().unwrapOr(0));
            e.action = v["action"].asString().unwrapOr("");
            e.actorId = static_cast<int>(v["actorId"].asInt().unwrapOr(0));
            e.actorUsername = v["actorUsername"].asString().unwrapOr("");
            e.guideId = static_cast<int>(v["guideId"].asInt().unwrapOr(0));
            e.guideTitle = v["guideTitle"].asString().unwrapOr("");
            e.targetId = static_cast<int>(v["targetId"].asInt().unwrapOr(0));
            e.targetUsername = v["targetUsername"].asString().unwrapOr("");
            e.details = v["details"].asString().unwrapOr("");
            e.createdAt = v["createdAt"].asString().unwrapOr("");
            out.logs.push_back(std::move(e));
        }
        out.page = static_cast<int>(json["page"].asInt().unwrapOr(0));
        out.totalPages = std::max(1, static_cast<int>(json["totalPages"].asInt().unwrapOr(1)));
        return Ok(std::move(out));
    }

    matjson::Value currentIconJson() {
        auto gm = GameManager::get();
        return matjson::makeObject({
            {"id", gm->getPlayerFrame()},
            {"color1", gm->getPlayerColor()},
            {"color2", gm->getPlayerColor2()},
            {"glowColor", gm->getPlayerGlow() ? gm->getPlayerGlowColor() : -1},
        });
    }

    Result<UserListPage> parseUserList(web::WebResponse const& res) {
        GEODE_UNWRAP_INTO(auto json, checkedJson(res));
        if (!json.isObject() || !json["users"].isArray()) return Err("Invalid response from server");
        UserListPage out;
        for (auto const& v : json["users"]) {
            UserInfo u;
            u.accountId = static_cast<int>(v["accountid"].asInt().unwrapOr(0));
            u.username = v["username"].asString().unwrapOr("");
            u.guideCount = static_cast<int>(v["guideCount"].asInt().unwrapOr(0));
            u.role = static_cast<int>(v["role"].asInt().unwrapOr(0));
            u.supporter = v["supporter"].asBool().unwrapOr(false);
            auto const& ic = v["icon"];
            u.icon.id = static_cast<int>(ic["id"].asInt().unwrapOr(1));
            u.icon.color1 = static_cast<int>(ic["color1"].asInt().unwrapOr(1));
            u.icon.color2 = static_cast<int>(ic["color2"].asInt().unwrapOr(3));
            u.icon.glowColor = static_cast<int>(ic["glowColor"].asInt().unwrapOr(-1));
            out.users.push_back(std::move(u));
        }
        out.page = static_cast<int>(json["page"].asInt().unwrapOr(0));
        out.totalPages = std::max(1, static_cast<int>(json["totalPages"].asInt().unwrapOr(1)));
        return Ok(std::move(out));
    }

    Result<UserGuides> parseUserGuides(web::WebResponse const& res) {
        GEODE_UNWRAP_INTO(auto json, checkedJson(res));
        if (!json.isObject() || !json["user"].isObject() || !json["guides"].isArray()) return Err("Invalid response from server");
        auto const& u = json["user"];
        UserGuides out;
        out.accountId = static_cast<int>(u["accountid"].asInt().unwrapOr(0));
        out.username = u["username"].asString().unwrapOr("");
        out.role = static_cast<int>(u["role"].asInt().unwrapOr(0));
        out.supporter = u["supporter"].asBool().unwrapOr(false);
        out.reportBanned = u["reportBanned"].asBool().unwrapOr(false);
        out.uploadBanned = u["uploadBanned"].asBool().unwrapOr(false);
        for (auto const& v : json["guides"]) out.guides.push_back(parseInfo(v));
        return Ok(std::move(out));
    }

    std::pair<char const*, char const*> roleName(int role) {
        switch (role) {
            case ROLE_STAFF: return {"Moderator", "cg"};
            case ROLE_ADMIN: return {"Admin", "co"};
            case ROLE_OWNER: return {"Owner", "cf"};
            default: return {"User", "cc"};
        }
    }

    std::string roleText(int role, bool supporter) {
        auto [name, color] = roleName(role);
        // a plain user who is a supporter just shows "Supporter"
        if (supporter && role < ROLE_STAFF) return "<cp>Supporter</c>";
        auto text = fmt::format("<{}>{}</c>", color, name);
        if (supporter) text += " <cp>Supporter</c>";
        return text;
    }

    std::string errorMessage(geode::utils::web::WebResponse const& res) {
        if (auto json = res.json(); json && (*json)["error"].isString()) return (*json)["error"].asString().unwrap();
        return fmt::format("HTTP {}", res.code());
    }

    static auto saveFile(char const* name) {
        auto dir = geode::dirs::getModsSaveDir() / geode::Mod::get()->getID();
        (void)geode::utils::file::createDirectoryAll(dir);
        return dir / name;
    }

    static matjson::Value infoToJson(GuideInfo const& g) {
        return matjson::makeObject({
            {"id", g.id},
            {"title", g.title},
            {"description", g.description},
            {"emote", g.emote},
            {"accountId", g.accountId},
            {"username", g.username},
            {"rating", g.rating},
            {"ratingCount", g.ratingCount},
        });
    }

    static GuideInfo infoFromJson(matjson::Value const& v) {
        GuideInfo g;
        g.id = static_cast<int>(v["id"].asInt().unwrapOr(0));
        g.title = v["title"].asString().unwrapOr("");
        g.description = v["description"].asString().unwrapOr("");
        g.emote = v["emote"].asString().unwrapOr("");
        g.accountId = static_cast<int>(v["accountId"].asInt().unwrapOr(0));
        g.username = v["username"].asString().unwrapOr("");
        g.rating = static_cast<float>(v["rating"].asDouble().unwrapOr(0.0));
        g.ratingCount = static_cast<int>(v["ratingCount"].asInt().unwrapOr(0));
        return g;
    }

    std::vector<GuideInfo> savedGuides() {
        std::vector<GuideInfo> out;
        auto json = geode::utils::file::readJson(saveFile("saved_guides.json"));
        if (!json || !json.unwrap().isArray()) return out;
        for (auto const& v : json.unwrap()) {
            auto g = infoFromJson(v);
            if (g.id > 0) out.push_back(std::move(g));
        }
        return out;
    }

    bool isGuideSaved(int id) {
        for (auto const& g : savedGuides()) if (g.id == id) return true;
        return false;
    }

    void setGuideSaved(GuideInfo const& info, bool saved) {
        auto list = savedGuides();
        std::erase_if(list, [&](GuideInfo const& g) { return g.id == info.id; });
        if (saved) list.insert(list.begin(), info);  // newest first
        auto arr = matjson::Value::array();
        for (auto const& g : list) arr.push(infoToJson(g));
        if (auto res = geode::utils::file::writeString(saveFile("saved_guides.json"), arr.dump()); !res) {
            geode::log::error("Failed to write saved guides: {}", res.unwrapErr());
        }
    }

    std::optional<GuideDraft> loadDraft() {
        auto json = geode::utils::file::readJson(saveFile("draft_guide.json"));
        if (!json) return std::nullopt;
        auto const& v = json.unwrap();
        GuideDraft d;
        d.title = v["title"].asString().unwrapOr("");
        d.description = v["description"].asString().unwrapOr("");
        d.emote = v["emote"].asString().unwrapOr("");
        for (auto const& p : v["pages"]) d.pages.push_back(p.asString().unwrapOr(""));
        return d;
    }

    void saveDraft(GuideDraft const& d) {
        auto pages = matjson::Value::array();
        for (auto const& p : d.pages) pages.push(p);
        auto json = matjson::makeObject({
            {"title", d.title},
            {"description", d.description},
            {"emote", d.emote},
            {"pages", pages},
        });
        if (auto res = geode::utils::file::writeString(saveFile("draft_guide.json"), json.dump()); !res) {
            geode::log::error("Failed to write guide draft: {}", res.unwrapErr());
        }
    }

    void clearDraft() {
        (void)asp::fs::remove(saveFile("draft_guide.json"));
    }
}
