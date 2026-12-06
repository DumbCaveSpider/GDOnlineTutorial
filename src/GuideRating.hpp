#pragma once
#include <Geode/Geode.hpp>

using namespace geode::prelude;

/// Row of 5 stars (filled up to the rounded rating) with an optional "(N)" rating counter on the right.
class GuideRating : public CCNode {
public:
    static GuideRating* create(float rating, int ratingCount, bool showCount = true);
    void setRating(float rating, int ratingCount);

protected:
    std::vector<CCSprite*> m_stars;
    Label* m_countLabel = nullptr;
    bool m_showCount = true;

    bool init(float rating, int ratingCount, bool showCount);
};
