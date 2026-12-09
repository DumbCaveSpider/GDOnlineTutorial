#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include "Api.hpp"

using namespace geode::prelude;

enum class CreateGuideMode {
    Create,  // POST /uploadGuide
    Edit,    // POST /editGuide?id=N
};

class CreateGuidePopup : public Popup, public EmotePickerDelegate {
protected:
    CreateGuideMode m_mode = CreateGuideMode::Create;
    int m_editId = 0;
    bool m_backToPending = false;  // Edit mode: saving re-submits for review
    std::string m_token;
    std::function<void()> m_onSubmitted;

    std::string m_emote;
    std::vector<std::string> m_pages;
    size_t m_page = 0;

    Button* m_emoteBtn = nullptr;
    EmotePickerPopup* m_emotePicker = nullptr;
    TextInput* m_titleInput = nullptr;
    TextInput* m_descInput = nullptr;
    TextInput* m_pageInput = nullptr;
    Label* m_pageLabel = nullptr;
    Button* m_prevBtn = nullptr;
    Button* m_nextBtn = nullptr;
    Button* m_submitBtn = nullptr;
    Button* m_deleteBtn = nullptr;  // Edit mode only
    async::TaskHolder<web::WebResponse> m_submitListener;
    bool m_forceClose = false;
    std::optional<api::GuideDraft> m_draft;  // Create mode: resumed draft

    bool init(CreateGuideMode mode, std::string token, std::function<void()> onSubmitted, api::Guide const* existing);
    void updateEmoteButton();
    void showPage(size_t index);
    void onAddPage();
    void onRemovePage();
    void onPreview();
    void onSubmit();
    void submit();
    void onDelete();
    void deleteGuide();

    // EmotePickerDelegate
    void emotePicked(EmotePickerPopup* picker, EmoteDef const* def) override;
    void emotePickerClosed(EmotePickerPopup* picker) override;

public:
    static CreateGuidePopup* create(std::string token, std::function<void()> onSubmitted = nullptr, std::optional<api::GuideDraft> draft = std::nullopt);
    static CreateGuidePopup* createEdit(std::string token, api::Guide const& guide, std::function<void()> onSaved = nullptr, bool backToPending = false);
    void onClose(CCObject* sender) override;
};
