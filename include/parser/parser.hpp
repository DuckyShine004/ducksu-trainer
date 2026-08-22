#pragma once

#include "database/models/beatmap_model.hpp"
#include "parser/section.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace parser {

class Parser {
  public:
    Parser(const std::filesystem::path &beatmap_directory);

    database::models::BeatmapModel parse(const std::filesystem::path &file);

  private:
    std::filesystem::path m_beatmap_directory;

    std::vector<std::string> m_general;
    std::vector<std::string> m_metadata;
    std::vector<std::string> m_difficulty;
    std::vector<std::string> m_events;
    std::vector<std::string> m_hit_objects;
    std::vector<std::string> m_timing_points;

    std::vector<std::string> get_tokens(const std::string &raw_content);
    parser::Section get_section(const std::string &line);

    void parse_tokens(const std::vector<std::string> &tokens);
    void parse_line(const std::string &line, parser::Section &section);

    void parse_general(database::models::BeatmapModel &beatmap);
    void parse_metadata(database::models::BeatmapModel &beatmap);
    void parse_difficulty(database::models::BeatmapModel &beatmap);
    void parse_events(database::models::BeatmapModel &beatmap);
    void parse_timing_points(database::models::BeatmapModel &beatmap);
    void parse_hit_objects(database::models::BeatmapModel &beatmap);
};

} // namespace parser
