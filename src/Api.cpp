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
            case ROLE_ADMIN: return {"Admin", "cr"};
            case ROLE_OWNER: return {"Owner", "co"};
            default: return {"User", "cw"};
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
}
