#include "CreateGuidePopup.hpp"
#include "CustomGuidePopup.hpp"
#include "Api.hpp"
#include <dankmeme.argon/argon.hpp>

using namespace geode::prelude;

static constexpr size_t MAX_TITLE = 64;
static constexpr size_t MAX_DESC = 300;
static constexpr size_t MAX_PAGES = 50;
static constexpr size_t MAX_PAGE_SIZE = 64 * 1024;

CreateGuidePopup* CreateGuidePopup::create(std::string token, std::function<void()> onSubmitted, std::optional<api::GuideDraft> draft) {
    auto ret = new CreateGuidePopup();
    ret->m_draft = std::move(draft);
    if (ret && ret->init(CreateGuideMode::Create, std::move(token), std::move(onSubmitted), nullptr)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

CreateGuidePopup* CreateGuidePopup::createEdit(std::string token, api::Guide const& guide, std::function<void()> onSaved, bool backToPending) {
    auto ret = new CreateGuidePopup();
    ret->m_backToPending = backToPending;
    if (ret && ret->init(CreateGuideMode::Edit, std::move(token), std::move(onSaved), &guide)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool CreateGuidePopup::init(CreateGuideMode mode, std::string token, std::function<void()> onSubmitted, api::Guide const* existing) {
    if (!Popup::init(420.f, 280.f, "GJ_square02.png")) return false;
    m_mode = mode;
    m_token = std::move(token);
    m_onSubmitted = std::move(onSubmitted);
    bool editing = mode == CreateGuideMode::Edit && existing;
    if (editing) {
        m_editId = existing->info.id;
        m_emote = existing->info.emote;
        for (auto const& p : existing->pages) m_pages.push_back(p.content);
    }
    if (!editing && m_draft) {
        m_emote = m_draft->emote;
        m_pages = m_draft->pages;
    }
    if (m_pages.empty()) m_pages.push_back("");

    this->setTitle(editing ? "Edit Guide" : "Create Guide");
    m_title->setFont("bigFont.fnt");
    addSideArt(m_buttonMenu, SideArt::All, SideArtStyle::PopupGold, false);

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
    m_titleInput = TextInput::create(220.f, "Guide Title", "bigFont.fnt");
    m_titleInput->setCommonFilter(CommonFilter::Any);
    m_titleInput->setDisplayEmojis(true);
    m_titleInput->setMaxCharCount(MAX_TITLE);
    m_mainLayer->addChildAtPosition(m_titleInput, Anchor::Top, {-80.f, -60.f}, false);
    if (editing) m_titleInput->setString(existing->info.title);
    else if (m_draft) m_titleInput->setString(m_draft->title);

    // description
    m_descInput = TextInput::createMultiline({380.f, 40.f}, "Description", "chatFont.fnt");
    m_descInput->setCommonFilter(CommonFilter::Any);
    m_descInput->setMaxCharCount(MAX_DESC);
    m_mainLayer->addChildAtPosition(m_descInput, Anchor::Top, {0.f, -105.f}, false);
    if (editing) m_descInput->setString(existing->info.description);
    else if (m_draft) m_descInput->setString(m_draft->description);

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

    m_submitBtn = Button::createWithNode(ButtonSprite::create(editing ? "Save" : "Submit", "goldFont.fnt", "GJ_button_01.png", 1.f), [this](auto) {
        this->onSubmit();
    });
    menu->addChild(m_submitBtn);
    if (editing) {
        m_deleteBtn = Button::createWithNode(ButtonSprite::create("Delete", "goldFont.fnt", "GJ_button_06.png", 1.f), [this](auto) {
            this->onDelete();
        });
        menu->addChild(m_deleteBtn);
    }
    menu->updateLayout();
    m_mainLayer->addChildAtPosition(menu, Anchor::Bottom, {0.f, 22.f}, false);

    auto infoBtn = InfoAlertButton::create(
        "Creating Guides",
        "<cg>Create</c> or <cy>Edit</c> your own guides.\n"
        "You can use <cl>Markdown</c> formatting for your guide pages.\n"
        "You can also add an <cp>emote</c> to your guide, which will be displayed next to the <cy>title</c>.",
        0.9f);
    m_buttonMenu->addChildAtPosition(infoBtn, Anchor::TopRight, {-20.f, -20.f}, false);

    this->showPage(0);
    return true;
}

void CreateGuidePopup::updateEmoteButton() {
    auto emote = api::createEmoteSprite(m_emote);  // empty -> default "easy"
    CCNode* top = emote;
    if (emote)
        emote->fitToHeight(22.f, 1.f);  // fit inside the circle
    else
        top = CCSprite::createWithSpriteFrameName("d_qmark_01_001.png");

    auto circle = CircleButtonSprite::create(top, CircleBaseColor::Gray, CircleBaseSize::Medium);
    m_emoteBtn->setDisplayNode(circle);
}

void CreateGuidePopup::emotePicked(EmotePickerPopup*, EmoteDef const* def) {
    if (!def) return;
    if (def->m_name && *def->m_name) {
        m_emote = def->m_name;
    } else {
        m_emote = fmt::format("particle:{}", def->m_particleIndex);
    }
    log::debug("Picked emote: {}", m_emote);
    this->updateEmoteButton();
}

void CreateGuidePopup::emotePickerClosed(EmotePickerPopup*) {
    m_emotePicker = nullptr;
}

void CreateGuidePopup::showPage(size_t index) {
    if (index >= m_pages.size()) return;
    m_page = index;
    m_pageInput->setString(m_pages[index]);
    m_pageLabel->setString(fmt::format("Page {} / {}", index + 1, m_pages.size()).c_str());
    m_prevBtn->setVisible(index > 0);
    m_nextBtn->setVisible(index + 1 < m_pages.size());
}

void CreateGuidePopup::onAddPage() {
    if (m_pages.size() >= MAX_PAGES) {
        Notification::create(fmt::format("A guide can have at most {} pages", MAX_PAGES), NotificationIcon::Warning)->show();
        return;
    }
    m_pages.insert(m_pages.begin() + m_page + 1, "");
    this->showPage(m_page + 1);
}

void CreateGuidePopup::onRemovePage() {
    if (m_pages.size() <= 1) {
        Notification::create("A guide needs at least one page", NotificationIcon::Warning)->show();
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

void CreateGuidePopup::onPreview() {
    std::vector<api::GuidePage> pages;
    for (size_t i = 0; i < m_pages.size(); i++) {
        pages.push_back({static_cast<int>(i), m_pages[i]});
    }
    if (auto popup = CustomGuidePopup::createPreview(m_titleInput->getString(), std::move(pages))) {
        popup->show();
    }
}

void CreateGuidePopup::onSubmit() {
    auto title = m_titleInput->getString();
    if (title.find_first_not_of(" \t\n") == std::string::npos) {
        Notification::create("Please enter a guide title", NotificationIcon::Warning)->show();
        return;
    }
    for (size_t i = 0; i < m_pages.size(); i++) {
        if (m_pages[i].find_first_not_of(" \t\n") == std::string::npos) {
            Notification::create(fmt::format("Page {} is empty", i + 1), NotificationIcon::Warning)->show();
            this->showPage(i);
            return;
        }
    }
    bool editing = m_mode == CreateGuideMode::Edit;
    createQuickPopup(
        editing ? "Save Guide" : "Submit Guide",
        editing
            ? fmt::format("Save changes to <cy>{}</c> ({} page(s))?{}", title, m_pages.size(), m_backToPending ? "\nIt will be <co>pending</c> again until a moderator approves it." : "")
            : fmt::format("Submit <cy>{}</c> with <cg>{}</c> page(s)?\nIt will be <co>pending</c> until a moderator approves it.", title, m_pages.size()),
        "Cancel",
        editing ? "Save" : "Submit",
        [this](auto, bool confirmed) {
            if (confirmed) this->submit();
        });
}

void CreateGuidePopup::submit() {
    auto pages = matjson::Value::array();
    for (auto const& p : m_pages) pages.push(p);

    auto body = matjson::makeObject({
        {"title", m_titleInput->getString()},
        {"description", m_descInput->getString()},
        {"emote", m_emote},
        {"pages", pages},
    });

    m_submitBtn->setEnabled(false);
    bool editing = m_mode == CreateGuideMode::Edit;
    auto process = ProcessPopup::create(editing ? "Saving guide..." : "Submitting guide...");
    process->show();
    auto req = web::WebRequest();
    req.header("Authorization", "Bearer " + m_token);
    req.bodyJSON(body);
    auto url = editing ? fmt::format("{}/editGuide?id={}", api::baseUrl(), m_editId) : api::baseUrl() + "/uploadGuide";
    m_submitListener.spawn(req.post(url), [this, editing, process = Ref(process)](web::WebResponse res) {
        m_submitBtn->setEnabled(true);
        if (res.ok()) {
            process->setSuccess(editing ? (m_backToPending ? "Guide saved and sent for review!" : "Guide saved!") : "Guide submitted for review!");
            if (!editing) api::clearDraft();
            if (m_onSubmitted) m_onSubmitted();
            m_forceClose = true;
            this->onClose(nullptr);
            return;
        }
        if (res.code() == 401) argon::clearToken();  // token expired/invalid, re-auth next time
        process->setFailure(fmt::format("{}:\n{}", editing ? "Save failed" : "Submit failed", api::errorMessage(res)));
    });
}

void CreateGuidePopup::onDelete() {
    createQuickPopup(
        "Delete Guide",
        fmt::format("Are you sure you want to <cr>delete</c> <cy>{}</c>?\nThis <cr>cannot be undone</c>.", m_titleInput->getString()),
        "Cancel",
        "Delete",
        [this](auto, bool confirmed) {
            if (confirmed) this->deleteGuide();
        });
}

void CreateGuidePopup::deleteGuide() {
    m_submitBtn->setEnabled(false);
    m_deleteBtn->setEnabled(false);
    auto process = ProcessPopup::create("Deleting guide...");
    process->show();
    auto req = web::WebRequest();
    req.header("Authorization", "Bearer " + m_token);
    m_submitListener.spawn(req.send("DELETE", fmt::format("{}/deleteGuide?id={}", api::baseUrl(), m_editId)), [this, process = Ref(process)](web::WebResponse res) {
        m_submitBtn->setEnabled(true);
        m_deleteBtn->setEnabled(true);
        if (res.ok()) {
            process->setSuccess("Guide deleted");
            if (m_onSubmitted) m_onSubmitted();
            m_forceClose = true;
            this->onClose(nullptr);
            return;
        }
        if (res.code() == 401) argon::clearToken();
        process->setFailure(fmt::format("Delete failed:\n{}", api::errorMessage(res)));
    });
}

void CreateGuidePopup::onClose(CCObject* sender) {
    if (m_forceClose) {
        if (m_emotePicker) {
            m_emotePicker->onClose(nullptr);
            m_emotePicker = nullptr;
        }
        return Popup::onClose(sender);
    }
    if (m_mode == CreateGuideMode::Create) {
        // keep the unfinished guide so it can be resumed next time
        bool empty = m_titleInput->getString().empty() && m_descInput->getString().empty() &&
                     std::all_of(m_pages.begin(), m_pages.end(), [](auto const& p) { return p.empty(); });
        if (empty) {
            api::clearDraft();
        } else {
            api::saveDraft({m_titleInput->getString(), m_descInput->getString(), m_emote, m_pages});
            Notification::create("Unfinished guide saved", NotificationIcon::Info)->show();
        }
        m_forceClose = true;
        return this->onClose(sender);
    }
    {
        createQuickPopup(
            "Unsaved Changes",
            "Are you sure you want to <cr>close this popup</c>?\n<cy>Your changes will be lost</c>.",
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
