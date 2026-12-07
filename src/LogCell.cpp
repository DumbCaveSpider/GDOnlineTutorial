#include "LogCell.hpp"

LogCell* LogCell::create(api::LogEntry const& entry) {
    auto ret = new LogCell();
    if (ret && ret->init(entry)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

// verb and color tag for an action
static std::pair<char const*, char const*> actionText(std::string const& action) {
    if (action == "create") return {"created", "cg"};
    if (action == "edit") return {"edited", "cy"};
    if (action == "delete") return {"deleted", "cr"};
    if (action == "approve") return {"approved", "cg"};
    if (action == "reject") return {"rejected", "cr"};
    if (action == "report") return {"reported", "co"};
    if (action == "dismiss_report") return {"dismissed a report on", "cl"};
    if (action == "set_role") return {"changed the role of", "cp"};
    if (action == "set_bans") return {"changed the blacklist of", "cr"};
    return {"did something to", "cw"};
}

// a user-written string can't break out of its color tag
static std::string stripTags(std::string s) {
    std::replace(s.begin(), s.end(), '<', '(');
    std::replace(s.begin(), s.end(), '>', ')');
    return s;
}

bool LogCell::init(api::LogEntry const& e) {
    if (!CCLayer::init()) return false;
    this->setContentSize({350.f, 45.f});

    auto [verb, color] = actionText(e.action);
    auto actor = stripTags(e.actorUsername.empty() ? "-" : e.actorUsername);
    std::string line;
    bool userAction = e.action == "set_role" || e.action == "set_bans";
    if (userAction) {
        line = fmt::format("<cg>{}</c> <{}>{}</c> <cy>{}</c>", actor, color, verb, stripTags(e.targetUsername));
    } else {
        line = fmt::format("<cg>{}</c> <{}>{}</c> <cy>#{} {}</c>", actor, color, verb, e.guideId, stripTags(e.guideTitle));
        if (!e.targetUsername.empty() && e.targetId != e.actorId && e.action != "dismiss_report") {
            line += fmt::format(" by <cg>{}</c>", stripTags(e.targetUsername));
        }
    }

    auto main = Label::createRich(line, "bigFont.fnt");
    main->setAnchorPoint({0.f, 0.5f});
    main->setLimitLabelWidth(330.f, 0.35f, 0.1f);
    this->addChildAtPosition(main, Anchor::Left, {10.f, 8.f}, false);

    auto sub = e.createdAt;
    if (!e.details.empty()) sub += "  -  " + e.details;
    auto subLabel = Label::create(sub, "chatFont.fnt");
    subLabel->setAnchorPoint({0.f, 0.5f});
    subLabel->setLimitLabelWidth(330.f, 0.55f, 0.1f);
    subLabel->setOpacity(180);
    this->addChildAtPosition(subLabel, Anchor::Left, {10.f, -9.f}, false);

    return true;
}
