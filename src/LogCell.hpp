#pragma once
#include <Geode/Geode.hpp>
#include "Api.hpp"

using namespace geode::prelude;

/// One row of the admin Logs tab: who did what, to which guide or user, and when.
class LogCell : public CCLayer {
public:
    static LogCell* create(api::LogEntry const& entry);

private:
    bool init(api::LogEntry const& entry);
};
