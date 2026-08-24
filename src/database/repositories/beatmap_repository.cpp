#include "database/repositories/beatmap_repository.hpp"

namespace database::repositories {

BeatmapRepository::BeatmapRepository(Storage &storage) : m_storage(storage) {
}

int BeatmapRepository::create(const models::BeatmapModel &beatmap) {
    return m_storage.insert(beatmap);
}

std::vector<models::BeatmapModel> BeatmapRepository::get_all() {
    return m_storage.get_all<models::BeatmapModel>();
}

void BeatmapRepository::clear() {
    m_storage.remove_all<models::BeatmapModel>();
}

} // namespace database::repositories
