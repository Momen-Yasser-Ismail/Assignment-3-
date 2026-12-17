#include <QApplication>
#include <QDir>
#include "gui/mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("XO Games");
    // Word Tic-Tac-Toe opens "dic.txt" from the current folder.
    QDir::setCurrent(QApplication::applicationDirPath());

    MainWindow window;
    window.show();
    return app.exec();
}
