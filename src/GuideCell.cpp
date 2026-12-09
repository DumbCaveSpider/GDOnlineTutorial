#include <Geode/Geode.hpp>
#include "GuideCell.hpp"
#include "Api.hpp"
#include "GuideRating.hpp"

using namespace geode::prelude;

GuideCell* GuideCell::create(GuideCellState state, CCSprite* icon, std::string title, std::string description, std::string username, int accountId, GuideCellCallbacks callbacks, float rating, std::optional<GuideCellReport> report, float width) {
    auto ret = new GuideCell();
    if (ret && ret->init(state, icon, std::move(title), std::move(description), std::move(username), accountId, std::move(callbacks), rating, std::move(report), width)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool GuideCell::init(GuideCellState state, CCSprite* icon, std::string title, std::string description, std::string username, int accountId, GuideCellCallbacks callbacks, float rating, std::optional<GuideCellReport> report, float width) {
    if (!CCLayer::init()) return false;
    constexpr float REPORT_STRIP = 60.f;
    bool showReport = state == GuideCellState::Report && report.has_value();
    this->setContentSize({width, showReport ? 90.f + REPORT_STRIP : 90.f});

    auto lazy = typeinfo_cast<LazySprite*>(icon);
    if (!icon || (lazy && !lazy->isLoaded())) icon = api::createEmoteSprite(api::DEFAULT_EMOTE);
    bool hasIcon = icon != nullptr;
    if (hasIcon) {
        auto iconBox = CCNode::create();
        iconBox->setContentSize({25.f, 25.f});
        iconBox->setAnchorPoint({0.f, 0.5f});

        auto iconSize = icon->getContentSize();
        float maxDim = std::max(iconSize.width, iconSize.height);
        if (maxDim > 0.f) icon->setScale(25.f / maxDim);
        iconBox->addChildAtPosition(icon, Anchor::Center, CCPointZero, false);

        this->addChildAtPosition(iconBox, Anchor::TopLeft, {10.f, -20.f}, false);
    }

    // title
    auto label = Label::createRich(title, "bigFont.fnt");
    label->setAnchorPoint({0.f, 0.5f});
    if (accountId == 7689052) label->setColor({0, 255, 255});
    label->setLimitLabelWidth(width - (hasIcon ? 150.f : 110.f), 0.75f, 0.1f);
    this->addChildAtPosition(label, Anchor::TopLeft, {hasIcon ? 45.f : 10.f, -15.f}, false);

    // author
    if (!username.empty()) {
        auto authorBtn = Button::createWithLabel(fmt::format("By {}", username), "goldFont.fnt", [accountId](auto) {
            if (accountId > 0) ProfilePage::create(accountId, false)->show();
        });
        authorBtn->setScale(0.5f);
        authorBtn->setAnchorPoint({0.f, 0.5f});
        //if (accountId == 7689052) authorBtn->setColor({255, 0, 255});
        this->addChildAtPosition(authorBtn, Anchor::TopLeft, {hasIcon ? 45.f : 10.f, -32.f}, false);
    }

    // description
    auto desc = Label::createRich(description, "chatFont.fnt");
    desc->setAnchorPoint({0.f, 1.f});
    desc->setFitBox({width - 100.f, 48.f}, .75f);
    this->addChildAtPosition(desc, Anchor::TopLeft, {10.f, -40.f}, false);

    //description shadow
    auto descShadow = Label::createRich(description, "chatFont.fnt");
    descShadow->setAnchorPoint({0.f, 1.f});
    descShadow->setFitBox({width - 100.f, 48.f}, .75f);
    descShadow->setColor({0, 0, 0});
    descShadow->setOpacity(100);
    descShadow->setZOrder(-1);
    this->addChildAtPosition(descShadow, Anchor::TopLeft, {11.f, -41.f}, false);

    // action buttons, stacked top to bottom
    auto btnMenu = CCMenu::create();
    btnMenu->setContentSize({70.f, 80.f});
    btnMenu->setAnchorPoint({0.5f, 1.f});
    btnMenu->setPositionY(btnMenu->getPositionY() + 25.f);
    btnMenu->setLayout(ColumnLayout::create()
            ->setGap(4.f)
            ->setAxisReverse(true)
            ->setCrossAxisOverflow(false)
            ->setAxisAlignment(AxisAlignment::End));

    auto makeBtn = [btnMenu](char const* text, char const* bg, std::function<void()> cb) {
        auto btn = Button::createWithNode(ButtonSprite::create(text, 80.f, true, "bigFont.fnt", bg, 0.f, .6f), [cb](auto) {
            if (cb) cb();
        });
        btnMenu->addChild(btn);
    };

    switch (state) {
        case GuideCellState::Public:
            makeBtn("View", "GJ_button_01.png", callbacks.onView);
            break;
        case GuideCellState::Admin:
            makeBtn("Delete", "GJ_button_06.png", callbacks.onDelete);
            makeBtn("Edit", "GJ_button_04.png", callbacks.onEdit);
            makeBtn("View", "GJ_button_01.png", callbacks.onView);
            break;
        case GuideCellState::Pending:
            makeBtn("Approve", "GJ_button_02.png", callbacks.onApprove);
            makeBtn("Reject", "GJ_button_06.png", callbacks.onReject);
            makeBtn("View", "GJ_button_01.png", callbacks.onView);
            break;
        case GuideCellState::MyPending:
            makeBtn("Delete", "GJ_button_06.png", callbacks.onDelete);
            makeBtn("View", "GJ_button_01.png", callbacks.onView);
            break;
        case GuideCellState::Report:
            makeBtn("Delete", "GJ_button_06.png", callbacks.onDelete);
            makeBtn("Dismiss", "GJ_button_04.png", callbacks.onDismiss);
            makeBtn("View", "GJ_button_01.png", callbacks.onView);
            break;
    }
    btnMenu->updateLayout();

    if (showReport) {
        auto strip = NineSlice::create("square02_001.png");
        strip->setContentSize({this->getContentSize().width - 10.f, REPORT_STRIP});
        strip->ignoreAnchorPointForPosition(false);
        strip->setOpacity(100);
        strip->setAnchorPoint({0.5f, 0.f});
        this->addChildAtPosition(strip, Anchor::Bottom, {0.f, 4.f}, false);

        int reporterId = report->reporterId;
        auto name = report->reporterUsername.empty() ? fmt::format("#{}", reporterId) : report->reporterUsername;
        auto reporterBtn = Button::createWithLabel(fmt::format("Reported by {}", name), "goldFont.fnt", [reporterId](auto) {
            if (reporterId > 0) ProfilePage::create(reporterId, false)->show();
        });
        reporterBtn->setScale(0.5f);
        reporterBtn->setAnchorPoint({0.f, 0.5f});
        this->addChildAtPosition(reporterBtn, Anchor::BottomLeft, {16.f, REPORT_STRIP - 12.f}, false);

        auto reason = Label::createRich(report->reason, "chatFont.fnt");
        reason->setAnchorPoint({0.f, 1.f});
        reason->setFitBox({width - 40.f, 26.f}, .6f);
        this->addChildAtPosition(reason, Anchor::BottomLeft, {16.f, REPORT_STRIP - 20.f}, false);
    }

    if (state == GuideCellState::MyPending) {
        auto tag = Label::create("Pending", "goldFont.fnt");
        tag->setScale(0.45f);
        tag->setColor({255, 165, 75});
        tag->setAnchorPoint({1.f, 0.f});
        this->addChildAtPosition(tag, Anchor::BottomRight, {-5.f, 4.f}, false);
    }

    if (state == GuideCellState::Public && rating >= 0.f) {
        auto stars = GuideRating::create(rating, 0, false);
        stars->setScale(0.6f);
        stars->setAnchorPoint({1.f, 0.5f});
        this->addChildAtPosition(stars, Anchor::TopRight, {-8.f, -12.f}, false);
    }
    this->addChildAtPosition(btnMenu, Anchor::TopRight, {-40.f, state == GuideCellState::Public ? -20.f : -5.f}, false);

    return true;
}