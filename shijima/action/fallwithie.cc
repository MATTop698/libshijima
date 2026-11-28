#include "fallwithie.hpp"
#include <cmath>

namespace shijima {
namespace action {

bool fallwithie::subtick(int idx) {
    auto &env = *mascot->env;
    if (!env.active_ie.visible() || !env.move_active_window) {
        mascot->queued_behavior = "Fall";
        return false;
    }

    double offset_x = vars.get_num("IeOffsetX", 0);
    double offset_y = vars.get_num("IeOffsetY", -64);
    double expected_x = mascot->looking_right
        ? env.active_ie.left + offset_x
        : env.active_ie.right - offset_x;
    double expected_y = env.active_ie.bottom - offset_y;

    // FallWithIE only works while the mascot is holding the same corner
    // that Shimeji-ee expects. Its anchor is not the sprite's top-left.
    if (std::abs(mascot->anchor.x - expected_x) > 1.0 ||
        std::abs(mascot->anchor.y - expected_y) > 1.0) {
        mascot->queued_behavior = "Fall";
        return false;
    }

    if (!fall::subtick(idx)) {
        return false;
    }

    double target_x = mascot->looking_right
        ? mascot->anchor.x - offset_x
        : mascot->anchor.x + offset_x - env.active_ie.width();
    double target_y = mascot->anchor.y + offset_y - env.active_ie.height();

    if (!env.move_active_window(target_x, target_y)) {
        mascot->queued_behavior = "Fall";
        return false;
    }

    // Keep the simulation's active window rectangle in sync between
    // subticks; the platform observer refreshes it again on the next frame.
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

}
}
