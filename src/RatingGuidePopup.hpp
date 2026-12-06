#pragma once
#include <Geode/Geode.hpp>

using namespace geode::prelude;

/// Lets the player pick 1-5 stars for a guide and submit it once.
class RatingGuidePopup : public Popup {
protected:
    int m_tutorialId = 0;
    int m_selected = 0;
    bool m_submitted = false;
    std::vector<Button*> m_starBtns;
    Button* m_submitBtn = nullptr;
    Ref<ProcessPopup> m_process;
    async::TaskHolder<Result<std::string>> m_authTask;
    async::TaskHolder<web::WebResponse> m_submitTask;
    std::function<void(int)> m_onRated;

    bool init(int tutorialId, std::string const& title, std::function<void(int)> onRated);
    void selectStars(int count);
    void onSubmit();
    void finishSubmit(bool ok, std::string const& error = "");

public:
    /// @param onRated called with the submitted star count after a successful submit
    static RatingGuidePopup* create(int tutorialId, std::string const& title, std::function<void(int)> onRated = nullptr);
    static bool hasRated(int tutorialId);
};
