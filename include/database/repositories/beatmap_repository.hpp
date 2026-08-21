
#pragma once

#include "database/models/beatmap_model.hpp"
#include "database/storage.hpp"

namespace database::repositories {

class BeatmapRepository {
  public:
    BeatmapRepository(database::Storage &storage);

    int create(const database::models::BeatmapModel &beatmap);

  private:
    database::Storage &m_storage;
};

} // namespace database::repositories
