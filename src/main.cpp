#include "windows/main_window.hpp"

#include <QApplication>
#include <QFontDatabase>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    const int font_id = QFontDatabase::addApplicationFont(":/fonts/comfortaa.ttf");

    if (font_id == -1) {
        qWarning() << "Failed to load bundled font";
    } else {
        const QStringList families = QFontDatabase::applicationFontFamilies(font_id);

        if (!families.isEmpty()) {
            QFont font(families.constFirst());
            font.setPointSize(10);
            QApplication::setFont(font);
        }
    }

    windows::MainWindow window;
    window.show();

    return app.exec();
}
