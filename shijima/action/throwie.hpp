#pragma once
#include "animate.hpp"

namespace shijima {
namespace action {

class throwie : public animate {
private:
    bool window_active = false;
public:
    virtual void init(mascot::tick &ctx) override;
    virtual bool tick() override;
    virtual void finalize() override;
};

}
}
