//
// Created by AmazingBuff on 2025/12/6.
//

#include "gui/window.h"
#include "extern/qvtk/QVTKOpenGLNativeWidget.h"

#include <vtkRenderer.h>
#include <vtkGenericOpenGLRenderWindow.h>

#include <QDockWidget>
#include <QVBoxLayout>
#include <QApplication>
#include <QPushButton>
#include <QMenuBar>
#include <QFileDialog>
#include <QStatusBar>

namespace Amazing
{
    namespace
    {



    }


    Window::Window(QWidget* parent) : QMainWindow(parent)
    {
        setWindowTitle("Shower");
        resize(960, 540);

        m_qvtk_widget = new QVTKOpenGLNativeWidget(this);
        setCentralWidget(m_qvtk_widget);

        setup_file_menu();
        setup_vtk();
    }

    Window::~Window() {}

    void Window::setup_vtk()
    {
        m_renderer = vtkSmartPointer<vtkRenderer>::New();
        m_render_window = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
        m_render_window->AddRenderer(m_renderer);
        m_qvtk_widget->setRenderWindow(m_render_window);
    }

    void Window::setup_file_menu()
    {
        QAction* open_action = new QAction("Open");
        open_action->setShortcuts(QKeySequence::Open);
        open_action->setStatusTip("Open a 3D model file");
        connect(open_action, &QAction::triggered, this, &Window::open_file);

        QAction* exit_action = new QAction("Exit");
        exit_action->setShortcuts(QKeySequence::Quit);
        exit_action->setStatusTip("Exit the application");
        connect(exit_action, &QAction::triggered, this, &QApplication::quit);

        QMenu* file_menu = menuBar()->addMenu("File");
        file_menu->addAction(open_action);
        file_menu->addSeparator();
        file_menu->addAction(exit_action);
    }


    void Window::open_file()
    {
        QString const filename = QFileDialog::getOpenFileName(this, "Open 3D Model", "", "3D Models (*.stl *.obj *.ply *.vtk)");
        if (filename.isEmpty())
            return;

        statusBar()->showMessage("Loading " + filename + "...");


    }
}