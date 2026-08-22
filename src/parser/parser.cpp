#include "parser/parser.hpp"

#include "core/logger/logger_macros.hpp"
#include "core/utility/file_utility.hpp"
#include "core/utility/string_utility.hpp"
#include "parser/hit_object_type.hpp"
#include "parser/timing_point.hpp"

namespace parser {

Parser::Parser(const std::filesystem::path &beatmap_directory) : m_beatmap_directory(beatmap_directory) {
}

database::models::BeatmapModel Parser::parse(const std::filesystem::path &file) {
    const std::string raw_content = core::utility::FileUtility::to_string(file);

    database::models::BeatmapModel beatmap;

    parse_tokens(get_tokens(raw_content));

    parse_general(beatmap);
    parse_metadata(beatmap);
    parse_difficulty(beatmap);
    parse_events(beatmap);
    parse_timing_points(beatmap);
    parse_hit_objects(beatmap);

    // date added
    beatmap.date_added = core::utility::FileUtility::date_created(file);

    if (!beatmap.artist.starts_with("penoreri")) {
        return beatmap;
    }

    // std::ostringstream ss;
    //
    // std::string indent = "    ";
    //
    // ss << "{\n";
    // ss << indent << "title: " << beatmap.title << ",\n";
    // ss << indent << "title_unicode: " << beatmap.title_unicode << ",\n";
    // ss << indent << "artist: " << beatmap.artist << ",\n";
    // ss << indent << "artist_unicode: " << beatmap.artist_unicode << ",\n";
    // ss << indent << "creator: " << beatmap.creator << ",\n";
    // ss << indent << "version: " << beatmap.version << ",\n";
    // ss << indent << "source: " << beatmap.source << ",\n";
    // ss << indent << "tags: " << beatmap.tags << ",\n";
    // ss << indent << "minimum_bpm: " << beatmap.minimum_bpm << ",\n";
    // ss << indent << "maximum_bpm: " << beatmap.maximum_bpm << ",\n";
    // ss << indent << "average_bpm: " << beatmap.average_bpm << ",\n";
    // ss << indent << "length: " << beatmap.length << ",\n";
    // ss << indent << "key_count: " << beatmap.key_count << ",\n";
    // ss << indent << "health_drain_rate: " << beatmap.health_drain_rate << ",\n";
    // ss << indent << "overall_difficulty: " << beatmap.overall_difficulty << ",\n";
    // ss << indent << "normal_notes: " << beatmap.normal_notes << ",\n";
    // ss << indent << "hold_notes: " << beatmap.hold_notes << ",\n";
    // ss << indent << "audio_path: " << beatmap.audio_path << ",\n";
    // ss << indent << "background_path: " << beatmap.background_path << ",\n";
    // ss << "}";

    // LOG_DEBUG("Beatmap Model: {}", ss.str());

    return beatmap;
}

std::vector<std::string> Parser::get_tokens(const std::string &raw_content) {
    std::istringstream stream(raw_content);
    std::string token;
    std::vector<std::string> tokens;

    while (std::getline(stream, token)) {
        token = core::utility::StringUtility::trim(token);

        if (!token.empty()) {
            tokens.emplace_back(token);
        }
    }

    return tokens;
}

Section Parser::get_section(const std::string &line) {
    std::string section = core::utility::StringUtility::slice(line, 1, line.length() - 2);

    if (section == "General") {
        return Section::General;
    }

    if (section == "Metadata") {
        return Section::Metadata;
    }

    if (section == "Difficulty") {
        return Section::Difficulty;
    }

    if (section == "Events") {
        return Section::Events;
    }

    if (section == "TimingPoints") {
        return Section::TimingPoints;
    }

    if (section == "HitObjects") {
        return Section::HitObjects;
    }

    return Section::Default;
}

void Parser::parse_tokens(const std::vector<std::string> &tokens) {
    Section section;

    for (const std::string &line : tokens) {
        if (line.starts_with("[")) {
            section = get_section(line);
            continue;
        }

        // default section likely means unimplemented so we skip
        if (section == Section::Default) {
            continue;
        }

        // comment
        if (line.starts_with("//")) {
            continue;
        }

        // file format
        if (line.starts_with("osu file format")) {
            continue;
        }

        parse_line(line, section);
    }
}

// NOTE: throw error for unmatched section
void Parser::parse_line(const std::string &line, Section &section) {
    switch (section) {
        case Section::General:
            m_general.emplace_back(line);
            break;
        case Section::Metadata:
            m_metadata.emplace_back(line);
            break;
        case Section::Difficulty:
            m_difficulty.emplace_back(line);
            break;
        case Section::Events:
            m_events.emplace_back(line);
            break;
        case Section::TimingPoints:
            m_timing_points.emplace_back(line);
            break;
        case Section::HitObjects:
            m_hit_objects.emplace_back(line);
            break;
        default:
            break;
    }
}

void Parser::parse_general(database::models::BeatmapModel &beatmap) {
    for (const std::string &line : m_general) {
        const int split_index = line.find(':');

        const std::string key = core::utility::StringUtility::slice(line, 0, split_index - 1);
        const std::string value = core::utility::StringUtility::trim(core::utility::StringUtility::slice(line, split_index + 1, line.length() - 1));

        if (key == "AudioFilename") {
            beatmap.audio_path = (m_beatmap_directory / value).string();
        }
    }
}

void Parser::parse_metadata(database::models::BeatmapModel &beatmap) {
    for (const std::string &line : m_metadata) {
        const int split_index = line.find(':');

        const std::string key = core::utility::StringUtility::slice(line, 0, split_index - 1);
        const std::string value = core::utility::StringUtility::trim(core::utility::StringUtility::slice(line, split_index + 1, line.length() - 1));

        if (key == "Title") {
            beatmap.title = value;
        } else if (key == "TitleUnicode") {
            beatmap.title_unicode = value;
        } else if (key == "Artist") {
            beatmap.artist = value;
        } else if (key == "ArtistUnicode") {
            beatmap.artist_unicode = value;
        } else if (key == "Creator") {
            beatmap.creator = value;
        } else if (key == "Version") {
            beatmap.version = value;
        } else if (key == "Source") {
            beatmap.source = value;
        } else if (key == "Tags") {
            beatmap.tags = value;
        }
    }
}

void Parser::parse_difficulty(database::models::BeatmapModel &beatmap) {
    for (const std::string &line : m_difficulty) {
        const std::vector<std::string> split = core::utility::StringUtility::split(line, ':');

        const std::string &key = split[0];
        const float value = std::stof(split[1]);

        if (key == "HPDrainRate") {
            beatmap.health_drain_rate = value;
        } else if (key == "CircleSize") {
            beatmap.key_count = static_cast<int>(value);
        } else if (key == "OverallDifficulty") {
            beatmap.overall_difficulty = value;
        }
    }
}

void Parser::parse_events(database::models::BeatmapModel &beatmap) {
    for (const std::string &line : m_events) {
        const std::vector<std::string> split = core::utility::StringUtility::split(line, ',');

        const std::string &event_type = split[0];

        if (event_type != "0") {
            continue;
        }

        beatmap.background_path = (m_beatmap_directory / core::utility::StringUtility::slice(split[2], 1, split[2].length() - 2)).string();
    }
}

// TODO: Parse min, max, avg bpms, as well as total length
void Parser::parse_timing_points(database::models::BeatmapModel &beatmap) {
    const std::size_t n = m_timing_points.size();

    double minimum_bpm = 0.0;
    double maximum_bpm = 0.0;
    double average_bpm = 0.0;

    double weight = 0.0;
    double duration = 0.0;

    bool first_uninherited_point = true;

    TimingPoint previous_timing_point;

    for (std::size_t i = 0; i < n; ++i) {
        const std::string &line = m_timing_points[i];

        std::vector<std::string> split = core::utility::StringUtility::split(line, ',');

        bool uninherited = (std::stoi(split[6]) == 1);

        if (!uninherited) {
            continue;
        }

        double time = std::stod(split[0]);
        double beat_length = std::stod(split[1]);
        double bpm = 60000.0 / beat_length;

        minimum_bpm = first_uninherited_point ? bpm : std::min<double>(minimum_bpm, bpm);
        maximum_bpm = first_uninherited_point ? bpm : std::max<double>(maximum_bpm, bpm);

        if (!first_uninherited_point) {
            double dt = time - previous_timing_point.time;

            if (dt > 0.0) {
                weight += previous_timing_point.bpm * dt;
                duration += dt;
            }
        }

        previous_timing_point.bpm = bpm;
        previous_timing_point.time = time;

        first_uninherited_point = false;
    }

    if (first_uninherited_point) {
        beatmap.minimum_bpm = minimum_bpm;
        beatmap.maximum_bpm = maximum_bpm;
        beatmap.average_bpm = average_bpm;

        return;
    }

    int last_note_time = 0;

    if (!m_hit_objects.empty()) {
        const std::vector<std::string> last_note_split = core::utility::StringUtility::split(m_hit_objects.back(), ',');
        const std::vector<std::string> last_note_colon = core::utility::StringUtility::split(last_note_split[5], ':');

        int last_note_start_time = std::stoi(last_note_split[2]);
        int last_note_type = std::stoi(last_note_split[3]);

        bool is_hold_note = (last_note_type & static_cast<int>(HitObjectType::Hold)) != 0;

        last_note_time = is_hold_note ? std::stoi(last_note_colon[0]) : last_note_start_time;
    }

    double dt = std::max<double>(0.0, static_cast<double>(last_note_time) - previous_timing_point.time);

    weight += previous_timing_point.bpm * dt;
    duration += dt;

    average_bpm = (duration > 0.0) ? (weight / duration) : previous_timing_point.bpm;

    beatmap.minimum_bpm = minimum_bpm;
    beatmap.maximum_bpm = maximum_bpm;
    beatmap.average_bpm = average_bpm;
}

void Parser::parse_hit_objects(database::models::BeatmapModel &beatmap) {
    int normal_notes = 0;
    int hold_notes = 0;
    int first_note_time = 0;
    int last_note_time = 0;

    std::size_t n = m_hit_objects.size();

    for (std::size_t i = 0; i < n; ++i) {
        const std::string &line = m_hit_objects[i];

        std::vector<std::string> split = core::utility::StringUtility::split(line, ',');
        std::vector<std::string> colon = core::utility::StringUtility::split(split[5], ':');

        int start_time = std::stoi(split[2]);
        int type = std::stoi(split[3]);

        bool is_hold_note = (type & static_cast<int>(HitObjectType::Hold)) != 0;
        bool is_normal_note = (type & static_cast<int>(HitObjectType::Circle)) != 0;

        if (is_hold_note) {
            ++hold_notes;
        } else if (is_normal_note) {
            ++normal_notes;
        }

        if (i == 0) {
            first_note_time = start_time;
        }

        if (i == n - 1) {
            last_note_time = is_hold_note ? std::stoi(colon[0]) : start_time;
        }
    }

    beatmap.normal_notes = normal_notes;
    beatmap.hold_notes = hold_notes;
    beatmap.length = last_note_time - first_note_time;
}

} // namespace parser
