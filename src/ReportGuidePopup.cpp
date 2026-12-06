#include "ReportGuidePopup.hpp"
#include "Api.hpp"
#include <dankmeme.argon/argon.hpp>

static constexpr size_t MAX_REASON = 500;  // matches the server limit

ReportGuidePopup* ReportGuidePopup::create(int guideId, std::string const& title) {
    auto ret = new ReportGuidePopup();
    if (ret && ret->init(guideId, title)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool ReportGuidePopup::init(int guideId, std::string const& title) {
    if (!Popup::init(340.f, 230.f)) return false;
    m_guideId = guideId;

    this->setTitle("Report Guide");
    addSideArt(m_mainLayer, SideArt::All, SideArtStyle::PopupGold, false);

    auto guideLabel = Label::create(title.empty() ? "Untitled Guide" : title, "bigFont.fnt");
    guideLabel->setLimitLabelWidth(300.f, 0.6f, 0.1f);
    m_mainLayer->addChildAtPosition(guideLabel, Anchor::Top, {0.f, -45.f}, false);

    m_reasonInput = TextInput::createMultiline({300.f, 90.f}, "Describe the issue with this guide...", "chatFont.fnt");
    m_reasonInput->setCommonFilter(CommonFilter::Any);
    m_reasonInput->setMaxCharCount(MAX_REASON);
    m_reasonInput->setLabel("Reason of Report");
    m_mainLayer->addChildAtPosition(m_reasonInput, Anchor::Center, {0.f, -12.f}, false);

    m_submitBtn = Button::createWithNode(
        ButtonSprite::create("Submit", "goldFont.fnt", "GJ_button_06.png", .8f),
        [this](auto) { this->onSubmit(); });
    m_buttonMenu->addChildAtPosition(m_submitBtn, Anchor::Bottom, {0.f, 25.f}, false);

    return true;
}

void ReportGuidePopup::onSubmit() {
    if (m_process) return;
    auto reason = std::string(string::trim(m_reasonInput->getString()));
    if (reason.empty()) {
        Notification::create("Please enter a reason for your report.", NotificationIcon::Error)->show();
        return;
    }

    createQuickPopup(
        "Confirm Report",
        "Are you sure you want to report this guide?\n"
        "<cr>Abusing or improperly using reports may get you blacklisted.</c>",
        "Cancel", "Report",
        [self = Ref(this), reason = std::move(reason)](auto, bool confirmed) {
            if (confirmed) self->submit(reason);
        });
}

void ReportGuidePopup::submit(std::string reason) {
    auto process = ProcessPopup::create("Submitting report...");
    process->setCloseCallback([this](ProcessPopup* process, ProcessPopup::State state) {
        if (state == ProcessPopup::State::Ongoing) {
            m_authTask.cancel();
            m_submitTask.cancel();
        }
        m_process = nullptr;
        process->removeFromParent();
    });
    process->show();
    m_process = process;

    m_authTask.spawn(argon::startAuth(), [this, reason = std::move(reason)](Result<std::string> res) {
        if (res.isErr()) return this->finish(false, fmt::format("Argon authentication failed:\n{}", res.unwrapErr()));

        auto req = web::WebRequest();
        req.header("Authorization", "Bearer " + res.unwrap());
        req.bodyJSON(matjson::makeObject({{"id", m_guideId}, {"reason", reason}}));
        m_submitTask.spawn(req.post(api::baseUrl() + "/reportGuide"), [this](web::WebResponse res) {
            if (!res.ok()) {
                auto err = res.json().andThen([](auto j) { return j["error"].asString(); }).unwrapOr(fmt::format("HTTP {}", res.code()));
                return this->finish(false, err);
            }
            this->finish(true);
        });
    });
}

void ReportGuidePopup::finish(bool ok, std::string const& error) {
    if (!m_process) return;
    if (!ok) {
        m_process->setFailure(error);
        return;
    }
    // success: the process popup stays open with the message, and the report popup closes behind it
    m_process->setSuccess("Report submitted. Thank you!");
    m_submitBtn->setEnabled(false);
    this->onClose(nullptr);
}
