#include "MainWindow.h"
#include "Theme.h"
#include "IconProvider.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Apply the FocusPath design system (fonts + global stylesheet).
    IconProvider::configure();
    Theme::apply(&a);

    MainWindow w;
    w.show();

    return a.exec();
}
