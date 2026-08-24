#pragma once

#include "database/models/beatmap_model.hpp"
#include "database/storage.hpp"

#include <string>
#include <vector>

namespace database::repositories {

enum class BeatmapSortField {
    Artist,
    Author,
    Bpm,
    DateAdded,
    Difficulty,
    Length,
    Source,
    Title,
};

enum class BeatmapSortOrder {
    Ascending,
    Descending,
};

class BeatmapRepository {
  public:
    BeatmapRepository(database::Storage &storage);

    int create(const database::models::BeatmapModel &beatmap);
    std::vector<database::models::BeatmapModel> get_all();
    std::vector<database::models::BeatmapModel> search(const std::string &query, BeatmapSortField sort_field, BeatmapSortOrder sort_order);
    void clear();

  private:
    database::Storage &m_storage;
};

} // namespace database::repositories
