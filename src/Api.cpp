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

    static TutorialInfo parseInfo(matjson::Value const& v) {
        TutorialInfo t;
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

    Result<TutorialListPage> parseTutorialList(web::WebResponse const& res) {
        GEODE_UNWRAP_INTO(auto json, checkedJson(res));
        if (!json.isObject() || !json["tutorials"].isArray()) return Err("Invalid response from server");
        TutorialListPage out;
        for (auto const& v : json["tutorials"]) out.tutorials.push_back(parseInfo(v));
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

    Result<Tutorial> parseTutorial(web::WebResponse const& res) {
        GEODE_UNWRAP_INTO(auto json, checkedJson(res));
        if (!json.isObject()) return Err("Invalid response from server");
        Tutorial t;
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
}
