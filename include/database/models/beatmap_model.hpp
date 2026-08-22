#pragma once

#include <string>

namespace database::models {

struct BeatmapModel {
    int id = 0;

    std::string title;
    std::string title_unicode;
    std::string artist;
    std::string artist_unicode;
    std::string creator;
    std::string version;
    std::string source;
    std::string tags;
    std::string date_added;

    float minimum_bpm = 0.0f;
    float maximum_bpm = 0.0f;
    float average_bpm = 0.0f;
    int length = 0;

    int key_count;
    float health_drain_rate;
    float overall_difficulty;

    int normal_notes = 0;
    int hold_notes = 0;

    std::string audio_path;
    std::string background_path;
};

} // namespace database::models
