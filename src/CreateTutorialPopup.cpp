#include "CreateTutorialPopup.hpp"
#include "CustomTutorialPopup.hpp"
#include "Api.hpp"
#include <dankmeme.argon/argon.hpp>

using namespace geode::prelude;

static constexpr size_t MAX_TITLE = 64;
static constexpr size_t MAX_DESC = 300;
static constexpr size_t MAX_PAGES = 50;
static constexpr size_t MAX_PAGE_SIZE = 64 * 1024;

CreateTutorialPopup* CreateTutorialPopup::create(std::string token, std::function<void()> onSubmitted) {
    auto ret = new CreateTutorialPopup();
    if (ret && ret->init(std::move(token), std::move(onSubmitted))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool CreateTutorialPopup::init(std::string token, std::function<void()> onSubmitted) {
    if (!Popup::init(420.f, 280.f, "GJ_square02.png")) return false;
    m_token = std::move(token);
    m_onSubmitted = std::move(onSubmitted);
    m_pages.push_back("");

    this->setTitle("Create Tutorial");
    m_title->setFont("bigFont.fnt");
    addSideArt(m_mainLayer, SideArt::All, SideArtStyle::PopupGold, false);

    m_emoteBtn = Button::createWithNode(CCNode::create(), [this](auto) {
        m_emotePicker = EmotePickerPopup::togglePicker(m_emotePicker, this, m_emoteBtn);
    });
    m_emoteBtn->setScale(0.8f);
    m_mainLayer->addChildAtPosition(m_emoteBtn, Anchor::TopRight, {-150.f, -60.f}, false);
    this->updateEmoteButton();

    // preview
    auto previewBtn = Button::createWithNode(ButtonSprite::create("Preview", "goldFont.fnt", "GJ_button_03.png", 1.f), [this](auto) {
        this->onPreview();
    });
    previewBtn->setScale(0.8f);
    m_mainLayer->addChildAtPosition(previewBtn, Anchor::TopRight, {-70.f, -60.f}, false);

    // title
    m_titleInput = TextInput::create(220.f, "Tutorial Title", "bigFont.fnt");
    m_titleInput->setCommonFilter(CommonFilter::Any);
    m_titleInput->setDisplayEmojis(true);
    m_titleInput->setMaxCharCount(MAX_TITLE);
    m_mainLayer->addChildAtPosition(m_titleInput, Anchor::Top, {-80.f, -60.f}, false);

    // description
    m_descInput = TextInput::createMultiline({380.f, 40.f}, "Description", "chatFont.fnt");
    m_descInput->setCommonFilter(CommonFilter::Any);
    m_descInput->setMaxCharCount(MAX_DESC);
    m_mainLayer->addChildAtPosition(m_descInput, Anchor::Top, {0.f, -105.f}, false);

    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    prevSpr->setScale(0.7f);
    m_prevBtn = Button::createWithNode(prevSpr, [this](auto) {
        if (m_page > 0) this->showPage(m_page - 1);
    });
    m_mainLayer->addChildAtPosition(m_prevBtn, Anchor::Left, {20.f, -40.f}, false);

    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setScale(0.7f);
    nextSpr->setFlipX(true);
    m_nextBtn = Button::createWithNode(nextSpr, [this](auto) {
        this->showPage(m_page + 1);
    });
    m_mainLayer->addChildAtPosition(m_nextBtn, Anchor::Right, {-20.f, -40.f}, false);

    auto addBtn = Button::createWithLabel("+", "bigFont.fnt", [this](auto) {
        this->onAddPage();
    });
    addBtn->setColor({0, 255, 0});
    m_mainLayer->addChildAtPosition(addBtn, Anchor::Right, {-20.f, -70.f}, false);
    auto removeBtn = Button::createWithLabel("-", "bigFont.fnt", [this](auto) {
        this->onRemovePage();
    });
    removeBtn->setColor({255, 0, 0});
    m_mainLayer->addChildAtPosition(removeBtn, Anchor::Left, {20.f, -70.f}, false);
    // page content (markdown)
    m_pageInput = TextInput::createMultiline({350.f, 85.f}, "Page content (Markdown Support)", "chatFont.fnt");
    m_pageInput->setCommonFilter(CommonFilter::Any);
    m_pageInput->setMaxCharCount(MAX_PAGE_SIZE);
    m_pageInput->setCallback([this](std::string const& text) {
        if (m_page < m_pages.size()) m_pages[m_page] = text;
    });
    m_mainLayer->addChildAtPosition(m_pageInput, Anchor::Center, {0.f, -40.f}, false);

    // page navigation
    m_pageLabel = Label::create("", "goldFont.fnt");
    m_pageLabel->setScale(0.5f);
    m_mainLayer->addChildAtPosition(m_pageLabel, Anchor::Bottom, {0.f, 50.f}, false);

    // add/remove page, preview, submit
    auto menu = CCMenu::create();
    menu->setContentSize({400.f, 30.f});
    menu->setLayout(RowLayout::create()->setGap(8.f));

    m_submitBtn = Button::createWithNode(ButtonSprite::create("Submit", "goldFont.fnt", "GJ_button_01.png", 1.f), [this](auto) {
        this->onSubmit();
    });
    menu->addChild(m_submitBtn);
    menu->updateLayout();
    m_mainLayer->addChildAtPosition(menu, Anchor::Bottom, {0.f, 22.f}, false);

    this->showPage(0);
    return true;
}

void CreateTutorialPopup::updateEmoteButton() {
    auto emote = api::createEmoteSprite(m_emote.empty() ? "particle:53" : m_emote);
    if (!emote) emote = api::createEmoteSprite("particle:53");
    CCNode* top = emote;
    if (emote)
        emote->fitToHeight(22.f, 1.f);  // fit inside the circle
    else
        top = CCSprite::createWithSpriteFrameName("d_qmark_01_001.png");

    auto circle = CircleButtonSprite::create(top, CircleBaseColor::Gray, CircleBaseSize::Medium);
    m_emoteBtn->setDisplayNode(circle);
}

void CreateTutorialPopup::emotePicked(EmotePickerPopup*, EmoteDef const* def) {
    if (!def) return;
    if (def->m_name && *def->m_name) {
        m_emote = def->m_name;
    } else {
        m_emote = fmt::format("particle:{}", def->m_particleIndex);
    }
    log::debug("Picked emote: {}", m_emote);
    this->updateEmoteButton();
}

void CreateTutorialPopup::emotePickerClosed(EmotePickerPopup*) {
    m_emotePicker = nullptr;
}

void CreateTutorialPopup::showPage(size_t index) {
    if (index >= m_pages.size()) return;
    m_page = index;
    m_pageInput->setString(m_pages[index]);
    m_pageLabel->setString(fmt::format("Page {} / {}", index + 1, m_pages.size()).c_str());
    m_prevBtn->setVisible(index > 0);
    m_nextBtn->setVisible(index + 1 < m_pages.size());
}

void CreateTutorialPopup::onAddPage() {
    if (m_pages.size() >= MAX_PAGES) {
        Notification::create(fmt::format("A tutorial can have at most {} pages", MAX_PAGES), NotificationIcon::Warning)->show();
        return;
    }
    m_pages.insert(m_pages.begin() + m_page + 1, "");
    this->showPage(m_page + 1);
}

void CreateTutorialPopup::onRemovePage() {
    if (m_pages.size() <= 1) {
        Notification::create("A tutorial needs at least one page", NotificationIcon::Warning)->show();
        return;
    }
    createQuickPopup(
        "Remove Page",
        fmt::format("Are you sure you want to <cr>delete</c> page <cy>{}</c>? This cannot be undone.", m_page + 1),
        "Cancel",
        "Delete",
        [this](auto, bool confirmed) {
            if (!confirmed || m_pages.size() <= 1) return;
            m_pages.erase(m_pages.begin() + m_page);
            this->showPage(std::min(m_page, m_pages.size() - 1));
        });
}

void CreateTutorialPopup::onPreview() {
    std::vector<api::TutorialPage> pages;
    for (size_t i = 0; i < m_pages.size(); i++) {
        pages.push_back({static_cast<int>(i), m_pages[i]});
    }
    if (auto popup = CustomTutorialPopup::createPreview(m_titleInput->getString(), std::move(pages))) {
        popup->show();
    }
}

void CreateTutorialPopup::onSubmit() {
    auto title = m_titleInput->getString();
    if (title.find_first_not_of(" \t\n") == std::string::npos) {
        Notification::create("Please enter a tutorial title", NotificationIcon::Warning)->show();
        return;
    }
    for (size_t i = 0; i < m_pages.size(); i++) {
        if (m_pages[i].find_first_not_of(" \t\n") == std::string::npos) {
            Notification::create(fmt::format("Page {} is empty", i + 1), NotificationIcon::Warning)->show();
            this->showPage(i);
            return;
        }
    }
    createQuickPopup(
        "Submit Tutorial",
        fmt::format("Submit <cy>{}</c> with <cg>{}</c> page(s)?", title, m_pages.size()),
        "Cancel",
        "Submit",
        [this](auto, bool confirmed) {
            if (confirmed) this->submit();
        });
}

void CreateTutorialPopup::submit() {
    auto pages = matjson::Value::array();
    for (auto const& p : m_pages) pages.push(p);

    auto body = matjson::makeObject({
        {"title", m_titleInput->getString()},
        {"description", m_descInput->getString()},
        {"emote", m_emote},
        {"pages", pages},
    });

    m_submitBtn->setEnabled(false);
    auto req = web::WebRequest();
    req.header("Authorization", "Bearer " + m_token);
    req.bodyJSON(body);
    m_submitListener.spawn(req.post(api::baseUrl() + "/uploadTutorial"), [this](web::WebResponse res) {
        m_submitBtn->setEnabled(true);
        if (res.ok()) {
            Notification::create("Tutorial submitted!", NotificationIcon::Success)->show();
            if (m_onSubmitted) m_onSubmitted();
            m_forceClose = true;
            this->onClose(nullptr);
            return;
        }
        if (res.code() == 401) argon::clearToken();  // token expired/invalid, re-auth next time

        std::string msg = fmt::format("HTTP {}", res.code());
        if (auto json = res.json(); json && (*json)["error"].isString()) {
            msg = (*json)["error"].asString().unwrap();
        }
        FLAlertLayer::create("Submit Failed", msg, "OK")->show();
    });
}

void CreateTutorialPopup::onClose(CCObject* sender) {
    if (!m_forceClose) {
    createQuickPopup(
        "Close",
        "Are you sure you want to close this popup? Your changes will be lost.",
        "Cancel",
        "Close",
        [this, sender](auto, bool confirmed) {
            if (confirmed) {
                if (m_emotePicker) {
                    m_emotePicker->onClose(nullptr);
                    m_emotePicker = nullptr;
                }
                Popup::onClose(sender);
            }
        });
    }
}
