//
// Created by AmazingBuff on 2025/10/25.
//

#include <QApplication>
#include "gui/window.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    Amazing::Window window;
    window.show();
    return app.exec();
}