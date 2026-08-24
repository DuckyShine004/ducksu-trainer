#include "database/repositories/beatmap_repository.hpp"

#include "database/models/beatmap_search_model.hpp"

#include <sstream>

namespace database::repositories {

namespace {

using database::models::BeatmapModel;
using database::models::BeatmapSearchModel;
using namespace sqlite_orm;

std::string create_fts_query(const std::string &query) {
    std::istringstream stream(query);
    std::ostringstream result;
    std::string term;
    bool first = true;

    while (stream >> term) {
        std::string escaped_term;

        escaped_term.reserve(term.size());

        for (const char character : term) {
            escaped_term.push_back(character);

            if (character == '"') {
                escaped_term.push_back('"');
            }
        }

        if (!first) {
            result << " AND ";
        }

        result << '"' << escaped_term << "\"*";

        first = false;
    }

    return result.str();
}

template <typename Ordering> std::vector<BeatmapModel> execute_search(Storage &storage, const std::string &fts_query, Ordering ordering) {
    const auto order = multi_order_by(std::move(ordering), order_by(&BeatmapModel::id).asc());

    if (fts_query.empty()) {
        return storage.get_all<BeatmapModel>(order);
    }

    return storage.get_all<BeatmapModel>(where(in(&BeatmapModel::id, select(rowid<BeatmapSearchModel>(), where(match<BeatmapSearchModel>(fts_query))))), order);
}

BeatmapSearchModel make_search_model(const BeatmapModel &beatmap) {
    std::ostringstream document;

    document << beatmap.title << '\n' << beatmap.title_unicode << '\n' << beatmap.artist << '\n' << beatmap.artist_unicode << '\n' << beatmap.creator << '\n' << beatmap.version << '\n' << beatmap.source << '\n' << beatmap.tags;

    return {.document = std::move(document).str()};
}

} // namespace

BeatmapRepository::BeatmapRepository(Storage &storage) : m_storage(storage) {
}

int BeatmapRepository::create(const models::BeatmapModel &beatmap) {
    const int beatmap_id = m_storage.insert(beatmap);
    m_storage.insert(make_search_model(beatmap));
    return beatmap_id;
}

std::vector<models::BeatmapModel> BeatmapRepository::get_all() {
    return m_storage.get_all<models::BeatmapModel>();
}

std::vector<models::BeatmapModel> BeatmapRepository::search(const std::string &query, BeatmapSortField sort_field, BeatmapSortOrder sort_order) {
    const std::string fts_query = create_fts_query(query);

    if (sort_order == BeatmapSortOrder::Ascending) {
        switch (sort_field) {
            case BeatmapSortField::Artist:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::artist).asc().collate_nocase());
            case BeatmapSortField::Author:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::creator).asc().collate_nocase());
            case BeatmapSortField::Bpm:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::average_bpm).asc());
            case BeatmapSortField::DateAdded:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::date_added).asc());
            case BeatmapSortField::Difficulty:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::star_rating).asc());
            case BeatmapSortField::Length:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::length).asc());
            case BeatmapSortField::Source:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::source).asc().collate_nocase());
            case BeatmapSortField::Title:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::title).asc().collate_nocase());
        }
    } else {
        switch (sort_field) {
            case BeatmapSortField::Artist:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::artist).desc().collate_nocase());
            case BeatmapSortField::Author:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::creator).desc().collate_nocase());
            case BeatmapSortField::Bpm:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::average_bpm).desc());
            case BeatmapSortField::DateAdded:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::date_added).desc());
            case BeatmapSortField::Difficulty:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::star_rating).desc());
            case BeatmapSortField::Length:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::length).desc());
            case BeatmapSortField::Source:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::source).desc().collate_nocase());
            case BeatmapSortField::Title:
                return execute_search(m_storage, fts_query, order_by(&BeatmapModel::title).desc().collate_nocase());
        }
    }

    return {};
}

void BeatmapRepository::clear() {
    m_storage.remove_all<models::BeatmapSearchModel>();
    m_storage.remove_all<models::BeatmapModel>();
}

} // namespace database::repositories
