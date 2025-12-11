//
// Created by AmazingBuff on 2025/12/6.
//

#include "gui/window.h"
#include "extern/qvtk/QVTKOpenGLNativeWidget.h"
#include "io/load.h"

#include <vtkRenderer.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkCamera.h>
#include <vtkPolyData.h>
#include <vtkSTLWriter.h>
#include <vtkOBJWriter.h>
#include <vtkPLYWriter.h>
#include <vtkPolyDataWriter.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkCommand.h>
#include <vtkAxesActor.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkTextProperty.h>
#include <vtkCaptionActor2D.h>
#include <vtkProperty.h>

#include <QApplication>
#include <QMenuBar>
#include <QFileDialog>
#include <QStatusBar>
#include <QFont>
#include <QFrame>
#include <QFileInfo>
#include <QListWidget>
#include <QSplitter>
#include <QKeyEvent>
#include <QEvent>
#include <QSettings>
#include <QAction>
#include <QMenu>
#include <QLabel>
#include <QPushButton>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPainter>

namespace Amazing
{
    // Custom interactor style class to handle axis click events
    class CustomInteractorStyle : public vtkInteractorStyleTrackballCamera
    {
    public:
        static CustomInteractorStyle* New();
        vtkTypeMacro(CustomInteractorStyle, vtkInteractorStyleTrackballCamera);
        
        void SetParentWindow(Window* window) { m_parent_window = window; }
        
    protected:
        CustomInteractorStyle() : m_parent_window(nullptr) {}
        
        void OnLeftButtonDown() override
        {
            // Get mouse position
            int* click_pos = this->GetInteractor()->GetEventPosition();
            
            // Check if axis was clicked
            if (this->m_parent_window)
            {
                // Get renderer size
                int* size = this->GetInteractor()->GetRenderWindow()->GetSize();
                
                // Calculate orientation marker widget position (top right corner), matching SetViewport(0.85, 0.85, 1.0, 1.0)
                int marker_width = static_cast<int>(size[0] * 0.15);  // 15% of window width
                int marker_height = static_cast<int>(size[1] * 0.15);  // 15% of window height
                int marker_x = static_cast<int>(size[0] * 0.85);  // X coordinate starts at 85% of window width
                int marker_y = static_cast<int>(size[1] * 0.85);  // Y coordinate starts at 85% of window height
                
                // Check if click is in orientation marker widget area
                if (click_pos[0] >= marker_x && click_pos[0] <= marker_x + marker_width &&
                    click_pos[1] >= marker_y && click_pos[1] <= marker_y + marker_height)
                {
                    // Calculate relative position within marker window
                    int rel_x = click_pos[0] - (size[0] - marker_width);
                    int rel_y = click_pos[1] - (size[1] - marker_height);
                    
                    // Calculate axis regions
                    int axis_region = marker_width / 3;
                    
                    // Determine which axis was clicked
                    if (rel_x < axis_region && rel_y < axis_region)
                    {
                        // X axis clicked
                        this->m_parent_window->SetCameraToAxis(1, 0, 0);
                return;
            }
                    else if (rel_x >= axis_region && rel_x < 2 * axis_region && rel_y < axis_region)
                    {
                        // Y axis clicked
                        this->m_parent_window->SetCameraToAxis(0, 1, 0);
                        return;
                    }
                    else if (rel_x >= 2 * axis_region && rel_y < axis_region)
                    {
                        // Z axis clicked
                        this->m_parent_window->SetCameraToAxis(0, 0, 1);
                        return;
                    }
                }
            }
            
            // If no axis was clicked, call base class method
            vtkInteractorStyleTrackballCamera::OnLeftButtonDown();
        }
        
        // Override other mouse event methods to ensure default functionality
        void OnLeftButtonUp() override
        {
            vtkInteractorStyleTrackballCamera::OnLeftButtonUp();
        }
        
        // Override right button down event to use pan instead of zoom
        void OnRightButtonDown() override
        {
            // Call middle button down event to implement pan functionality
            vtkInteractorStyleTrackballCamera::OnMiddleButtonDown();
        }
        
        // Override right button up event to use pan instead of zoom
        void OnRightButtonUp() override
        {
            // Call middle button up event to implement pan functionality
            vtkInteractorStyleTrackballCamera::OnMiddleButtonUp();
        }
        
        // Disable mouse middle button functionality
        void OnMiddleButtonDown() override
        {
            // Don't call base class method, disable middle button functionality
        }
        
        void OnMiddleButtonUp() override
        {
            // Don't call base class method, disable middle button functionality
        }
        
        void OnMouseMove() override
        {
            vtkInteractorStyleTrackballCamera::OnMouseMove();
        }
        
        void OnMouseWheelForward() override
        {
            vtkInteractorStyleTrackballCamera::OnMouseWheelForward();
        }
        
        void OnMouseWheelBackward() override
        {
            vtkInteractorStyleTrackballCamera::OnMouseWheelBackward();
        }
        
    private:
        Window* m_parent_window;
    };
    
    vtkStandardNewMacro(CustomInteractorStyle);
    
    Window::Window(QWidget* parent) : QMainWindow(parent)
    {
        setWindowTitle("Shower");
        resize(1200, 600);

        m_qvtk_widget = new QVTKOpenGLNativeWidget(this);

        // Initialize member variables
        m_sidebar_widget = nullptr;
        m_model_list_widget = nullptr;
        m_model_info_label = nullptr;
        m_toggle_visibility_button = nullptr;
        m_delete_model_button = nullptr;
        m_current_model_index = -1;
        m_show_sidebar_action = nullptr;
        
        // Initialize color table drag variables
        m_color_table_dragging = false;
        m_color_table_drag_start = QPoint();
        m_color_table_offset = QPoint();

        // Read last open and export directories from config file
        QSettings settings("Amazing", "Shower");
        m_last_open_directory = settings.value("lastOpenDirectory", QDir::homePath()).toString();
        m_last_export_directory = settings.value("lastExportDirectory", QDir::homePath()).toString();

        setup_file_menu();
        setup_view_menu();
        setup_compute_menu();
        setup_vtk();
        setup_sidebar();
    }

    Window::~Window() 
    {
        // Save configuration information
        QSettings settings("Amazing", "Shower");
        settings.setValue("lastOpenDirectory", m_last_open_directory);
        settings.setValue("lastExportDirectory", m_last_export_directory);
    }
    
    void Window::showEvent(QShowEvent *event)
    {
        QMainWindow::showEvent(event);
        
        // Use singleShot to delay updating label positions, ensuring all layout and size adjustments are complete
        QTimer::singleShot(0, this, &Window::updateLabels);
    }
    
    void Window::updateLabels()
    {
        // Update all label positions to ensure they are in the correct locations
        update_operation_label_position();
        update_current_operation_label_position();
        update_status_tip_label_position();
        update_color_table_position();
    }
    
    void Window::update_color_table(const ModelInfo& model_info)
    {
        if (!model_info.is_point_cloud || !m_color_table_label)
            return;
        
        // Create a vertical color table image with transparent background
        const int color_bar_width = 30;     // 颜色条宽度
        // 将颜色条高度与窗口分辨率绑定，设置为窗口高度的50%以进一步缩短长度
        const int color_bar_height = static_cast<int>(m_qvtk_widget->height() * 0.5);
        const int label_area_width = 150;   // 数值标签区域宽度（大幅增加以避免截断）
        const int total_width = color_bar_width + label_area_width;
        const int total_height = color_bar_height;
        
        // 创建带有透明通道的图像
        QImage color_table(total_width, total_height, QImage::Format_ARGB32);
        color_table.fill(Qt::transparent);  // 设置背景为透明
        
        // Get min and max colors
        QColor min_color = model_info.min_color;
        QColor max_color = model_info.max_color;
        
        // Fill the vertical color bar with interpolated colors
        for (int y = 0; y < color_bar_height; ++y)
        {
            // 从底部（最小值）到顶部（最大值）插值
            double normalized_value = static_cast<double>(y) / color_bar_height;
            
            // Interpolate HSV values
            int min_hue, min_saturation, min_value_hsv;
            int max_hue, max_saturation, max_value_hsv;
            
            min_color.getHsv(&min_hue, &min_saturation, &min_value_hsv);
            max_color.getHsv(&max_hue, &max_saturation, &max_value_hsv);
            
            int hue = min_hue + normalized_value * (max_hue - min_hue);
            int saturation = min_saturation + normalized_value * (max_saturation - min_saturation);
            int value_hsv = min_value_hsv + normalized_value * (max_value_hsv - min_value_hsv);
            
            QColor color;
            color.setHsv(hue, saturation, value_hsv);
            
            for (int x = 0; x < color_bar_width; ++x)
            {
                color_table.setPixel(x, y, color.rgb());
            }
        }
        
        // Create a painter to draw value labels
        QPainter painter(&color_table);
        painter.setPen(Qt::white);  // 设置文本颜色为白色
        painter.setFont(QFont("Arial", 8));
        painter.setRenderHint(QPainter::Antialiasing, true);
        
        // Draw 10 segments with value labels
        const int segments = 10;
        const int segment_height = color_bar_height / segments;
        const double value_range = model_info.max_value - model_info.min_value;
        
        for (int i = 0; i <= segments; ++i)
        {
            // 计算当前分段的位置和数值
            int y = i * segment_height;
            double value = model_info.min_value + (value_range * (segments - i) / segments);
            
            // 绘制水平线（仅在颜色条区域）
            if (i < segments) {  // 最后一段不绘制线
                painter.drawLine(0, y, color_bar_width, y);
            }
            
            // 绘制数值标签，固定四位小数，使用透明背景
            QString value_str = QString::number(value, 'f', 4);
            // 计算文本矩形位置，确保不超出pixmap边界
            int text_y = y;
            if (i == 0) {
                // 第一个标签（最大值），确保文本不超出上边界
                text_y = 10;
            } else if (i == segments) {
                // 最后一个标签（最小值），确保文本不超出下边界
                text_y = color_bar_height - 10;
            }
            // 确保数值单独清晰地显示在颜色条右侧，使用完整的标签区域宽度
            QRect text_rect(color_bar_width + 5, text_y - 10, label_area_width - 5, 20);
            painter.drawText(text_rect, Qt::AlignLeft | Qt::AlignVCenter, value_str);
        }
        
        // Convert to QPixmap
        QPixmap pixmap = QPixmap::fromImage(color_table);
        
        // Create a QLabel to display the color table
        m_color_table_label->setPixmap(pixmap);
        m_color_table_label->setFixedSize(pixmap.size());
        // 重置样式表，只保留透明背景，并将文本颜色改为白色
        m_color_table_label->setStyleSheet(
            "QLabel { "
            "    background-color: transparent; "
            "    color: white; "
            "    font-size: 8px; "
            "    padding: 0px; "
            "    border-radius: 0px; "
            "}"
        );
        
        // Set text with min and max values
        QString text = QString("Min: %.2f - Max: %.2f")
                       .arg(model_info.min_value)
                       .arg(model_info.max_value);
        m_color_table_label->setToolTip(text);
        
        // Update position
        update_color_table_position();
        
        // Show the label
        m_color_table_label->setVisible(true);
    }

    void Window::setup_view_menu()
    {
        // Create View menu
        QMenu* view_menu = menuBar()->addMenu("View");
        
        // Create action to show/hide sidebar
        m_show_sidebar_action = new QAction("Show Model Info");
        m_show_sidebar_action->setCheckable(true);
        m_show_sidebar_action->setChecked(true);
        m_show_sidebar_action->setStatusTip("Toggle model information sidebar");
        connect(m_show_sidebar_action, &QAction::triggered, this, &Window::toggle_sidebar_visibility);
        
        view_menu->addAction(m_show_sidebar_action);
        
        // Add separator
        view_menu->addSeparator();
        
        // Create action to show/hide current operation text in bottom-left corner
        m_show_current_operation_label_action = new QAction("Show Current Operation Text");
        m_show_current_operation_label_action->setCheckable(true);
        m_show_current_operation_label_action->setChecked(true);
        m_show_current_operation_label_action->setStatusTip("Toggle current operation text in the bottom-left corner");
        connect(m_show_current_operation_label_action, &QAction::triggered, this, &Window::toggle_current_operation_label_visibility);
        
        view_menu->addAction(m_show_current_operation_label_action);
        
        // Create action to show/hide operation tips in bottom-right corner
        m_show_operation_label_action = new QAction("Show Operation Tips");
        m_show_operation_label_action->setCheckable(true);
        m_show_operation_label_action->setChecked(true);
        m_show_operation_label_action->setStatusTip("Toggle operation tips in the bottom-right corner");
        connect(m_show_operation_label_action, &QAction::triggered, this, &Window::toggle_operation_label_visibility);
        
        view_menu->addAction(m_show_operation_label_action);
        
        // Create action to show/hide axes widget in top-right corner
        m_show_axes_widget_action = new QAction("Show Axes Widget");
        m_show_axes_widget_action->setCheckable(true);
        m_show_axes_widget_action->setChecked(true);
        m_show_axes_widget_action->setStatusTip("Toggle axes widget in the top-right corner");
        connect(m_show_axes_widget_action, &QAction::triggered, this, [this](bool checked) {
            this->toggle_axes_widget_visibility(checked);
        });
        
        view_menu->addAction(m_show_axes_widget_action);
    }



    void Window::setup_vtk()
    {
        m_renderer = vtkSmartPointer<vtkRenderer>::New();
        m_render_window = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
        m_render_window->AddRenderer(m_renderer);
        m_qvtk_widget->setRenderWindow(m_render_window);
        
        // Set background color to gray
        m_renderer->SetBackground(0.2, 0.2, 0.2);
        
        // Enable Qt event filter to handle keyboard and mouse events
        m_qvtk_widget->installEventFilter(this);
        
        // Set default camera position
        vtkCamera* camera = m_renderer->GetActiveCamera();
        camera->SetPosition(10, 10, 10);  // Set camera position
        camera->SetFocalPoint(0, 0, 0);   // Set camera focal point
        camera->SetViewUp(0, 1, 0);       // Set camera view up direction
        
        // Create Cartesian axes
        m_axes_actor = vtkSmartPointer<vtkAxesActor>::New();
        m_axes_actor->SetTotalLength(1.0, 1.0, 1.0);  // Set total axes length
        m_axes_actor->SetShaftTypeToCylinder();  // Set shaft type to cylinder
        m_axes_actor->SetCylinderRadius(0.05);  // Set cylinder radius
        m_axes_actor->SetConeRadius(0.1);  // Set cone radius
        m_axes_actor->SetConeResolution(20);  // Set cone resolution
        m_axes_actor->SetAxisLabels(1);  // Show axis labels
        
        // Set axis label text properties
        vtkTextProperty* text_prop = m_axes_actor->GetXAxisCaptionActor2D()->GetCaptionTextProperty();
        text_prop->SetFontFamilyToArial();
        text_prop->SetFontSize(12);
        text_prop->SetBold(1);
        text_prop->SetColor(1.0, 1.0, 1.0);
        
        // Create orientation marker widget
        m_orientation_widget = vtkSmartPointer<vtkOrientationMarkerWidget>::New();
        m_orientation_widget->SetOrientationMarker(m_axes_actor);
        m_orientation_widget->SetInteractor(m_qvtk_widget->interactor());
        m_orientation_widget->SetViewport(0.85, 0.85, 1.0, 1.0);  // Set in top-right corner
        m_orientation_widget->SetEnabled(1);
        m_orientation_widget->InteractiveOn();  // Enable interactive functionality
        
        // Set custom interactor style
        vtkSmartPointer<CustomInteractorStyle> interactor_style = vtkSmartPointer<CustomInteractorStyle>::New();
        interactor_style->SetParentWindow(this);
        m_qvtk_widget->interactor()->SetInteractorStyle(interactor_style);
        
        // Create operation instruction label
        m_operation_label = new QLabel(m_qvtk_widget);
        m_operation_label->setText(
            "Operation Instructions:\n" 
            "Left Mouse: Rotate View\n" 
            "Right Mouse: Pan View\n" 
            "Mouse Wheel: Zoom View\n" 
            "R/r: Reset Camera\n" 
            "C/c: Toggle Projection Mode\n" 
            "W/S: Rotate Up/Down\n" 
            "A/D: Rotate Left/Right\n" 
            "Z/X: Zoom In/Out"
        );
        
        // Set label style, transparent background
        m_operation_label->setStyleSheet(
            "QLabel { "
            "    background-color: transparent; "
            "    color: white; "
            "    font-size: 10px; "
            "    padding: 5px; "
            "    border-radius: 3px; "
            "}"
        );
        
        // Don't set position yet, update in showEvent
        m_operation_label->setVisible(true);
        
        // Create current operation label
        m_current_operation_label = new QLabel(m_qvtk_widget);
        m_current_operation_label->setText("Current Operation: None");
        
        // Set label properties to accommodate different operation name lengths
        m_current_operation_label->setWordWrap(false); // Don't wrap text automatically
        m_current_operation_label->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed); // Prioritize width, fixed height
        m_current_operation_label->setMinimumWidth(100); // Set minimum width
        m_current_operation_label->adjustSize(); // Adjust size based on content
        
        // 设置标签样式，背景透明
        m_current_operation_label->setStyleSheet(
            "QLabel { "
            "    background-color: transparent; "
            "    color: white; "
            "    font-size: 10px; "
            "    padding: 5px; "
            "    border-radius: 3px; "
            "}"
        );
        
        // 先不设置位置，在showEvent中更新位置
        m_current_operation_label->setVisible(true);
        
        // Create projection mode label
        m_projection_label = new QLabel(m_qvtk_widget);
        
        // Set initial text based on current camera projection mode
        QString projection_text = camera->GetParallelProjection() ? "Current Projection: Parallel Projection" : "Current Projection: Perspective Projection";
        m_projection_label->setText(projection_text);
        
        // Set same style as current operation label, transparent background
        m_projection_label->setStyleSheet(
            "QLabel { "
            "    background-color: transparent; "
            "    color: white; "
            "    font-size: 10px; "
            "    padding: 5px; "
            "    border-radius: 3px; "
            "}"
        );
        
        // 先不设置位置，在showEvent中更新位置
        m_projection_label->setVisible(true);
        
        // Create status tip label
        m_status_tip_label = new QLabel(m_qvtk_widget);
        m_status_tip_label->setText("");
        
        // 设置标签样式，背景透明
        m_status_tip_label->setStyleSheet(
            "QLabel { "
            "    background-color: transparent; "
            "    color: white; "
            "    font-size: 10px; "
            "    padding: 5px; "
            "    border-radius: 3px; "
            "    text-align: left; "  // Left-aligned because it's displayed in the bottom-left corner
            "}"
        );
        
        // 先不设置位置，在showEvent中更新位置
        m_status_tip_label->setVisible(false);
        
        // Initialize status tip timer
        m_status_tip_timer = new QTimer(this);
        m_status_tip_timer->setSingleShot(true);  // Single shot
        m_status_tip_timer->setInterval(2000);  // Set display time to 2 seconds (reduced default display time)
        
        // Connect timer's timeout signal to slot function, hide status tip when timer times out
        connect(m_status_tip_timer, &QTimer::timeout, this, [this]() {
            if (m_status_tip_label) {
                m_status_tip_label->setVisible(false);
            }
        });
        
        // Create color table label
        m_color_table_label = new QLabel(m_qvtk_widget);
        m_color_table_label->setStyleSheet(
            "QLabel { "
            "    background-color: rgba(0, 0, 0, 0.7); "
            "    color: white; "
            "    font-size: 8px; "
            "    padding: 5px; "
            "    border-radius: 3px; "
            "}"
        );
        m_color_table_label->setVisible(false);
        // Install event filter to handle mouse events for color table dragging
        m_color_table_label->installEventFilter(this);
        
        // Render window
        m_render_window->Render();
    }
    
    bool Window::eventFilter(QObject* obj, QEvent* event)
    {
        if (obj == m_qvtk_widget)
        {
            // Handle keyboard events
            if (event->type() == QEvent::KeyPress)
            {
                QKeyEvent* key_event = dynamic_cast<QKeyEvent*>(event);
                if (!key_event) return false;
                vtkCamera* camera = m_renderer->GetActiveCamera();
                
                switch (key_event->key())
                {
                    case Qt::Key_R:
                        // Reset camera
                        m_current_operation_label->setText("Current Operation: Reset Camera");
                        m_current_operation_label->adjustSize(); // Adjust label size based on new text
                        update_current_operation_label_position(); // Update label position and projection mode label position
                        m_renderer->ResetCamera();
                        camera->Zoom(0.8);
                        m_render_window->Render();
                        statusBar()->showMessage("Camera reset");
                        return true;
                    case Qt::Key_C:
                        // Toggle projection mode
                        m_current_operation_label->setText("Current Operation: Toggle Projection Mode");
                        camera->SetParallelProjection(!camera->GetParallelProjection());
                        
                        // Update projection mode label content
                        if (m_projection_label)
                        {
                            QString projection_text = camera->GetParallelProjection() ? "Current Projection: Parallel Projection" : "Current Projection: Perspective Projection";
                            m_projection_label->setText(projection_text);
                        }
                        
                        m_render_window->Render();
                        statusBar()->showMessage("Projection mode changed");
                        return true;
                    case Qt::Key_W:
                        // Rotate camera up
                        m_current_operation_label->setText("Current Operation: Rotate Up");
                        m_current_operation_label->adjustSize(); // Adjust label size based on new text
                        update_current_operation_label_position(); // Update label position and projection mode label position
                        camera->Azimuth(10);
                        m_render_window->Render();
                        return true;
                    case Qt::Key_S:
                        // Rotate camera down
                        m_current_operation_label->setText("Current Operation: Rotate Down");
                        m_current_operation_label->adjustSize(); // Adjust label size based on new text
                        update_current_operation_label_position(); // Update label position and projection mode label position
                        camera->Azimuth(-10);
                        m_render_window->Render();
                        return true;
                    case Qt::Key_A:
                        // Rotate camera left
                        m_current_operation_label->setText("Current Operation: Rotate Left");
                        m_current_operation_label->adjustSize(); // Adjust label size based on new text
                        update_current_operation_label_position(); // Update label position and projection mode label position
                        camera->Elevation(10);
                        m_render_window->Render();
                        return true;
                    case Qt::Key_D:
                        // Rotate camera right
                        m_current_operation_label->setText("Current Operation: Rotate Right");
                        m_current_operation_label->adjustSize(); // Adjust label size based on new text
                        update_current_operation_label_position(); // Update label position and projection mode label position
                        camera->Elevation(-10);
                        m_render_window->Render();
                        return true;
                    case Qt::Key_Z:
                        // Zoom in
                        m_current_operation_label->setText("Current Operation: Zoom In");
                        m_current_operation_label->adjustSize(); // Adjust label size based on new text
                        update_current_operation_label_position(); // Update label position and projection mode label position
                        camera->Zoom(1.2);
                        m_render_window->Render();
                        return true;
                    case Qt::Key_X:
                        // Zoom out
                        m_current_operation_label->setText("Current Operation: Zoom Out");
                        m_current_operation_label->adjustSize(); // Adjust label size based on new text
                        update_current_operation_label_position(); // Update label position and projection mode label position
                        camera->Zoom(0.8);
                        m_render_window->Render();
                        return true;
                    default:
                        m_current_operation_label->setText("Current Operation: None");
                        break;
                }
            }
            
            // Handle mouse press event
            else if (event->type() == QEvent::MouseButtonPress)
            {
                QMouseEvent* mouse_event = dynamic_cast<QMouseEvent*>(event);
                if (!mouse_event) return false;
                
                if (mouse_event->button() == Qt::LeftButton)
                {
                    m_current_operation_label->setText("Current Operation: Rotate View");
                    m_current_operation_label->adjustSize(); // Adjust label size based on new text
                    update_current_operation_label_position(); // Update label position and projection mode label position
                }
                else if (mouse_event->button() == Qt::RightButton)
                {
                    m_current_operation_label->setText("Current Operation: Pan View");
                    m_current_operation_label->adjustSize(); // Adjust label size based on new text
                    update_current_operation_label_position(); // Update label position and projection mode label position
                }
                // 返回false，让事件继续传递给VTK交互器
                return false;
            }
            
            // Handle mouse release event
            else if (event->type() == QEvent::MouseButtonRelease)
            {
                m_current_operation_label->setText("Current Operation: None");
                m_current_operation_label->adjustSize(); // Adjust label size based on new text
                update_current_operation_label_position(); // Update label position and projection mode label position
                // 返回false，让事件继续传递给VTK交互器
                return false;
            }
            
            // Handle mouse move event
            else if (event->type() == QEvent::MouseMove)
            {
                update_operation_label_position();
                update_current_operation_label_position();
                // 返回false，让事件继续传递给VTK交互器
                return false;
            }
            // Handle wheel event
            else if (event->type() == QEvent::Wheel)
            {
                QWheelEvent* wheel_event = dynamic_cast<QWheelEvent*>(event);
                if (!wheel_event) return false;
                
                vtkCamera* camera = m_renderer->GetActiveCamera();
                double zoom_factor = wheel_event->angleDelta().y() > 0 ? 1.1 : 0.9;
                if (zoom_factor > 1.0)
                {
                    m_current_operation_label->setText("Current Operation: Zoom In");
                }
                else
                {
                    m_current_operation_label->setText("Current Operation: Zoom Out");
                }
                m_current_operation_label->adjustSize(); // 根据新文本调整标签大小
                update_current_operation_label_position(); // 更新标签位置和投影方式标签位置
                camera->Zoom(zoom_factor);
                m_render_window->Render();
                // 返回false，让事件继续传递给VTK交互器
                return false;
            }
            // Handle window resize event
            else if (event->type() == QEvent::Resize)
            {
                update_operation_label_position();
                update_current_operation_label_position();
                // Update color table size when window is resized
                if (m_current_model_index >= 0 && m_current_model_index < static_cast<int>(m_models.size())) {
                    update_color_table(m_models[m_current_model_index]);
                }
            }
        }
        
        // Handle color table drag events
        else if (obj == m_color_table_label)
        {
            if (event->type() == QEvent::MouseButtonPress)
            {
                QMouseEvent* mouse_event = dynamic_cast<QMouseEvent*>(event);
                if (mouse_event && mouse_event->button() == Qt::LeftButton)
                {
                    // Start dragging
                    m_color_table_dragging = true;
                    m_color_table_drag_start = mouse_event->globalPos();
                    m_color_table_offset = m_color_table_label->pos();
                    m_color_table_label->setCursor(Qt::ClosedHandCursor);
                    return true;
                }
            }
            else if (event->type() == QEvent::MouseMove)
            {
                if (m_color_table_dragging)
                {
                    QMouseEvent* mouse_event = dynamic_cast<QMouseEvent*>(event);
                    if (mouse_event)
                    {
                        // Calculate new position
                        QPoint delta = mouse_event->globalPos() - m_color_table_drag_start;
                        QPoint new_pos = m_color_table_offset + delta;
                        
                        // Ensure the color table stays within the parent widget bounds
                        new_pos.setX(qMax(0, qMin(new_pos.x(), m_qvtk_widget->width() - m_color_table_label->width())));
                        new_pos.setY(qMax(0, qMin(new_pos.y(), m_qvtk_widget->height() - m_color_table_label->height())));
                        
                        // Move the color table
                        m_color_table_label->move(new_pos);
                        return true;
                    }
                }
            }
            else if (event->type() == QEvent::MouseButtonRelease)
            {
                if (m_color_table_dragging)
                {
                    // End dragging
                    m_color_table_dragging = false;
                    m_color_table_label->setCursor(Qt::ArrowCursor);
                    return true;
                }
            }
            else if (event->type() == QEvent::Enter)
            {
                // Change cursor when hovering over color table
                m_color_table_label->setCursor(Qt::OpenHandCursor);
                return true;
            }
            else if (event->type() == QEvent::Leave)
            {
                // Reset cursor when leaving color table
                if (!m_color_table_dragging)
                {
                    m_color_table_label->setCursor(Qt::ArrowCursor);
                }
                return true;
            }
        }

        // Call base class event filter
        return QMainWindow::eventFilter(obj, event);
    }
    
    void Window::update_operation_label_position()
    {
        // Update operation instruction label position to always be at the bottom-right corner (bottom of widget)
        if (m_operation_label && m_qvtk_widget->isVisible())
        {
            m_operation_label->move(
                m_qvtk_widget->width() - m_operation_label->width() - 10, 
                m_qvtk_widget->height() - m_operation_label->height() - 10
            );
        }
    }
    
    void Window::update_color_table_position()
    {
        // Update color table label position to always be at the top-left corner
        if (m_color_table_label && m_qvtk_widget->isVisible())
        {
            m_color_table_label->move(10, 50); // 向下移动颜色表格
        }
    }
    
    void Window::update_current_operation_label_position()
    {
        // Update current operation label position to always be at the bottom-left corner
        if (m_current_operation_label && m_qvtk_widget->isVisible())
        {
            // First adjust label size to ensure text is not truncated
            m_current_operation_label->adjustSize();
            
            // Calculate base bottom position
            int base_bottom = m_qvtk_widget->height() - 10;
            
            // Reserve space for status tip label if visible
            int status_tip_height = 0;
            if (m_status_tip_label && m_status_tip_label->isVisible())
            {
                m_status_tip_label->adjustSize();
                status_tip_height = m_status_tip_label->height() + 15; // 15px spacing, increase gap with status tip
            }
            
            // Set current operation label position, above status tip
            int current_operation_y = base_bottom - m_current_operation_label->height() - status_tip_height;
            m_current_operation_label->move(
                10, 
                current_operation_y
            );
            
            // Update projection mode label position to always be above current operation label
            if (m_projection_label)
            {
                // First adjust projection label size
                m_projection_label->adjustSize();
                
                // Place projection label above current operation label
                int projection_y = current_operation_y - m_projection_label->height() - 10;
                m_projection_label->move(10, projection_y);
            }
        }
    }
    
    void Window::update_status_tip_label_position()
    {
        // Update status tip label position to always be at the bottom-left corner, below current operation text
        if (m_status_tip_label && m_qvtk_widget->isVisible() && m_current_operation_label)
        {
            // First adjust label size to ensure text is not truncated
            m_status_tip_label->adjustSize();
            
            // Get actual position and size of current operation label
            int current_operation_x = m_current_operation_label->x();
            int current_operation_y = m_current_operation_label->y();
            int current_operation_height = m_current_operation_label->height();
            
            // Place status tip label directly below current operation label, 5px from current operation label
            int status_tip_x = current_operation_x;
            int status_tip_y = current_operation_y + current_operation_height + 5;
            
            // Ensure status tip label does not exceed widget's bottom boundary
            if (status_tip_y + m_status_tip_label->height() > m_qvtk_widget->height())
            {
                status_tip_y = m_qvtk_widget->height() - m_status_tip_label->height() - 5;
            }
            
            m_status_tip_label->move(status_tip_x, status_tip_y);
        }
    }
    
    bool Window::event(QEvent *event)
    {
        // Handle status tip event
        if (event->type() == QEvent::StatusTip)
        {
            QStatusTipEvent *status_event = dynamic_cast<QStatusTipEvent*>(event);
            if (status_event && m_status_tip_label)
            {
                const QString &status_text = status_event->tip();
                m_status_tip_label->setText(status_text);
                
                // Only show label when there is tip content
                if (!status_text.isEmpty())
                {
                    // Update label position
                    update_status_tip_label_position();
                    m_status_tip_label->setVisible(true);
                    
                    // Start timer, hide status tip after 2 seconds
                    m_status_tip_timer->start(2000);  // Explicitly set to 2 seconds for consistency
                }
                else
                {
                    m_status_tip_label->setVisible(false);
                    m_status_tip_timer->stop();  // Stop timer if there is no tip content
                }
                
                // No need to call base class event method because we have handled it
                return true;
            }
        }
        
        // Call base class event method to handle other events
        return QMainWindow::event(event);
    }
    
    void Window::toggle_current_operation_label_visibility()
    {
        // Toggle visibility of current operation text in bottom-left corner
        bool visible = m_current_operation_label->isVisible();
        m_current_operation_label->setVisible(!visible);
        if (m_projection_label)
        {
            m_projection_label->setVisible(!visible);
        }
    }
    
    void Window::toggle_operation_label_visibility()
    {
        // Toggle visibility of operation instructions in bottom-right corner
        bool visible = m_operation_label->isVisible();
        m_operation_label->setVisible(!visible);
    }
    
    void Window::toggle_axes_widget_visibility(bool checked)
    {
        // Set visibility of coordinate axes in top-right corner based on checked parameter
        m_orientation_widget->SetEnabled(checked ? 1 : 0);
        
        // Also control visibility of axes actor
        m_axes_actor->SetVisibility(checked ? 1 : 0);
        
        m_render_window->Render();
    }
    
    void Window::SetCameraToAxis(double x, double y, double z)
    {
        // Set camera position to view model from specified axis direction
        vtkCamera* camera = m_renderer->GetActiveCamera();
        
        // Set camera position based on specified axis direction
        double distance = 10.0;  // Distance from camera to focal point
        camera->SetPosition(x * distance, y * distance, z * distance);
        camera->SetFocalPoint(0, 0, 0);  // Keep focal point at origin
        
        // Set camera up direction to ensure correct view
        if (x == 1.0)  // Positive X-axis direction
        {
            camera->SetViewUp(0, 0, 1);
            m_current_operation_label->setText("Current Operation: X-axis View");
            m_current_operation_label->adjustSize(); // Adjust label size based on new text
            update_current_operation_label_position(); // Update label position and projection mode label position
        }
        else if (x == -1.0)  // Negative X-axis direction
        {
            camera->SetViewUp(0, 0, -1);
            m_current_operation_label->setText("Current Operation: X-axis View");
            m_current_operation_label->adjustSize(); // Adjust label size based on new text
            update_current_operation_label_position(); // Update label position and projection mode label position
        }
        else if (y == 1.0)  // Positive Y-axis direction
        {
            camera->SetViewUp(0, 0, 1);
            m_current_operation_label->setText("Current Operation: Y-axis View");
            m_current_operation_label->adjustSize(); // Adjust label size based on new text
            update_current_operation_label_position(); // Update label position and projection mode label position
        }
        else if (y == -1.0)  // Negative Y-axis direction
        {
            camera->SetViewUp(0, 0, -1);
            m_current_operation_label->setText("Current Operation: Y-axis View");
            m_current_operation_label->adjustSize(); // Adjust label size based on new text
            update_current_operation_label_position(); // Update label position and projection mode label position
        }
        else if (z == 1.0)  // Positive Z-axis direction
        {
            camera->SetViewUp(0, 1, 0);
            m_current_operation_label->setText("Current Operation: Z-axis View");
            m_current_operation_label->adjustSize(); // Adjust label size based on new text
            update_current_operation_label_position(); // Update label position and projection mode label position
        }
        else if (z == -1.0)  // Negative Z-axis direction
        {
            camera->SetViewUp(0, -1, 0);
            m_current_operation_label->setText("Current Operation: Z-axis View");
            m_current_operation_label->adjustSize(); // Adjust label size based on new text
            update_current_operation_label_position(); // Update label position and projection mode label position
        }
        
        // Update rendering
        m_render_window->Render();
    }

    void Window::toggle_sidebar_visibility()
    {
        if (m_sidebar_widget && m_show_sidebar_action)
        {
            bool visible = m_show_sidebar_action->isChecked();
            m_sidebar_widget->setVisible(visible);
            
            // 调整splitter大小以适应边栏的显示/隐藏
            if (m_splitter)
            {
                QList<int> sizes = m_splitter->sizes();
                int total_width = sizes[0] + sizes[1];
                
                if (visible)
                {
                    // 如果要显示边栏，设置其宽度为最小宽度或上次的宽度
                    int sidebar_width = m_sidebar_widget->minimumWidth();
                    sizes[0] = sidebar_width;
                    sizes[1] = total_width - sidebar_width;
                }
                else
                {
                    // 如果要隐藏边栏，将其宽度分配给3D视图
                    sizes[1] = total_width;
                    sizes[0] = 0;
                }
                
                m_splitter->setSizes(sizes);
            }
        }
    }
    
    void Window::on_splitter_moved(int pos, int index)
    {
        if (index == 0 && m_sidebar_widget && m_show_sidebar_action)
        {
            // 获取splitter各部分的大小
            QList<int> sizes = m_splitter->sizes();
            int sidebar_width = sizes[0];
            int min_width = m_sidebar_widget->minimumWidth();
            
            // 拖动到小于最小宽度时，限制在最小宽度
            if (sidebar_width < min_width && sidebar_width > 20)
            {
                sizes[0] = min_width;
                sizes[1] = m_splitter->width() - min_width;
                m_splitter->setSizes(sizes);
            }
            else if (!m_sidebar_widget->isVisible() && sidebar_width >= min_width)
            {
                // 如果边栏是隐藏的但被拖动显示了，更新可见性和菜单状态
                m_sidebar_widget->setVisible(true);
                m_show_sidebar_action->setChecked(true);
            }
        }
    }
    
    void Window::check_sidebar_visibility()
    {
        if (!m_sidebar_widget || !m_show_sidebar_action)
            return;
            
        // 方法1：检查边栏的位置是否在主窗口之外
        QPoint sidebar_global_pos = m_sidebar_widget->mapToGlobal(QPoint(0, 0));
        QPoint window_global_pos = this->mapToGlobal(QPoint(0, 0));
        
        // 方法2：检查边栏的宽度是否被压缩到很小
        QList<int> sizes = m_splitter->sizes();
        int sidebar_width = sizes[0];
        
        // 如果边栏左边缘超出主窗口左边缘，或者宽度小于15像素，自动隐藏
        if (sidebar_global_pos.x() < window_global_pos.x() || sidebar_width < 15)
        {
            if (m_sidebar_widget->isVisible())
            {
                m_sidebar_widget->setVisible(false);
                m_show_sidebar_action->setChecked(false);
                
                // 调整splitter大小，将隐藏的边栏宽度分配给3D视图
                sizes[1] = sizes[1] + sizes[0];
                sizes[0] = 0;
                m_splitter->setSizes(sizes);
            }
        }
        // 如果边栏有足够宽度且在窗口内，但处于隐藏状态，自动显示
        else if (sidebar_width >= m_sidebar_widget->minimumWidth() && !m_sidebar_widget->isVisible())
        {
            m_sidebar_widget->setVisible(true);
            m_show_sidebar_action->setChecked(true);
        }
    }

    void Window::export_model()
    {
        if (m_current_model_index < 0 || m_current_model_index >= static_cast<int>(m_models.size()))
        {
            statusBar()->showMessage("No model selected to export.");
            return;
        }
        
        // 使用专门的导出目录作为初始目录
        QString filename = QFileDialog::getSaveFileName(this, "Export Model", m_last_export_directory,
                                                       "STL Files (*.stl);;OBJ Files (*.obj);;PLY Files (*.ply);;VTK Files (*.vtk)");
        
        if (filename.isEmpty())
            return;
        
        // 更新上次导出目录为当前文件所在目录
        QFileInfo file_info(filename);
        m_last_export_directory = file_info.path();
        
        // 保存到配置文件
        QSettings settings("Amazing", "Shower");
        settings.setValue("lastExportDirectory", m_last_export_directory);
        
        statusBar()->showMessage("Exporting " + filename + "...");
        
        // 获取当前模型信息
        const ModelInfo& model_info = m_models[m_current_model_index];
        
        // 导出模型
        bool success = false;
        std::string file_extension = file_info.suffix().toStdString();
        
        // 获取模型的PolyData
        vtkPolyData* poly_data = nullptr;
        if (model_info.actor->GetMapper())
        {
            vtkPolyDataMapper* mapper = vtkPolyDataMapper::SafeDownCast(model_info.actor->GetMapper());
            if (mapper)
            {
                poly_data = vtkPolyData::SafeDownCast(mapper->GetInput());
            }
        }
        
        if (!poly_data)
        {
            statusBar()->showMessage("Failed to export model: Cannot get poly data.");
            return;
        }
        
        // 根据文件扩展名选择合适的导出器
        if (file_extension == "stl" || file_extension == "STL")
        {
            auto writer = vtkSmartPointer<vtkSTLWriter>::New();
            writer->SetFileName(filename.toStdString().c_str());
            writer->SetInputData(poly_data);
            success = (writer->Write() == 1);
        }
        else if (file_extension == "obj" || file_extension == "OBJ")
        {
            auto writer = vtkSmartPointer<vtkOBJWriter>::New();
            writer->SetFileName(filename.toStdString().c_str());
            writer->SetInputData(poly_data);
            success = (writer->Write() == 1);
        }
        else if (file_extension == "ply" || file_extension == "PLY")
        {
            auto writer = vtkSmartPointer<vtkPLYWriter>::New();
            writer->SetFileName(filename.toStdString().c_str());
            writer->SetInputData(poly_data);
            success = (writer->Write() == 1);
        }
        else if (file_extension == "vtk" || file_extension == "VTK")
        {
            auto writer = vtkSmartPointer<vtkPolyDataWriter>::New();
            writer->SetFileName(filename.toStdString().c_str());
            writer->SetInputData(poly_data);
            success = (writer->Write() == 1);
        }
        else
        {
            statusBar()->showMessage("Failed to export model: Unsupported file format.");
            return;
        }
        
        // 根据导出结果显示状态信息
        if (success)
        {
            statusBar()->showMessage("Model exported successfully to " + filename);
        }
        else
        {
            statusBar()->showMessage("Failed to export model to " + filename);
        }
    }

    void Window::delete_model()
    {
        if (m_current_model_index < 0 || m_current_model_index >= static_cast<int>(m_models.size()))
        {
            statusBar()->showMessage("No model selected to delete.");
            return;
        }
        
        // 保存当前索引
        int deleted_index = m_current_model_index;
        
        // 获取当前模型信息
        const ModelInfo& model_info = m_models[deleted_index];
        
        // 从渲染器中移除模型
        m_renderer->RemoveActor(model_info.actor);
        m_render_window->Render();
        
        // 从模型向量中移除
        m_models.erase(m_models.begin() + deleted_index);
        
        // 从模型列表中移除
        QListWidgetItem* item = m_model_list_widget->takeItem(deleted_index);
        delete item; // 确保正确释放内存
        
        // 更新当前模型索引
        m_current_model_index = -1;
        
        // 更新UI
        m_toggle_visibility_button->setEnabled(false);
        m_delete_model_button->setEnabled(false);
        m_model_info_label->setText("No model loaded");
        
        // 如果还有其他模型，选择下一个或前一个模型
        if (!m_models.empty())
        {
            int new_index = deleted_index;
            if (new_index >= static_cast<int>(m_models.size()))
            {
                new_index = m_models.size() - 1;
            }
            
            m_model_list_widget->setCurrentRow(new_index);
            m_current_model_index = new_index;
            
            // 更新按钮状态和模型信息
            ModelInfo& new_model = m_models[new_index];
            bool visible = new_model.actor->GetVisibility();
            m_toggle_visibility_button->setText(visible ? "Hide Model" : "Show Model");
            m_toggle_visibility_button->setEnabled(true);
            m_delete_model_button->setEnabled(true);
            update_model_info(new_model);
        }
        
        statusBar()->showMessage("Model deleted successfully.");
    }

    void Window::setup_file_menu()
    {
        QAction* open_action = new QAction("Open");
        open_action->setShortcuts(QKeySequence::Open);
        open_action->setStatusTip("Open a 3D model file (replace current)");
        connect(open_action, &QAction::triggered, this, &Window::open_file);

        QAction* import_action = new QAction("Import Model");
        import_action->setStatusTip("Import a 3D model file (add to current)");
        connect(import_action, &QAction::triggered, this, &Window::import_model);

        QAction* export_action = new QAction("Export Model");
        export_action->setStatusTip("Export the current 3D model");
        connect(export_action, &QAction::triggered, this, &Window::export_model);

        QAction* exit_action = new QAction("Exit");
        exit_action->setShortcuts(QKeySequence::Quit);
        exit_action->setStatusTip("Exit the application");
        connect(exit_action, &QAction::triggered, this, &QApplication::quit);

        QMenu* file_menu = menuBar()->addMenu("File");
        file_menu->addAction(open_action);
        file_menu->addAction(import_action);
        file_menu->addAction(export_action);
        file_menu->addSeparator();
        file_menu->addAction(exit_action);
    }

    void Window::setup_compute_menu()
    {
        // Create Compute menu
        QMenu* compute_menu = menuBar()->addMenu("Compute");
        
        // Create Cloudify action
        QAction* cloudify_action = new QAction("Cloudify");
        cloudify_action->setStatusTip("Convert selected mesh to point cloud");
        connect(cloudify_action, &QAction::triggered, this, &Window::cloudify_model);
        
        compute_menu->addAction(cloudify_action);
    }

    void Window::setup_sidebar()
    {
        // 创建一个新的QSplitter作为中央组件
        m_splitter = new QSplitter(Qt::Horizontal, this);
        
        // 创建侧边栏组件
        m_sidebar_widget = new QWidget();
        QVBoxLayout* sidebar_layout = new QVBoxLayout(m_sidebar_widget);
        
        // 添加标题
        QLabel* title_label = new QLabel("Model Information");
        QFont title_font = title_label->font();
        title_font.setBold(true);
        title_font.setPointSize(12);
        title_label->setFont(title_font);
        title_label->setAlignment(Qt::AlignCenter);
        sidebar_layout->addWidget(title_label);
        
        // 添加模型列表
        QLabel* list_title = new QLabel("Loaded Models:");
        sidebar_layout->addWidget(list_title);
        
        m_model_list_widget = new QListWidget();
        connect(m_model_list_widget, &QListWidget::currentRowChanged, this, &Window::on_model_selected);
        sidebar_layout->addWidget(m_model_list_widget, 2);  // 设置较大的拉伸因子，确保模型列表有足够高度
        
        // 添加分隔线
        QFrame* separator = new QFrame();
        separator->setFrameShape(QFrame::HLine);
        separator->setFrameShadow(QFrame::Sunken);
        sidebar_layout->addWidget(separator);
        
        // 添加模型信息显示区域
        m_model_info_label = new QLabel("No model loaded");
        m_model_info_label->setWordWrap(true);
        m_model_info_label->setAlignment(Qt::AlignTop);
        sidebar_layout->addWidget(m_model_info_label, 1);  // 设置拉伸因子，确保信息显示区域有足够高度
        
        // 添加分隔线
        QFrame* separator2 = new QFrame();
        separator2->setFrameShape(QFrame::HLine);
        separator2->setFrameShadow(QFrame::Sunken);
        sidebar_layout->addWidget(separator2);
        
        // 添加点云控制hub
        setup_point_cloud_hub();
        sidebar_layout->addWidget(m_point_cloud_hub);
        
        // 添加模型可见性控制按钮
        m_toggle_visibility_button = new QPushButton("Hide Model");
        m_toggle_visibility_button->setEnabled(false);
        connect(m_toggle_visibility_button, &QPushButton::clicked, this, &Window::toggle_model_visibility);
        sidebar_layout->addWidget(m_toggle_visibility_button);
        
        // 添加删除模型按钮
        m_delete_model_button = new QPushButton("Delete Model");
        m_delete_model_button->setEnabled(false);
        connect(m_delete_model_button, &QPushButton::clicked, this, &Window::delete_model);
        sidebar_layout->addWidget(m_delete_model_button);
        
        // 设置侧边栏的最小和最大宽度
        m_sidebar_widget->setMinimumWidth(200);
        m_sidebar_widget->setMaximumWidth(600); // 增加最大宽度限制，允许用户拉得更宽
        
        // 启用边栏的自动隐藏功能，当宽度太小或被拖动到窗口外时会隐藏
        
        // 设置splitter的手柄样式，使其更明显
        m_splitter->setHandleWidth(6);
        m_splitter->setChildrenCollapsible(false); // 防止子组件被完全折叠
        
        // 设置splitter的拉伸因子，确保3D视图可以自动拉伸
        m_splitter->setStretchFactor(1, 1); // 3D视图可以拉伸
        m_splitter->setStretchFactor(0, 0); // 边栏不自动拉伸
        
        // 将组件添加到splitter
        m_splitter->addWidget(m_sidebar_widget);
        m_splitter->addWidget(m_qvtk_widget);
        
        // 设置初始分割比例，侧边栏占300像素宽度
        m_splitter->setSizes({300, width() - 300});
        
        // 连接splitter移动信号
        connect(m_splitter, &QSplitter::splitterMoved, this, &Window::on_splitter_moved);
        connect(m_splitter, &QSplitter::splitterMoved, this, &Window::check_sidebar_visibility);
        
        // 设置中央控件
        setCentralWidget(m_splitter);
    }



    void Window::open_file()
    {
        // 使用上次打开的目录作为初始目录
        QString const filename = QFileDialog::getOpenFileName(this, "Open 3D Model", m_last_open_directory, "3D Models (*.stl *.obj *.ply *.vtk)");
        if (filename.isEmpty())
            return;

        // 更新上次打开目录为当前文件所在目录
        QFileInfo file_info(filename);
        m_last_open_directory = file_info.path();
        
        // 保存到配置文件
        QSettings settings("Amazing", "Shower");
        settings.setValue("lastOpenDirectory", m_last_open_directory);

        // 使用自定义status tip标签显示加载状态
        if (m_status_tip_label) {
            m_status_tip_label->setText("Loading " + filename + "...");
            update_status_tip_label_position();
            m_status_tip_label->setVisible(true);
            
            // 启动定时器，2秒后隐藏status tip
            m_status_tip_timer->start(2000);
        }

        // 清除现有模型
        m_models.clear();
        m_model_list_widget->clear();
        m_current_model_index = -1;
        m_renderer->RemoveAllViewProps();
        
        // 渲染窗口以清除旧内容
        m_render_window->Render();

        // 加载新模型
        vtkSmartPointer<vtkPolyData> const poly_data = IO::load_model(filename.toUtf8().constData());
        if (!poly_data)
        {
            // 使用自定义status tip标签显示失败状态
            if (m_status_tip_label) {
                m_status_tip_label->setText("Failed to load " + filename);
                update_status_tip_label_position();
                m_status_tip_label->setVisible(true);
                
                // 启动定时器，2秒后隐藏status tip
                m_status_tip_timer->start(2000);
            }
            return;
        }

        // 创建映射器和actor
        vtkSmartPointer<vtkPolyDataMapper> mapper(vtkPolyDataMapper::New());
        mapper->SetInputData(poly_data);

        vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
        actor->SetMapper(mapper);
        actor->SetVisibility(true);

        // 添加到渲染器
        m_renderer->AddActor(actor);

        // 重置相机位置以适应模型
        m_renderer->ResetCamera();
        m_renderer->GetActiveCamera()->Zoom(0.8);

        // 更新渲染
        m_render_window->Render();

        // 创建模型信息并添加到列表
        ModelInfo model_info;
        model_info.filename = file_info.fileName();
        model_info.filepath = filename;
        model_info.actor = actor;
        model_info.num_points = poly_data->GetNumberOfPoints();
        model_info.num_cells = poly_data->GetNumberOfCells();
        model_info.num_vertices = poly_data->GetNumberOfVerts();
        model_info.num_lines = poly_data->GetNumberOfLines();
        model_info.num_polygons = poly_data->GetNumberOfPolys();
        model_info.is_point_cloud = false;
        model_info.min_value = 0.0;
        model_info.max_value = 0.0;
        model_info.lower_threshold = 0.0;
        model_info.upper_threshold = 0.0;
        model_info.original_poly_data = nullptr;
        model_info.filtered_poly_data = nullptr;

        m_models.push_back(model_info);
        add_model_to_list(model_info);
        
        // 使用自定义status tip标签显示成功状态
        if (m_status_tip_label) {
            m_status_tip_label->setText("Loaded " + filename);
            update_status_tip_label_position();
            m_status_tip_label->setVisible(true);
            
            // 启动定时器，2秒后隐藏status tip
            m_status_tip_timer->start(2000);
        }

        // 选择新加载的模型
        m_model_list_widget->setCurrentRow(0);
        m_current_model_index = 0;
        update_model_info(poly_data, filename);
        m_toggle_visibility_button->setEnabled(true);

        statusBar()->showMessage("Loaded " + filename);
    }

    void Window::import_model()
    {
        // 使用上次打开的目录作为初始目录
        QString const filename = QFileDialog::getOpenFileName(this, "Import 3D Model", m_last_open_directory, "3D Models (*.stl *.obj *.ply *.vtk)");
        if (filename.isEmpty())
            return;

        // 更新上次打开目录为当前文件所在目录
        QFileInfo file_info(filename);
        m_last_open_directory = file_info.path();
        
        // 保存到配置文件
        QSettings settings("Amazing", "Shower");
        settings.setValue("lastOpenDirectory", m_last_open_directory);

        // 使用自定义status tip标签显示加载状态
        if (m_status_tip_label) {
            m_status_tip_label->setText("Loading " + filename + "...");
            update_status_tip_label_position();
            m_status_tip_label->setVisible(true);
            
            // 启动定时器，2秒后隐藏status tip
            m_status_tip_timer->start(2000);
        }

        // 加载模型
        vtkSmartPointer<vtkPolyData> const poly_data = IO::load_model(filename.toUtf8().constData());
        if (!poly_data)
        {
            // 使用自定义status tip标签显示失败状态
            if (m_status_tip_label) {
                m_status_tip_label->setText("Failed to load " + filename);
                update_status_tip_label_position();
                m_status_tip_label->setVisible(true);
                
                // 启动定时器，2秒后隐藏status tip
                m_status_tip_timer->start(2000);
            }
            return;
        }

        // 创建映射器和actor
        vtkSmartPointer<vtkPolyDataMapper> mapper(vtkPolyDataMapper::New());
        mapper->SetInputData(poly_data);

        vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
        actor->SetMapper(mapper);
        actor->SetVisibility(true);

        // 添加到渲染器
        m_renderer->AddActor(actor);

        // 更新渲染
        m_render_window->Render();

        // 创建模型信息并添加到列表
        ModelInfo model_info;
        model_info.filename = file_info.fileName();
        model_info.filepath = filename;
        model_info.actor = actor;
        model_info.num_points = poly_data->GetNumberOfPoints();
        model_info.num_cells = poly_data->GetNumberOfCells();
        model_info.num_vertices = poly_data->GetNumberOfVerts();
        model_info.num_lines = poly_data->GetNumberOfLines();
        model_info.num_polygons = poly_data->GetNumberOfPolys();
        model_info.is_point_cloud = false;
        model_info.min_value = 0.0;
        model_info.max_value = 0.0;
        model_info.lower_threshold = 0.0;
        model_info.upper_threshold = 0.0;
        model_info.original_poly_data = nullptr;
        model_info.filtered_poly_data = nullptr;

        m_models.push_back(model_info);
        add_model_to_list(model_info);

        // 如果没有选中模型，则选择新导入的模型
        if (m_current_model_index == -1)
        {
            m_model_list_widget->setCurrentRow(m_models.size() - 1);
            m_current_model_index = m_models.size() - 1;
            update_model_info(poly_data, filename);
            m_toggle_visibility_button->setEnabled(true);
        }

        // 使用自定义status tip标签显示成功状态
        if (m_status_tip_label) {
            m_status_tip_label->setText("Imported " + filename);
            update_status_tip_label_position();
            m_status_tip_label->setVisible(true);
            
            // 启动定时器，2秒后隐藏status tip
            m_status_tip_timer->start(2000);
        }
    }

    void Window::toggle_model_visibility()
    {
        if (m_current_model_index >= 0 && m_current_model_index < m_models.size() && m_toggle_visibility_button)
        {
            ModelInfo& model = m_models[m_current_model_index];
            bool visible = model.actor->GetVisibility();
            bool new_visible = !visible;
            model.actor->SetVisibility(new_visible);
            m_render_window->Render();
            
            // 更新按钮状态
            m_toggle_visibility_button->setText(visible ? "Show Model" : "Hide Model");
            
            // 更新列表项的显示
            QListWidgetItem* item = m_model_list_widget->item(m_current_model_index);
            if (item)
            {
                QString item_text = model.filename;
                if (!new_visible) { // 使用切换后的状态判断
                    item_text += " (Hidden)";
                }
                item->setText(item_text);
            }
        }
    }

    void Window::on_model_selected(int index)
    {
        if (index >= 0 && index < m_models.size())
        {
            m_current_model_index = index;
            ModelInfo& model = m_models[index];
            
            // 更新模型信息
            update_model_info(model);
            
            // 更新按钮状态
            bool visible = model.actor->GetVisibility();
            m_toggle_visibility_button->setText(visible ? "Hide Model" : "Show Model");
            m_toggle_visibility_button->setEnabled(true);
            m_delete_model_button->setEnabled(true);
            
            // 更新列表项的显示
            QListWidgetItem* item = m_model_list_widget->item(index);
            if (item)
            {
                QString item_text = model.filename;
                if (!visible) {
                    item_text += " (Hidden)";
                }
                item->setText(item_text);
            }
            
            // 更新点云控制hub的可见性
            update_point_cloud_hub_visibility();
            
            // 控制颜色表格的显示
            if (model.is_point_cloud)
            {
                update_color_table(model);
            }
            else
            {
                if (m_color_table_label)
                    m_color_table_label->setVisible(false);
            }
        }
        else
        {
            m_current_model_index = -1;
            m_model_info_label->setText("No model selected");
            m_toggle_visibility_button->setEnabled(false);
            m_delete_model_button->setEnabled(false);
            
            // 更新点云控制hub的可见性
            update_point_cloud_hub_visibility();
            
            // 隐藏颜色表格
            if (m_color_table_label)
                m_color_table_label->setVisible(false);
        }
    }

    void Window::add_model_to_list(const ModelInfo& model_info)
    {
        QListWidgetItem* item = new QListWidgetItem(model_info.filename);
        m_model_list_widget->addItem(item);
    }

    void Window::update_model_info(const ModelInfo& model_info)
    {
        if (!m_model_info_label)
            return;

        // 构建信息文本
        QString info_text = QString(
            "Model Name: %1\n" 
            "File Path: %2\n" 
            "\n" 
            "Model Statistics:\n" 
            "Points: %3\n" 
            "Cells: %4\n" 
            "Vertices: %5\n" 
            "Lines: %6\n" 
            "Polygons: %7\n"
        ).arg(model_info.filename, model_info.filepath, QString::number(model_info.num_points), QString::number(model_info.num_cells),
              QString::number(model_info.num_vertices), QString::number(model_info.num_lines), QString::number(model_info.num_polygons));

        // 更新标签内容
        m_model_info_label->setText(info_text);
    }

    void Window::update_model_info(vtkSmartPointer<vtkPolyData> poly_data, const QString& filename)
    {
        if (!poly_data || !m_model_info_label)
            return;

        // 获取模型基本信息
        vtkIdType num_points = poly_data->GetNumberOfPoints();
        vtkIdType num_cells = poly_data->GetNumberOfCells();
        vtkIdType num_vertices = poly_data->GetNumberOfVerts();
        vtkIdType num_lines = poly_data->GetNumberOfLines();
        vtkIdType num_polygons = poly_data->GetNumberOfPolys();

        // 获取文件名（不包含路径）
        QFileInfo file_info(filename);
        QString model_name = file_info.fileName();

        // 构建信息文本
        QString info_text = QString(
            "Model Name: %1\n" 
            "File Path: %2\n" 
            "\n" 
            "Model Statistics:\n" 
            "Points: %3\n" 
            "Cells: %4\n" 
            "Vertices: %5\n" 
            "Lines: %6\n" 
            "Polygons: %7\n"
        ).arg(model_name, filename, QString::number(num_points), QString::number(num_cells),
              QString::number(num_vertices), QString::number(num_lines), QString::number(num_polygons));

        // 更新标签内容
        m_model_info_label->setText(info_text);
    }

    void Window::cloudify_model()
    {
        // Check if a model is selected
        if (m_current_model_index < 0 || m_current_model_index >= static_cast<int>(m_models.size()))
        {
            statusBar()->showMessage("No model selected to cloudify.");
            return;
        }

        // Get current model info
        const ModelInfo& original_model = m_models[m_current_model_index];
        
        // Get the actor's mapper and input data
        vtkActor* actor = original_model.actor;
        if (!actor || !actor->GetMapper())
        {
            statusBar()->showMessage("Failed to get model data.");
            return;
        }

        vtkPolyDataMapper* mapper = vtkPolyDataMapper::SafeDownCast(actor->GetMapper());
        if (!mapper)
        {
            statusBar()->showMessage("Failed to get model mapper.");
            return;
        }

        vtkPolyData* original_poly_data = vtkPolyData::SafeDownCast(mapper->GetInput());
        if (!original_poly_data)
        {
            statusBar()->showMessage("Failed to get model poly data.");
            return;
        }

        // Create a new polydata for the point cloud
        vtkSmartPointer<vtkPolyData> point_cloud = vtkSmartPointer<vtkPolyData>::New();
        
        // Copy points from original model
        vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
        points->DeepCopy(original_poly_data->GetPoints());
        point_cloud->SetPoints(points);
        
        // Create vertices for each point (no cells, just points)
        vtkSmartPointer<vtkCellArray> vertices = vtkSmartPointer<vtkCellArray>::New();
        for (vtkIdType i = 0; i < points->GetNumberOfPoints(); ++i)
        {
            vertices->InsertNextCell(1);
            vertices->InsertCellPoint(i);
        }
        point_cloud->SetVerts(vertices);

        // Create a new actor for the point cloud
        vtkSmartPointer<vtkPolyDataMapper> point_mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        point_mapper->SetInputData(point_cloud);

        vtkSmartPointer<vtkActor> point_actor = vtkSmartPointer<vtkActor>::New();
        point_actor->SetMapper(point_mapper);
        point_actor->SetVisibility(true);
        
        // Make point cloud more visible (larger points)
        vtkProperty* property = point_actor->GetProperty();
        if (property)
        {
            property->SetPointSize(2.0);
        }

        // Add the new actor to the renderer
        m_renderer->AddActor(point_actor);

        // Update rendering
        m_render_window->Render();

        // Create model info for the point cloud
        ModelInfo cloud_info;
        
        // Create filename with "_cloudify" suffix
        QFileInfo original_file_info(original_model.filename);
        QString base_name = original_file_info.baseName();
        QString suffix = original_file_info.completeSuffix();
        cloud_info.filename = base_name + "_cloudify." + suffix;
        
        // Use original file path but with new filename
        QFileInfo original_path_info(original_model.filepath);
        cloud_info.filepath = original_path_info.path() + "/" + cloud_info.filename;
        
        cloud_info.actor = point_actor;
        cloud_info.num_points = point_cloud->GetNumberOfPoints();
        cloud_info.num_cells = point_cloud->GetNumberOfCells();
        cloud_info.num_vertices = point_cloud->GetNumberOfVerts();
        cloud_info.num_lines = point_cloud->GetNumberOfLines();
        cloud_info.num_polygons = point_cloud->GetNumberOfPolys();
        
        // Set as point cloud
        cloud_info.is_point_cloud = true;
        
        // Save original and filtered poly data
        cloud_info.original_poly_data = point_cloud;
        cloud_info.filtered_poly_data = vtkSmartPointer<vtkPolyData>::New();
        cloud_info.filtered_poly_data->DeepCopy(point_cloud);
        
        // Generate random values for each point
        generate_random_values(cloud_info);
        
        // Apply color mapping
        apply_color_mapping(cloud_info);

        // Add to models list and update UI
        m_models.push_back(cloud_info);
        add_model_to_list(cloud_info);

        // Select the new point cloud in the list
        int new_index = m_models.size() - 1;
        m_model_list_widget->setCurrentRow(new_index);
        m_current_model_index = new_index;
        
        // Update UI
        m_toggle_visibility_button->setEnabled(true);
        m_delete_model_button->setEnabled(true);
        
        statusBar()->showMessage("Model cloudified successfully.");
    }
}