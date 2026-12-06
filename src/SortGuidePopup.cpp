#include "SortGuidePopup.hpp"

char const* guideSortQuery(GuideSort sort) {
    switch (sort) {
        case GuideSort::Recent: return "recent";
        case GuideSort::Oldest: return "oldest";
        case GuideSort::HighestRating: return "highest";
        case GuideSort::LowestRating: return "lowest";
        case GuideSort::Stars5: return "stars5";
        case GuideSort::Stars4: return "stars4";
        case GuideSort::Stars3: return "stars3";
        case GuideSort::Stars2: return "stars2";
        case GuideSort::Stars1: return "stars1";
        case GuideSort::NoStars: return "nostars";
    }
    return "recent";
}

SortGuidePopup* SortGuidePopup::create(GuideSort current, std::function<void(GuideSort)> onSelect) {
    auto ret = new SortGuidePopup();
    if (ret && ret->init(current, std::move(onSelect))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool SortGuidePopup::init(GuideSort current, std::function<void(GuideSort)> onSelect) {
    if (!Popup::init(320.f, 230.f)) return false;
    m_selected = current;
    m_onSelect = std::move(onSelect);
    this->setTitle("Sort Guides");
    addSideArt(m_mainLayer, SideArt::All, SideArtStyle::PopupGold, false);

    struct Option {
        GuideSort sort;
        char const* name;
    };
    std::vector<Option> left = {
        {GuideSort::Recent, "Recent"},
        {GuideSort::Oldest, "Oldest"},
        {GuideSort::HighestRating, "Highest Rating"},
        {GuideSort::LowestRating, "Lowest Rating"},
    };
    std::vector<Option> right = {
        {GuideSort::Stars5, "5 Stars"},
        {GuideSort::Stars4, "4 Stars"},
        {GuideSort::Stars3, "3 Stars"},
        {GuideSort::Stars2, "2 Stars"},
        {GuideSort::Stars1, "1 Star"},
        {GuideSort::NoStars, "No Stars"},
    };

    constexpr float rowH = 28.f;
    constexpr float colW = 150.f;
    auto menu = CCMenu::create();
    menu->setContentSize({colW * 2.f, rowH * 6.f});

    auto addColumn = [&](std::vector<Option> const& opts, float x) {
        float y = menu->getContentHeight() - rowH / 2.f;
        for (auto const& opt : opts) {
            auto sort = opt.sort;
            auto toggler = Toggler::createWithStandardSprites(0.7f, [this, sort](Toggler* t, bool on) {
                this->select(sort);
            });
            toggler->setToggled(sort == m_selected);
            toggler->setPosition({x + 12.f, y});
            menu->addChild(toggler);
            m_togglers.push_back({sort, toggler});

            auto label = Label::create(opt.name, "bigFont.fnt");
            label->setAnchorPoint({0.f, 0.5f});
            label->setLimitLabelWidth(colW - 40.f, 0.4f, 0.1f);
            label->setPosition({x + 30.f, y});
            menu->addChild(label);
            y -= rowH;
        }
    };
    addColumn(left, 0.f);
    addColumn(right, colW);

    // hacky way to center the menu
    m_mainLayer->addChildAtPosition(menu, Anchor::Center, {-colW + 15.f, -rowH * 3.f - 10.f}, false);
    return true;
}

void SortGuidePopup::select(GuideSort sort) {
    for (auto& [s, toggler] : m_togglers) toggler->setToggled(s == sort);
    if (sort == m_selected) return;
    m_selected = sort;
    if (m_onSelect) m_onSelect(sort);
}
