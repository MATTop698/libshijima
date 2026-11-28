// Window throwing action ported from Shimeji-ee's ThrowIE behavior.
#include "throwie.hpp"
#include <cmath>

namespace shijima {
namespace action {

void throwie::init(mascot::tick &ctx) {
    animate::init(ctx);
    window_active = mascot->env && mascot->env->move_active_window &&
        mascot->env->active_ie.visible();
}

bool throwie::tick() {
    if (!window_active) {
        return false;
    }

    auto &env = *mascot->env;
    if (!env.active_ie.visible() || !env.move_active_window) {
        window_active = false;
        return false;
    }

    if (!animate::tick()) {
        window_active = false;
        return false;
    }

    double initial_vx = vars.get_num("InitialVX", 32);
    double initial_vy = vars.get_num("InitialVY", -10);
    double gravity = vars.get_num("Gravity", 0.5);

    // Shimeji-ee applies a fixed horizontal impulse and a time-based
    // vertical arc from the current visible window rectangle.
    double target_x = mascot->looking_right
        ? env.active_ie.left + initial_vx
        : env.active_ie.left - initial_vx;
    double target_y = env.active_ie.top + initial_vy +
        std::trunc(elapsed() * gravity);

    if (!env.move_active_window(target_x, target_y)) {
        window_active = false;
        return false;
    }

    double dx = target_x - env.active_ie.left;
    double dy = target_y - env.active_ie.top;
    env.active_ie.left += dx;
    env.active_ie.right += dx;
    env.active_ie.top += dy;
    env.active_ie.bottom += dy;
    env.active_ie.dx = dx;
    env.active_ie.dy = dy;
    return true;
}

void throwie::finalize() {
    window_active = false;
    animate::finalize();
}

}
}
