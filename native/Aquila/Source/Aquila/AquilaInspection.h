#pragma once

namespace AquilaInspection
{
    // Read the motion preference once at startup. It only affects the invitation.
    bool ReducedMotion();
    constexpr double Duration=.95;
}
