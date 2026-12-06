#pragma once
#include <Geode/Geode.hpp>

using namespace geode::prelude;

/// Which buttons a TutorialCell shows.
enum class TutorialCellState {
    Public,   // View (+ star rating at the top right)
    Admin,    // Edit + Delete
    Pending,  // View + Approve + Reject
};

struct TutorialCellCallbacks {
    std::function<void()> onView;     // Public, Pending
    std::function<void()> onEdit;     // Admin
    std::function<void()> onDelete;   // Admin
    std::function<void()> onApprove;  // Pending
    std::function<void()> onReject;   // Pending
};

class TutorialCell : public CCLayer {
public:
    static TutorialCell* create(TutorialCellState state, CCSprite* icon, std::string title, std::string description,
        std::string username = "", int accountId = 0, TutorialCellCallbacks callbacks = {}, float rating = -1.f);

private:
    bool init(TutorialCellState state, CCSprite* icon, std::string title, std::string description,
        std::string username, int accountId, TutorialCellCallbacks callbacks, float rating);
};
