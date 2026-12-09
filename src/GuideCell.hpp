#pragma once
#include <Geode/Geode.hpp>

using namespace geode::prelude;

/// Which buttons a GuideCell shows.
enum class GuideCellState {
    Public,   // View (+ star rating at the top right)
    Admin,    // Edit + Delete
    Pending,  // View + Approve + Reject
    Report,   // View + Dismiss + Delete, plus who reported it and why (taller cell)
    MyPending,  // View + Delete, plus a "Pending" tag at the bottom left (the user's own unapproved guide)
};

/// Extra info shown by GuideCellState::Report cells.
struct GuideCellReport {
    std::string reporterUsername;
    int reporterId = 0;
    std::string reason;
};

struct GuideCellCallbacks {
    std::function<void()> onView;     // Public, Pending
    std::function<void()> onEdit;     // Admin
    std::function<void()> onDelete;   // Admin, MyPending
    std::function<void()> onApprove;  // Pending
    std::function<void()> onReject;   // Pending
    std::function<void()> onDismiss;  // Report
};

class GuideCell : public CCLayer {
public:
    static GuideCell* create(GuideCellState state, CCSprite* icon, std::string title, std::string description,
        std::string username = "", int accountId = 0, GuideCellCallbacks callbacks = {}, float rating = -1.f,
        std::optional<GuideCellReport> report = std::nullopt, float width = 350.f);

private:
    bool init(GuideCellState state, CCSprite* icon, std::string title, std::string description,
        std::string username, int accountId, GuideCellCallbacks callbacks, float rating, std::optional<GuideCellReport> report, float width);
};
