#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Toggler.hpp>

using namespace geode::prelude;

enum class GuideSort {
    Recent,
    Oldest,
    HighestRating,
    LowestRating,
    Stars5,
    Stars4,
    Stars3,
    Stars2,
    Stars1,
    NoStars,
};

/// Value sent to the server as ?sort=
char const* guideSortQuery(GuideSort sort);

/// Radio list of sort options: ordering on the left column, star filters on the right.
class SortGuidePopup : public Popup {
protected:
    GuideSort m_selected = GuideSort::Recent;
    std::vector<std::pair<GuideSort, Toggler*>> m_togglers;
    std::function<void(GuideSort)> m_onSelect;

    bool init(GuideSort current, std::function<void(GuideSort)> onSelect);
    void select(GuideSort sort);

public:
    static SortGuidePopup* create(GuideSort current, std::function<void(GuideSort)> onSelect);
};
