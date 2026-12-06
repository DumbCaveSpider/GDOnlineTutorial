#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include "Api.hpp"

using namespace geode::prelude;

enum class CreateGuideMode {
    Create,  // POST /uploadTutorial
    Edit,    // POST /editTutorial?id=N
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
    async::TaskHolder<web::WebResponse> m_submitListener;
    bool m_forceClose = false;

    bool init(CreateGuideMode mode, std::string token, std::function<void()> onSubmitted, api::Guide const* existing);
    void updateEmoteButton();
    void showPage(size_t index);
    void onAddPage();
    void onRemovePage();
    void onPreview();
    void onSubmit();
    void submit();

    // EmotePickerDelegate
    void emotePicked(EmotePickerPopup* picker, EmoteDef const* def) override;
    void emotePickerClosed(EmotePickerPopup* picker) override;

public:
    /// @param token Argon token, already validated by the server's /auth endpoint
    /// @param onSubmitted Called after a successful upload (e.g. to refresh the list)
    static CreateGuidePopup* create(std::string token, std::function<void()> onSubmitted = nullptr);
    /// Opens the editor pre-filled with an existing guide; saving calls /editTutorial.
    /// @param backToPending true when the editor is the owner (not an admin): the server puts the guide back into review
    static CreateGuidePopup* createEdit(std::string token, api::Guide const& guide, std::function<void()> onSaved = nullptr, bool backToPending = false);
    void onClose(CCObject* sender) override;
};
