//
// Created by AmazingBuff on 2025/12/6.
//

#pragma once

#include <QMainWindow>
#include <QString>
#include <QDockWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QListWidgetItem>
#include <QSettings>
#include <QSplitter>
#include <QTimer>
#include <QColorDialog>
#include <QSlider>
#include <vtkSmartPointer.h>
#include <vtkPolyData.h>
#include <vector>
#include "app_export.h"

class QVTKOpenGLNativeWidget;
class vtkRenderer;
class vtkGenericOpenGLRenderWindow;
class vtkRenderWindowInteractor;
class vtkActor;
class vtkPolyData;
class vtkAxesActor;
class vtkOrientationMarkerWidget;
class vtkProperty;

// 模型信息结构体，用于存储每个导入模型的信息
struct ModelInfo
{
    QString filename;          // 文件名
    QString filepath;          // 文件路径
    vtkSmartPointer<vtkActor> actor;        // 模型的actor
    vtkIdType num_points;      // 点数
    vtkIdType num_cells;       // 单元数
    vtkIdType num_vertices;    // 顶点数
    vtkIdType num_lines;       // 线条数
    vtkIdType num_polygons;    // 多边形数
    bool is_point_cloud;       // 是否是点云
    std::vector<double> random_values; // 每个点的随机值
    double min_value;          // 随机值的最小值
    double max_value;          // 随机值的最大值
    QColor min_color;          // 最小值对应的颜色
    QColor max_color;          // 最大值对应的颜色
    double lower_threshold;    // 下阈值
    double upper_threshold;    // 上阈值
    vtkSmartPointer<vtkPolyData> original_poly_data; // 原始点云数据
    vtkSmartPointer<vtkPolyData> filtered_poly_data;  // 过滤后的点云数据
};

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
        void import_model();
        void export_model();
        void delete_model();
        void toggle_model_visibility();
        void on_model_selected(int index);
        void toggle_sidebar_visibility();
        void on_splitter_moved(int pos, int index);
        void check_sidebar_visibility();
        void toggle_current_operation_label_visibility();
        void toggle_operation_label_visibility();
        void toggle_axes_widget_visibility(bool checked);
        void cloudify_model();
        
        // Point cloud control hub slots
        void update_point_cloud_filter();
        void update_point_cloud_colors();
        void on_min_color_changed(const QColor& color);
        void on_max_color_changed(const QColor& color);
        void on_threshold_range_changed(double lower, double upper);
    
    protected:
        bool eventFilter(QObject* obj, QEvent* event) override;
        void showEvent(QShowEvent *event) override;
        bool event(QEvent *event) override;
        void updateLabels();
    
    private:
        void setup_vtk();
        void setup_file_menu();
        void setup_view_menu();
        void setup_compute_menu();
        void setup_sidebar();
        void update_model_info(vtkSmartPointer<vtkPolyData> poly_data, const QString& filename);
        void update_model_info(const ModelInfo& model_info);
        void add_model_to_list(const ModelInfo& model_info);
        void update_operation_label_position();
        void update_current_operation_label_position();
        void update_status_tip_label_position();
        void update_color_table_position();
        void update_color_table(const ModelInfo& model_info);
        
        // 设置相机视角到指定轴方向
        void SetCameraToAxis(double x, double y, double z);
        
        // 声明CustomInteractorStyle为友元类，以便它可以访问私有方法
        friend class CustomInteractorStyle;
    
    private:
        QVTKOpenGLNativeWidget* m_qvtk_widget;
        vtkSmartPointer<vtkRenderer> m_renderer;
        vtkSmartPointer<vtkGenericOpenGLRenderWindow> m_render_window;
        vtkSmartPointer<vtkAxesActor> m_axes_actor;
        vtkSmartPointer<vtkOrientationMarkerWidget> m_orientation_widget;
        QLabel* m_operation_label;  // 显示操作说明的标签
        QLabel* m_current_operation_label;  // 显示当前操作行为的标签
        QLabel* m_projection_label;  // 显示当前投影方式的标签
        QLabel* m_status_tip_label;  // 显示status tip的标签
        QTimer* m_status_tip_timer;  // 控制status tip显示时间的定时器
        QLabel* m_color_table_label;  // 显示颜色分布表格的标签
        QString m_last_open_directory;  // 用于open和import的目录
        QString m_last_export_directory;  // 用于export的独立目录
        
        // 颜色表格拖拽相关变量
        bool m_color_table_dragging;  // 颜色表格是否正在被拖拽
        QPoint m_color_table_drag_start;  // 拖拽开始时的鼠标位置
        QPoint m_color_table_offset;  // 鼠标与颜色表格左上角的偏移量

        // Sidebar components
        QWidget* m_sidebar_widget;
        QListWidget* m_model_list_widget;  // 模型列表
        QLabel* m_model_info_label;
        QPushButton* m_toggle_visibility_button;
        QPushButton* m_delete_model_button;
        QSplitter* m_splitter;  // 用于实现边栏拉伸的分割器
        
        // Point cloud control hub components
        QWidget* m_point_cloud_hub;
        QColorDialog* m_min_color_dialog;
        QColorDialog* m_max_color_dialog;
        QPushButton* m_min_color_button;
        QPushButton* m_max_color_button;
        QSlider* m_lower_threshold_slider;
        QSlider* m_upper_threshold_slider;
        QLabel* m_threshold_label;
        
        // Menu actions
    QAction* m_show_sidebar_action;
        
        // Point cloud processing methods
        void generate_random_values(ModelInfo& model_info);
        void apply_color_mapping(ModelInfo& model_info);
        void filter_point_cloud(ModelInfo& model_info);
        void setup_point_cloud_hub();
        void update_point_cloud_hub_visibility();
    QAction* m_show_operation_label_action;
    QAction* m_show_current_operation_label_action;
    QAction* m_show_axes_widget_action;
    
    // 存储所有导入的模型信息
    std::vector<ModelInfo> m_models;
    int m_current_model_index;  // 当前选中的模型索引
    };

}