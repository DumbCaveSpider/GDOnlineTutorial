#pragma once
#include <Geode/Geode.hpp>
#include "Api.hpp"

using namespace geode::prelude;

class UserCell : public CCLayer {
public:
    static UserCell* create(api::UserInfo const& user);

private:
    bool init(api::UserInfo const& user);
};
