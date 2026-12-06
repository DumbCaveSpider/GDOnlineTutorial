#include <Geode/Geode.hpp>
#include <cue/ListNode.hpp>

using namespace geode::prelude;

class ImprovedTutorialPopup : public Popup {
protected:
    bool init();
    cue::ListNode* m_list;

public:
    static ImprovedTutorialPopup* create();
};