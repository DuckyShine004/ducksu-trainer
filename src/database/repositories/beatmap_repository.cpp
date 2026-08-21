#include "database/repositories/beatmap_repository.hpp"

namespace database::repositories {

BeatmapRepository::BeatmapRepository(Storage &storage) : m_storage(storage) {
}

int BeatmapRepository::create(const models::BeatmapModel &beatmap) {
    return m_storage.insert(beatmap);
}

} // namespace database::repositories
