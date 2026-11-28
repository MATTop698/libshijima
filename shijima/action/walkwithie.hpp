#pragma once
#include "move.hpp"
namespace shijima { namespace action {
class walkwithie : public move {
public:
    virtual bool tick() override;
};
} }
