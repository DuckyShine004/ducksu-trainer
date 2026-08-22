#include "windows/main_window.hpp"

#include "core/logger/logger_macros.hpp"
#include "core/utility/file_utility.hpp"
#include "parser/parser.hpp"
#include "ui_main_window.h"

#include <QFileDialog>
#include <QSettings>

namespace windows {

MainWindow::MainWindow(database::Database &database, QWidget *parent) : QMainWindow(parent), m_database(database), m_ui(std::make_unique<Ui::MainWindow>()) {
    m_ui->setupUi(this);

    m_ui->searchLineEdit->addAction(QIcon(":/icons/search.png"), QLineEdit::LeadingPosition);

    connect(m_ui->browseButton, &QPushButton::clicked, this, &MainWindow::select_beatmap_location);

    connect(m_ui->openSettingsButton, &QPushButton::clicked, this, [this]() {
        m_ui->mainTabWidget->setCurrentWidget(m_ui->settingsTab);
    });

    load_settings();
}

MainWindow::~MainWindow() = default;

void MainWindow::load_settings() {
    const QSettings settings;

    m_beatmap_location = settings.value("beatmaps/location").toString();
    m_ui->beatmapLocationLineEdit->setText(m_beatmap_location);

    if (!m_beatmap_location.isEmpty()) {
        load_database();
        update_beatmap_page();
    }
}

void MainWindow::select_beatmap_location() {
    const QString initial_directory = m_beatmap_location.isEmpty() ? QDir::homePath() : m_beatmap_location;
    const QString directory = QFileDialog::getExistingDirectory(this, tr("Select osu! Songs directory"), initial_directory, QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (directory.isEmpty()) {
        return;
    }

    m_beatmap_location = directory;
    m_ui->beatmapLocationLineEdit->setText(directory);

    QSettings settings;
    settings.setValue("beatmaps/location", directory);

    load_database();
    update_beatmap_page();
}

void MainWindow::load_database() {
    const std::filesystem::path beatmap_location(m_beatmap_location.toStdString());

    const std::vector<std::filesystem::path> beatmap_directories = core::utility::FileUtility::children(beatmap_location);

    for (const std::filesystem::path &beatmap_directory : beatmap_directories) {
        load_beatmaps(beatmap_directory);
    }
}

// TODO: Multithread
void MainWindow::load_beatmaps(const std::filesystem::path &beatmap_directory) {
    const std::vector<std::filesystem::path> files = core::utility::FileUtility::children(beatmap_directory);

    for (const std::filesystem::path &file : files) {
        const std::string &extension = core::utility::FileUtility::extension(file);

        if (extension == ".osu") {
            parser::Parser parser(beatmap_directory);

            m_database.beatmap_repository().create(parser.parse(file));
        }
    }
}

void MainWindow::update_beatmap_page() {
    const bool exists = !m_beatmap_location.isEmpty() && QDir(m_beatmap_location).exists();

    m_ui->beatmapsStack->setCurrentWidget(exists ? m_ui->resultsPage : m_ui->locationRequiredPage);
}

} // namespace windows
