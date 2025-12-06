//
// Created by AmazingBuff on 2025/12/6.
//

#pragma once

#include <QMainWindow>
#include <vtkSmartPointer.h>
#include "app_export.h"

class QAction;
class QMenu;
class QDockWidget;
class QVTKOpenGLNativeWidget;
class vtkRenderer;
class vtkGenericOpenGLRenderWindow;

namespace Amazing
{
    class APP_EXPORT Window : public QMainWindow
    {
        Q_OBJECT
    public:
        explicit Window(QWidget* parent = nullptr);
        ~Window() override;
    private slots:
        void open_file();

    private:
        void setup_vtk();

        void setup_file_menu();
    private:
        QVTKOpenGLNativeWidget* m_qvtk_widget;
        vtkSmartPointer<vtkRenderer> m_renderer;
        vtkSmartPointer<vtkGenericOpenGLRenderWindow> m_render_window;
    };


}