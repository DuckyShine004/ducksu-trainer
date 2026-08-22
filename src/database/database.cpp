#include "database/database.hpp"

namespace database {

Database::Database() : m_storage(initialise_database()), m_beatmap_repository(m_storage) {
    m_storage.pragma.journal_mode(sqlite_orm::journal_mode::WAL);
    m_storage.sync_schema(true);
}

database::repositories::BeatmapRepository &Database::beatmap_repository() {
    return m_beatmap_repository;
}

} // namespace database
