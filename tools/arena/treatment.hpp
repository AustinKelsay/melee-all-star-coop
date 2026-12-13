#pragma once
#include "run.hpp"

namespace local_play::art {
inline const char* treatment_label(campaign::Choice choice) {
    using campaign::Choice;
    return choice==Choice::heal_a ? "Heal P1" : choice==Choice::heal_b ? "Heal P2" : "Save";
}

inline const char* recap_heart(const campaign::Review::Fight& row) {
    if (!row.hearts_offered) return "-";
    if (!*row.hearts_offered) return "No Hearts";
    return row.heal==campaign::Choice::save ? "Saved" : treatment_label(row.heal);
}
}
