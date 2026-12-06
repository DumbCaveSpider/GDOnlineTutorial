#include "GuideRating.hpp"

GuideRating* GuideRating::create(float rating, int ratingCount, bool showCount) {
    auto ret = new GuideRating();
    if (ret && ret->init(rating, ratingCount, showCount)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool GuideRating::init(float rating, int ratingCount, bool showCount) {
    if (!CCNode::init()) return false;
    m_showCount = showCount;
    this->setID("GuideRating");

    constexpr float starSize = 16.f;
    constexpr float gap = 2.f;
    float x = 0.f;
    for (int i = 0; i < 5; i++) {
        auto star = CCSprite::createWithSpriteFrameName("GJ_starsIcon_gray_001.png");
        star->setScale(starSize / star->getContentHeight());
        star->setAnchorPoint({0.f, 0.5f});
        star->setPosition({x, starSize / 2.f});
        this->addChild(star);
        m_stars.push_back(star);
        x += starSize + gap;
    }

    if (m_showCount) {
        m_countLabel = Label::create("", "goldFont.fnt");
        m_countLabel->setScale(0.45f);
        m_countLabel->setAnchorPoint({0.f, 0.5f});
        m_countLabel->setPosition({x + 2.f, starSize / 2.f});
        this->addChild(m_countLabel);
    }

    this->setContentSize({x - gap, starSize});
    this->setRating(rating, ratingCount);
    return true;
}

void GuideRating::setRating(float rating, int ratingCount) {
    int filled = std::clamp(static_cast<int>(std::round(rating)), 0, 5);
    for (int i = 0; i < 5; i++) {
        auto frame = CCSpriteFrameCache::get()->spriteFrameByName(
            i < filled ? "GJ_starsIcon_001.png" : "GJ_starsIcon_gray_001.png");
        if (frame) m_stars[i]->setDisplayFrame(frame);
    }
    if (m_countLabel) {
        m_countLabel->setString(fmt::format("({})", ratingCount).c_str());
        auto size = this->getContentSize();
        float labelW = m_countLabel->getScaledContentWidth();
        this->setContentSize({m_countLabel->getPositionX() + labelW, size.height});
    }
}
