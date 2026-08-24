#include "difficulty/calculator.hpp"

#include "difficulty/difficulty_hit_object.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

namespace difficulty {

namespace {

constexpr double difficulty_multiplier = 0.018;
constexpr double individual_decay_base = 0.125;
constexpr double overall_decay_base = 0.30;
constexpr double decay_weight = 0.9;
constexpr double section_length = 400.0;
constexpr double release_threshold = 30.0;
constexpr int quick_sort_depth_threshold = 32;

template <typename T, typename Compare> void swap_if_greater(std::vector<T> &values, Compare compare, int first, int second) {
    if (first != second && compare(values[first], values[second]) > 0) {
        std::swap(values[first], values[second]);
    }
}

template <typename T, typename Compare> void down_heap(std::vector<T> &values, int index, int count, int offset, Compare compare) {
    T value = values[offset + index - 1];

    while (index <= count / 2) {
        int child = 2 * index;

        if (child < count && compare(values[offset + child - 1], values[offset + child]) < 0) {
            ++child;
        }

        if (compare(value, values[offset + child - 1]) >= 0) {
            break;
        }

        values[offset + index - 1] = values[offset + child - 1];
        index = child;
    }

    values[offset + index - 1] = std::move(value);
}

template <typename T, typename Compare> void heap_sort(std::vector<T> &values, int low, int high, Compare compare) {
    const int count = high - low + 1;

    for (int index = count / 2; index >= 1; --index) {
        down_heap(values, index, count, low, compare);
    }

    for (int index = count; index > 1; --index) {
        std::swap(values[low], values[low + index - 1]);
        down_heap(values, 1, index - 1, low, compare);
    }
}

template <typename T, typename Compare> void legacy_quick_sort(std::vector<T> &values, int left, int right, Compare compare, int depth_limit) {
    do {
        if (depth_limit == 0) {
            heap_sort(values, left, right, compare);
            return;
        }

        int first = left;
        int last = right;
        const int middle = first + ((last - first) >> 1);

        swap_if_greater(values, compare, first, middle);
        swap_if_greater(values, compare, first, last);
        swap_if_greater(values, compare, middle, last);

        const T pivot = values[middle];

        do {
            while (compare(values[first], pivot) < 0) {
                ++first;
            }

            while (compare(pivot, values[last]) < 0) {
                --last;
            }

            if (first > last) {
                break;
            }

            if (first < last) {
                std::swap(values[first], values[last]);
            }

            ++first;
            --last;
        } while (first <= last);

        --depth_limit;

        if (last - left <= right - first) {
            if (left < last) {
                legacy_quick_sort(values, left, last, compare, depth_limit);
            }

            left = first;
        } else {
            if (first < right) {
                legacy_quick_sort(values, first, right, compare, depth_limit);
            }

            right = last;
        }
    } while (left < right);
}

void legacy_sort(std::vector<HitObject> &hit_objects) {
    if (hit_objects.empty()) {
        return;
    }

    const auto compare = [](const HitObject &left, const HitObject &right) {
        const int left_time = static_cast<int>(std::nearbyint(left.start_time));
        const int right_time = static_cast<int>(std::nearbyint(right.start_time));

        return left_time < right_time ? -1 : left_time > right_time ? 1 : 0;
    };

    legacy_quick_sort(hit_objects, 0, static_cast<int>(hit_objects.size()) - 1, compare, quick_sort_depth_threshold);
}

double apply_decay(double value, double delta_time, double decay_base) {
    return value * std::pow(decay_base, delta_time / 1000.0);
}

bool definitely_bigger(double first, double second) {
    return first - 1.0 > second;
}

double individual_difficulty(const DifficultyHitObject &current, const std::vector<DifficultyHitObject> &objects) {
    double hold_factor = 1.0;

    for (const int previous_index : current.previous_hit_objects) {
        if (previous_index < 0) {
            continue;
        }

        const DifficultyHitObject &previous = objects[previous_index];

        if (definitely_bigger(previous.end_time, current.end_time) && definitely_bigger(current.start_time, previous.start_time)) {
            hold_factor = 1.25;
            break;
        }
    }

    return 2.0 * hold_factor;
}

double overall_difficulty(const DifficultyHitObject &current, const std::vector<DifficultyHitObject> &objects) {
    bool is_overlapping = false;
    double closest_end_time = std::abs(current.end_time - current.start_time);
    double hold_factor = 1.0;

    for (const int previous_index : current.previous_hit_objects) {
        if (previous_index < 0) {
            continue;
        }

        const DifficultyHitObject &previous = objects[previous_index];

        is_overlapping |= definitely_bigger(previous.end_time, current.start_time) && definitely_bigger(current.end_time, previous.end_time) && definitely_bigger(current.start_time, previous.start_time);

        if (definitely_bigger(previous.end_time, current.end_time) && definitely_bigger(current.start_time, previous.start_time)) {
            hold_factor = 1.25;
        }

        closest_end_time = std::min(closest_end_time, std::abs(current.end_time - previous.end_time));
    }

    double hold_addition = 0.0;

    if (is_overlapping) {
        hold_addition = 1.0 / (1.0 + std::exp(0.27 * (release_threshold - closest_end_time)));
    }

    return (1.0 + hold_addition) * hold_factor;
}

std::vector<DifficultyHitObject> create_difficulty_objects(const std::vector<HitObject> &hit_objects, int total_columns, double clock_rate) {
    std::vector<DifficultyHitObject> objects;

    if (hit_objects.size() < 2) {
        return objects;
    }

    objects.reserve(hit_objects.size() - 1);
    std::vector<std::vector<int>> per_column_objects(static_cast<std::size_t>(total_columns));

    for (std::size_t hit_object_index = 1; hit_object_index < hit_objects.size(); ++hit_object_index) {
        const HitObject &base = hit_objects[hit_object_index];
        const HitObject &last = hit_objects[hit_object_index - 1];

        const std::vector<int> &column_objects = per_column_objects[static_cast<std::size_t>(base.column)];

        DifficultyHitObject current;

        current.column = base.column;
        current.index = static_cast<int>(objects.size());
        current.start_time = base.start_time / clock_rate;
        current.end_time = base.end_time / clock_rate;
        current.delta_time = (base.start_time - last.start_time) / clock_rate;
        current.column_strain_time = column_objects.empty() ? current.start_time : current.start_time - objects[column_objects.back()].start_time;
        current.previous_hit_objects.assign(static_cast<std::size_t>(total_columns), -1);

        if (!objects.empty()) {
            const DifficultyHitObject &previous = objects.back();

            current.previous_hit_objects = previous.previous_hit_objects;
            current.previous_hit_objects[static_cast<std::size_t>(previous.column)] = previous.index;
        }

        objects.emplace_back(std::move(current));
        per_column_objects[static_cast<std::size_t>(base.column)].emplace_back(static_cast<int>(objects.size()) - 1);
    }

    return objects;
}

double calculate_strain(const std::vector<DifficultyHitObject> &objects, int total_columns) {
    std::vector<double> individual_strains(static_cast<std::size_t>(total_columns), 0.0);
    std::vector<double> strain_peaks;
    double highest_individual_strain = 0.0;
    double overall_strain = 1.0;
    double current_strain = 0.0;
    double current_section_peak = 0.0;
    double current_section_end = 0.0;

    for (const DifficultyHitObject &current : objects) {
        if (current.index == 0) {
            current_section_end = std::ceil(current.start_time / section_length) * section_length;
        }

        while (current.start_time > current_section_end) {
            strain_peaks.emplace_back(current_section_peak);

            const double previous_start_time = objects[static_cast<std::size_t>(current.index - 1)].start_time;
            const double offset = current_section_end - previous_start_time;
            current_section_peak = apply_decay(highest_individual_strain, offset, individual_decay_base) + apply_decay(overall_strain, offset, overall_decay_base);
            current_section_end += section_length;
        }

        double &column_strain = individual_strains[static_cast<std::size_t>(current.column)];
        column_strain = apply_decay(column_strain, current.column_strain_time, individual_decay_base);
        column_strain += individual_difficulty(current, objects);

        highest_individual_strain = current.delta_time <= 1.0 ? std::max(highest_individual_strain, column_strain) : column_strain;

        overall_strain = apply_decay(overall_strain, current.delta_time, overall_decay_base);
        overall_strain += overall_difficulty(current, objects);

        current_strain += highest_individual_strain + overall_strain - current_strain;
        current_section_peak = std::max(current_section_peak, current_strain);
    }

    strain_peaks.emplace_back(current_section_peak);

    std::erase_if(strain_peaks, [](double peak) {
        return peak <= 0.0;
    });

    std::sort(strain_peaks.begin(), strain_peaks.end(), std::greater<double>());

    double difficulty = 0.0;
    double weight = 1.0;

    for (const double peak : strain_peaks) {
        difficulty += peak * weight;
        weight *= decay_weight;
    }

    return difficulty;
}

} // namespace

double Calculator::calculate(std::vector<HitObject> hit_objects, int total_columns, double clock_rate) {
    if (hit_objects.empty() || total_columns <= 0 || clock_rate <= 0.0) {
        return 0.0;
    }

    for (HitObject &hit_object : hit_objects) {
        hit_object.column = std::clamp(hit_object.column, 0, total_columns - 1);
    }

    legacy_sort(hit_objects);

    const std::vector<DifficultyHitObject> difficulty_objects = create_difficulty_objects(hit_objects, total_columns, clock_rate);

    return calculate_strain(difficulty_objects, total_columns) * difficulty_multiplier;
}

} // namespace difficulty
