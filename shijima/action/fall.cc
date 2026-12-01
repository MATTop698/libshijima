// 
// libshijima - C++ library for shimeji desktop mascots
// Copyright (C) 2024-2025 pixelomer
// 
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
// 
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.
// 

#include "fall.hpp"
#include <algorithm>
#include <cmath>

namespace shijima {
namespace action {

void fall::init(mascot::tick &ctx) {
    animation::init(ctx);
    velocity.x = vars.get_num("InitialVX", 0);
    velocity.y = vars.get_num("InitialVY", 0);
}

bool fall::requests_interpolation() {
    return false;
}

bool fall::subtick(int idx) {
    if (!animation::subtick(idx)) {
        return false;
    }
    // Let a newly spawned mascot pass through the ceiling while falling in.
    // Once its anchor has entered the visible screen, the ceiling becomes a
    // real surface: an upward throw must stop there so HoldOntoCeiling can run.
    if (!mascot->has_entered_screen &&
        mascot->anchor.y >= mascot->env->screen.top) {
        mascot->has_entered_screen = true;
    }
    bool on_land = (velocity.y >= 0 && mascot->env->floor.is_on(mascot->anchor)) ||
        (mascot->has_entered_screen && velocity.y <= 0 &&
            mascot->env->ceiling.is_on(mascot->anchor)) ||
        mascot->env->work_area.left_border().is_on(mascot->anchor) ||
        mascot->env->work_area.right_border().is_on(mascot->anchor);
    if (elapsed() > 0) {
        // Don't consider IE on the first tick; its side walls still stop falls.
        on_land = on_land ||
            (velocity.y >= 0 && mascot->env->active_ie.top_border().is_on(mascot->anchor)) ||
            (mascot->looking_right
                ? mascot->env->active_ie.left_border().is_on(mascot->anchor)
                : mascot->env->active_ie.right_border().is_on(mascot->anchor));
    }
    if (on_land) {
        return false;
    }

    if (velocity.x != 0) {
        mascot->looking_right = (velocity.x > 0);
    }

    auto subtick_count = mascot->env->subtick_count;

    math::vec2 resistance;
    resistance.x = vars.get_num("RegistanceX", 0.05);
    resistance.y = vars.get_num("RegistanceY", 0.1);
    double gravity = vars.get_num("Gravity", 2);
    velocity.x -= (velocity.x * resistance.x) / subtick_count;
    velocity.y += (gravity - velocity.y * resistance.y) / subtick_count;
    
    vars.add_attr({{ "VelocityX", velocity.x }, { "VelocityY", velocity.y }});

    math::vec2 before = mascot->anchor;
    math::vec2 target = before;
    target.x += velocity.x / subtick_count;
    target.y += velocity.y / subtick_count;

    if (target.x > mascot->env->work_area.right) {
        target.x = mascot->env->work_area.right;
    }
    else if (target.x < mascot->env->work_area.left) {
        target.x = mascot->env->work_area.left;
    }
    if (target.y > mascot->env->floor.y) {
        target.y = mascot->env->floor.y;
    }
    // Sweep the ceiling too, so a fast upward throw cannot skip over it.
    // The initial spawn is moving downward and deliberately passes through.
    const auto &ceiling = mascot->env->ceiling;
    if (mascot->has_entered_screen && velocity.y < 0 &&
        before.y >= ceiling.y && target.y <= ceiling.y &&
        ceiling.faces(target)) {
        target.y = ceiling.y;
    }

    // Sweep the movement segment, matching Shimeji-ee's intermediate
    // collision checks so a fast throw cannot skip a window side.
    const double dx = target.x - before.x;
    const double dy = target.y - before.y;
    const int steps = std::max(1, static_cast<int>(std::ceil(
        std::max(std::abs(dx), std::abs(dy)))));
    mascot->anchor = target;
    if (mascot->env->active_ie.visible()) {
        bool hit_side = false;
        for (int i = 1; i <= steps; ++i) {
            const double t = static_cast<double>(i) / steps;
            math::vec2 point(before.x + dx * t, before.y + dy * t);
            // Shimeji-ee's getWall(true) checks only the wall in front
            // of the mascot: left edge while looking right, right edge
            // while looking left. Do not grab the opposite edge when
            // thrown from inside a window.
            if (mascot->looking_right) {
                if (mascot->env->active_ie.left_border().is_on(point)) {
                    mascot->anchor = { mascot->env->active_ie.left, point.y };
                    hit_side = true;
                    break;
                }
            }
            else {
                if (mascot->env->active_ie.right_border().is_on(point)) {
                    mascot->anchor = { mascot->env->active_ie.right, point.y };
                    hit_side = true;
                    break;
                }
            }
        }
        // Keep the existing top/bottom window-edge behavior unchanged.
        if (!hit_side && before.y <= mascot->env->active_ie.top &&
            target.y >= mascot->env->active_ie.top &&
            mascot->env->active_ie.top_border().faces(target)) {
            mascot->anchor.y = mascot->env->active_ie.top;
        }
        else if (!hit_side && before.y >= mascot->env->active_ie.bottom &&
            target.y <= mascot->env->active_ie.bottom &&
            mascot->env->active_ie.bottom_border().faces(target)) {
            mascot->anchor.y = mascot->env->active_ie.bottom;
        }
    }
    return true;
}

}
}