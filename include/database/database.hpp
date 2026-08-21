#pragma once

#include "database/repositories/beatmap_repository.hpp"
#include "database/storage.hpp"

namespace database {

class Database {
  public:
    explicit Database();

    database::repositories::BeatmapRepository &beatmap_repository();

  private:
    database::Storage m_storage;

    database::repositories::BeatmapRepository m_beatmap_repository;
};

} // namespace database
