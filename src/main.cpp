#include "mainwindow.h"

#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QScreen>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    application.setApplicationName(QStringLiteral("MouseClicker"));
    application.setOrganizationName(QStringLiteral("LocalTools"));
    application.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    application.setFont(QFont(QStringLiteral("Microsoft YaHei UI"), 10));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(QStringLiteral("#f1f4f6")));
    palette.setColor(QPalette::WindowText, QColor(QStringLiteral("#1b2631")));
    palette.setColor(QPalette::Base, Qt::white);
    palette.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#edf2f5")));
    palette.setColor(QPalette::Text, QColor(QStringLiteral("#17212b")));
    palette.setColor(QPalette::Button, Qt::white);
    palette.setColor(QPalette::ButtonText, QColor(QStringLiteral("#17212b")));
    palette.setColor(QPalette::Highlight, QColor(QStringLiteral("#286a96")));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor(QStringLiteral("#687480")));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(QStringLiteral("#687480")));
    application.setPalette(palette);

    MainWindow window;
    window.show();
    if (QScreen *screen = window.screen()) {
        QRect frame = window.frameGeometry();
        frame.moveCenter(screen->availableGeometry().center());
        window.move(frame.topLeft());
    }
    return application.exec();
}
