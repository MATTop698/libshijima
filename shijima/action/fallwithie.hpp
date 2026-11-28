#pragma once
#include "fall.hpp"

namespace shijima {
namespace action {

class fallwithie : public fall {
public:
    virtual bool subtick(int idx) override;
};

}
}
