#pragma once

#include "database/models/beatmap_model.hpp"

#include <sqlite_orm/sqlite_orm.h>

namespace database {

inline auto initialise_database() {
    return sqlite_orm::make_storage(":memory:",
                                    sqlite_orm::make_table("beatmaps",
                                                           sqlite_orm::make_column("id", &database::models::BeatmapModel::id, sqlite_orm::primary_key().autoincrement()),
                                                           sqlite_orm::make_column("title", &database::models::BeatmapModel::title),
                                                           sqlite_orm::make_column("title_unicode", &database::models::BeatmapModel::title_unicode),
                                                           sqlite_orm::make_column("artist", &database::models::BeatmapModel::artist),
                                                           sqlite_orm::make_column("artist_unicode", &database::models::BeatmapModel::artist_unicode),
                                                           sqlite_orm::make_column("creator", &database::models::BeatmapModel::creator),
                                                           sqlite_orm::make_column("version", &database::models::BeatmapModel::version),
                                                           sqlite_orm::make_column("source", &database::models::BeatmapModel::source),
                                                           sqlite_orm::make_column("tags", &database::models::BeatmapModel::tags),
                                                           sqlite_orm::make_column("date_added", &database::models::BeatmapModel::date_added),
                                                           sqlite_orm::make_column("star_rating", &database::models::BeatmapModel::star_rating),
                                                           sqlite_orm::make_column("min_bpm", &database::models::BeatmapModel::minimum_bpm),
                                                           sqlite_orm::make_column("max_bpm", &database::models::BeatmapModel::maximum_bpm),
                                                           sqlite_orm::make_column("average_bpm", &database::models::BeatmapModel::average_bpm),
                                                           sqlite_orm::make_column("length", &database::models::BeatmapModel::length),
                                                           sqlite_orm::make_column("key_count", &database::models::BeatmapModel::key_count),
                                                           sqlite_orm::make_column("health_drain_rate", &database::models::BeatmapModel::health_drain_rate),
                                                           sqlite_orm::make_column("overall_difficulty", &database::models::BeatmapModel::overall_difficulty),
                                                           sqlite_orm::make_column("normal_notes", &database::models::BeatmapModel::normal_notes),
                                                           sqlite_orm::make_column("hold_notes", &database::models::BeatmapModel::hold_notes),
                                                           sqlite_orm::make_column("audio_path", &database::models::BeatmapModel::audio_path),
                                                           sqlite_orm::make_column("background_path", &database::models::BeatmapModel::background_path)));
}

using Storage = decltype(initialise_database());

} // namespace database
