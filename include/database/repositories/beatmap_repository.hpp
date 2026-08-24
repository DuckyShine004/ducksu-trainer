
#pragma once

#include "database/models/beatmap_model.hpp"
#include "database/storage.hpp"

#include <vector>

namespace database::repositories {

class BeatmapRepository {
  public:
    BeatmapRepository(database::Storage &storage);

    int create(const database::models::BeatmapModel &beatmap);
    std::vector<database::models::BeatmapModel> get_all();
    void clear();

  private:
    database::Storage &m_storage;
};

} // namespace database::repositories
