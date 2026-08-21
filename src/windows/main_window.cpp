#include "windows/main_window.hpp"

#include "ui_main_window.h"

#include <QFileDialog>
#include <QSettings>

namespace windows {

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), m_ui(std::make_unique<Ui::MainWindow>()) {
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

    update_beatmap_page();
}

void MainWindow::update_beatmap_page() {
    const bool exists = !m_beatmap_location.isEmpty() && QDir(m_beatmap_location).exists();

    m_ui->beatmapsStack->setCurrentWidget(exists ? m_ui->resultsPage : m_ui->locationRequiredPage);
}

} // namespace windows
