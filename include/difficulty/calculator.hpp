#pragma once

#include <vector>

namespace difficulty {

struct HitObject {
    int column = 0;
    double start_time = 0.0;
    double end_time = 0.0;
};

class Calculator final {
  public:
    static constexpr int version = 20241007;

    [[nodiscard]] static double calculate(std::vector<HitObject> hit_objects, int total_columns, double clock_rate = 1.0);
};

} // namespace difficulty
