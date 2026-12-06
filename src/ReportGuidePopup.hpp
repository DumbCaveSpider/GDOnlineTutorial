#pragma once
#include <Geode/Geode.hpp>

using namespace geode::prelude;

/// Lets the player report a guide that breaks the rules. The report is sent to the server,
/// which stores it and forwards it to the moderators.
class ReportGuidePopup : public Popup {
protected:
    int m_guideId = 0;
    TextInput* m_reasonInput = nullptr;
    Button* m_submitBtn = nullptr;
    Ref<ProcessPopup> m_process;
    async::TaskHolder<Result<std::string>> m_authTask;
    async::TaskHolder<web::WebResponse> m_submitTask;

    bool init(int guideId, std::string const& title);
    void onSubmit();
    void submit(std::string reason);
    void finish(bool ok, std::string const& error = "");

public:
    static ReportGuidePopup* create(int guideId, std::string const& title);
};
