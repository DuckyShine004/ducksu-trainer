#pragma once

#include <vector>

namespace difficulty {

struct DifficultyHitObject {
    int column = 0;
    int index = 0;
    double start_time = 0.0;
    double end_time = 0.0;
    double delta_time = 0.0;
    double column_strain_time = 0.0;
    std::vector<int> previous_hit_objects;
};

} // namespace difficulty
