#include "Api.hpp"

using namespace geode::prelude;

namespace api {
    std::string baseUrl() {
        return "https://gdtutorial.arcticwoof.xyz";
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
        return t;
    }

    Result<std::vector<TutorialInfo>> parseTutorialList(web::WebResponse const& res) {
        GEODE_UNWRAP_INTO(auto json, checkedJson(res));
        if (!json.isArray()) return Err("Invalid response from server");
        std::vector<TutorialInfo> out;
        for (auto const& v : json) out.push_back(parseInfo(v));
        return Ok(std::move(out));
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
