#include "mainwindow.h"
#include <QApplication>
#include <QFont>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("BeautySalon");
    app.setOrganizationName("BeautySalonPro");

    QFont defaultFont("Segoe UI", 10);
    defaultFont.setStyleHint(QFont::SansSerif);
    app.setFont(defaultFont);

    MainWindow window;
    window.resize(1220, 760);
    window.setMinimumSize(980, 640);
    window.show();

    return app.exec();
}