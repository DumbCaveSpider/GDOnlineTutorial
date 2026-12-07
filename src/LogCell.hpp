#pragma once
#include <Geode/Geode.hpp>
#include "Api.hpp"

using namespace geode::prelude;

class LogCell : public CCLayer {
public:
    static LogCell* create(api::LogEntry const& entry);

private:
    bool init(api::LogEntry const& entry);
};
