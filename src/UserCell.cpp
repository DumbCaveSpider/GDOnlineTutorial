#include "UserCell.hpp"
#include <cue/PlayerIcon.hpp>

UserCell* UserCell::create(api::UserInfo const& user, std::function<void()> onManage) {
    auto ret = new UserCell();
    if (ret && ret->init(user, std::move(onManage))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool UserCell::init(api::UserInfo const& user, std::function<void()> onManage) {
    if (!CCLayer::init()) return false;
    this->setContentSize({350.f, 45.f});

    auto icon = cue::PlayerIcon::create(IconType::Cube, user.icon.id, user.icon.color1, user.icon.color2, user.icon.glowColor);
    icon->setScale(0.8f);
    this->addChildAtPosition(icon, Anchor::Left, {25.f, 0.f}, false);

    int accountId = user.accountId;
    auto nameBtn = Button::createWithLabel(user.username.empty() ? "-" : user.username, "goldFont.fnt", [accountId](auto) {
        if (accountId > 0) ProfilePage::create(accountId, false)->show();
    });
    nameBtn->setScale(0.7f);
    nameBtn->setAnchorPoint({0.f, 0.5f});
    this->addChildAtPosition(nameBtn, Anchor::Left, {50.f, 6.f}, false);

    auto roleLabel = Label::createRich(api::roleText(user.role, user.supporter), "bigFont.fnt");
    roleLabel->setScale(0.3f);
    roleLabel->setAnchorPoint({0.f, 0.5f});
    this->addChildAtPosition(roleLabel, Anchor::Left, {50.f, -9.f}, false);

    auto count = Label::create(
        fmt::format("{} {}", user.guideCount, user.guideCount == 1 ? "guide" : "guides"), "bigFont.fnt");
    count->setScale(0.4f);
    count->setAnchorPoint({1.f, 0.5f});
    this->addChildAtPosition(count, Anchor::Right, {-50.f, 0.f}, false);

    // opens onManage when given (admin), otherwise the player's profile
    auto settingBtn = Button::createWithSpriteFrameName("accountBtn_settings_001.png", [accountId, onManage = std::move(onManage)](auto) {
        if (onManage) return onManage();
        if (accountId > 0) ProfilePage::create(accountId, true)->show();
    });
    settingBtn->setScale(0.7f);
    this->addChildAtPosition(settingBtn, Anchor::Right, {-25.f, 0.f}, false);

    return true;
}
