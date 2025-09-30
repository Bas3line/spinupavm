#include <QApplication>
#include "gui/main_window.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("SpinUp VM");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("SpinUp");

    SpinUpVM::MainWindow window;
    window.show();

    return app.exec();
}