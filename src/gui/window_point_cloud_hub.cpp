#include "gui/window.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QSlider>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <random>

#include <vtkPolyData.h>
#include <vtkPointData.h>
#include <vtkUnsignedCharArray.h>
#include <vtkFloatArray.h>
#include <vtkPolyDataMapper.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkActor.h>

namespace Amazing
{
    void Window::setup_point_cloud_hub()
    {
        // Create the point cloud control hub
        m_point_cloud_hub = new QWidget();
        QHBoxLayout* hub_layout = new QHBoxLayout(m_point_cloud_hub);
        
        // Create minimum color button
        m_min_color_button = new QPushButton();
        m_min_color_button->setMinimumSize(30, 30);
        m_min_color_button->setMaximumSize(30, 30);
        m_min_color_button->setStyleSheet("background-color: blue;");
        
        // Create minimum color dialog
        m_min_color_dialog = new QColorDialog(m_min_color_button);
        m_min_color_dialog->setOptions(QColorDialog::DontUseNativeDialog | QColorDialog::NoButtons);
        
        // Create maximum color button
        m_max_color_button = new QPushButton();
        m_max_color_button->setMinimumSize(30, 30);
        m_max_color_button->setMaximumSize(30, 30);
        m_max_color_button->setStyleSheet("background-color: red;");
        
        // Create maximum color dialog
        m_max_color_dialog = new QColorDialog(m_max_color_button);
        m_max_color_dialog->setOptions(QColorDialog::DontUseNativeDialog | QColorDialog::NoButtons);
        
        // Create threshold sliders
        m_lower_threshold_slider = new QSlider(Qt::Horizontal);
        m_lower_threshold_slider->setRange(0, 2000);
        m_lower_threshold_slider->setValue(0);
        
        m_upper_threshold_slider = new QSlider(Qt::Horizontal);
        m_upper_threshold_slider->setRange(0, 2000);
        m_upper_threshold_slider->setValue(2000);
        
        // Create threshold label
        m_threshold_label = new QLabel("-1.0 to 1.0");
        m_threshold_label->setAlignment(Qt::AlignCenter);
        
        // Create threshold container
        QWidget* threshold_container = new QWidget();
        QVBoxLayout* threshold_layout = new QVBoxLayout(threshold_container);
        threshold_layout->addWidget(m_lower_threshold_slider);
        threshold_layout->addWidget(m_upper_threshold_slider);
        threshold_layout->addWidget(m_threshold_label);
        
        // Add components to hub layout
        hub_layout->addWidget(m_min_color_button);
        hub_layout->addWidget(threshold_container, 1);
        hub_layout->addWidget(m_max_color_button);
        
        // Connect signals
        connect(m_min_color_button, &QPushButton::clicked, [this]() {
            m_min_color_dialog->show();
        });
        
        connect(m_max_color_button, &QPushButton::clicked, [this]() {
            m_max_color_dialog->show();
        });
        
        connect(m_min_color_dialog, &QColorDialog::currentColorChanged, this, &Window::on_min_color_changed);
        connect(m_max_color_dialog, &QColorDialog::currentColorChanged, this, &Window::on_max_color_changed);
        
        connect(m_lower_threshold_slider, &QSlider::valueChanged, [this]() {
            if (m_lower_threshold_slider->value() > m_upper_threshold_slider->value()) {
                m_lower_threshold_slider->setValue(m_upper_threshold_slider->value());
            }
            update_point_cloud_filter();
        });
        
        connect(m_upper_threshold_slider, &QSlider::valueChanged, [this]() {
            if (m_upper_threshold_slider->value() < m_lower_threshold_slider->value()) {
                m_upper_threshold_slider->setValue(m_lower_threshold_slider->value());
            }
            update_point_cloud_filter();
        });
        
        // Hide the hub by default
        m_point_cloud_hub->hide();
    }
    
    void Window::generate_random_values(ModelInfo& model_info)
    {
        // Generate random values between [-1, 1] for each point
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<double> dis(-1.0, 1.0);
        
        model_info.random_values.resize(model_info.num_points);
        model_info.min_value = 1.0;
        model_info.max_value = -1.0;
        
        for (vtkIdType i = 0; i < model_info.num_points; ++i) {
            double value = dis(gen);
            model_info.random_values[i] = value;
            model_info.min_value = std::min(model_info.min_value, value);
            model_info.max_value = std::max(model_info.max_value, value);
        }
        
        // Set initial thresholds
        model_info.lower_threshold = model_info.min_value;
        model_info.upper_threshold = model_info.max_value;
        
        // Set initial colors
        model_info.min_color = QColor(0, 0, 255); // Blue for minimum
        model_info.max_color = QColor(255, 0, 0); // Red for maximum
    }
    
    void Window::apply_color_mapping(ModelInfo& model_info)
    {
        if (!model_info.is_point_cloud) return;
        
        // Ensure original_poly_data and filtered_poly_data are not null
        if (!model_info.original_poly_data || !model_info.filtered_poly_data) return;
        
        // Create color array
        vtkSmartPointer<vtkUnsignedCharArray> colors = vtkSmartPointer<vtkUnsignedCharArray>::New();
        colors->SetName("Colors");
        colors->SetNumberOfComponents(3);
        colors->SetNumberOfTuples(model_info.num_points);
        
        // Get the range
        double range = model_info.max_value - model_info.min_value;
        
        // Apply color mapping using HSV interpolation
        for (vtkIdType i = 0; i < model_info.num_points; ++i) {
            double value = model_info.random_values[i];
            
            // Normalize value to [0, 1]
            double normalized_value = (value - model_info.min_value) / range;
            
            // Get HSV values from min and max colors
            int min_hue, min_saturation, min_value_hsv;
            int max_hue, max_saturation, max_value_hsv;
            
            model_info.min_color.getHsv(&min_hue, &min_saturation, &min_value_hsv);
            model_info.max_color.getHsv(&max_hue, &max_saturation, &max_value_hsv);
            
            // Interpolate HSV values
            int hue = min_hue + normalized_value * (max_hue - min_hue);
            int saturation = min_saturation + normalized_value * (max_saturation - min_saturation);
            int value_hsv = min_value_hsv + normalized_value * (max_value_hsv - min_value_hsv);
            
            // Create QColor from interpolated HSV values
            QColor color;
            color.setHsv(hue, saturation, value_hsv);
            
            // Set color for this point
            colors->SetTuple3(i, color.red(), color.green(), color.blue());
        }
        
        // Add colors to the original poly data
        model_info.original_poly_data->GetPointData()->SetScalars(colors);
        
        // Copy to filtered poly data
        model_info.filtered_poly_data->DeepCopy(model_info.original_poly_data);
        
        // Apply filtering
        filter_point_cloud(model_info);
    }
    
    void Window::filter_point_cloud(ModelInfo& model_info)
    {
        if (!model_info.is_point_cloud) return;
        
        // Ensure original_poly_data is not null
        if (!model_info.original_poly_data) return;
        
        // Get the range
        double range = model_info.max_value - model_info.min_value;
        
        // Create a new poly data for filtered points
        vtkSmartPointer<vtkPolyData> new_poly_data = vtkSmartPointer<vtkPolyData>::New();
        vtkSmartPointer<vtkPoints> new_points = vtkSmartPointer<vtkPoints>::New();
        vtkSmartPointer<vtkUnsignedCharArray> new_colors = vtkSmartPointer<vtkUnsignedCharArray>::New();
        new_colors->SetName("Colors");
        new_colors->SetNumberOfComponents(3);
        
        // Get original data
        vtkPoints* original_points = model_info.original_poly_data->GetPoints();
        vtkUnsignedCharArray* original_colors = vtkUnsignedCharArray::SafeDownCast(model_info.original_poly_data->GetPointData()->GetScalars());
        
        // Filter points within the threshold range
        for (vtkIdType i = 0; i < model_info.num_points; ++i) {
            double value = model_info.random_values[i];
            if (value >= model_info.lower_threshold && value <= model_info.upper_threshold) {
                // Add point
                double point[3];
                original_points->GetPoint(i, point);
                new_points->InsertNextPoint(point);
                
                // Add color
                unsigned char color[3];
                original_colors->GetTypedTuple(i, color);
                new_colors->InsertNextTypedTuple(color);
            }
        }
        
        // Set the new data
        new_poly_data->SetPoints(new_points);
        new_poly_data->GetPointData()->SetScalars(new_colors);
        
        // Create vertices for each point
        vtkSmartPointer<vtkCellArray> vertices = vtkSmartPointer<vtkCellArray>::New();
        for (vtkIdType i = 0; i < new_points->GetNumberOfPoints(); ++i) {
            vertices->InsertNextCell(1);
            vertices->InsertCellPoint(i);
        }
        new_poly_data->SetVerts(vertices);
        
        // Update the filtered poly data
        model_info.filtered_poly_data->DeepCopy(new_poly_data);
        
        // Update the mapper
        vtkPolyDataMapper* mapper = vtkPolyDataMapper::SafeDownCast(model_info.actor->GetMapper());
        if (mapper) {
            mapper->SetInputData(model_info.filtered_poly_data);
            mapper->Update();
        }
        
        // Render the scene
        m_render_window->Render();
    }
    
    void Window::on_min_color_changed(const QColor& color)
    {
        // Update the minimum color button
        m_min_color_button->setStyleSheet(QString("background-color: %1;")
                                          .arg(color.name()));
        
        // Update the current model's minimum color
        int current_index = m_model_list_widget->currentRow();
        if (current_index >= 0 && current_index < m_models.size()) {
            ModelInfo& model_info = m_models[current_index];
            if (model_info.is_point_cloud) {
                model_info.min_color = color;
                apply_color_mapping(model_info);
            }
        }
    }
    
    void Window::on_max_color_changed(const QColor& color)
    {
        // Update the maximum color button
        m_max_color_button->setStyleSheet(QString("background-color: %1;")
                                          .arg(color.name()));
        
        // Update the current model's maximum color
        int current_index = m_model_list_widget->currentRow();
        if (current_index >= 0 && current_index < m_models.size()) {
            ModelInfo& model_info = m_models[current_index];
            if (model_info.is_point_cloud) {
                model_info.max_color = color;
                apply_color_mapping(model_info);
            }
        }
    }
    
    void Window::update_point_cloud_filter()
    {
        int current_index = m_model_list_widget->currentRow();
        if (current_index >= 0 && current_index < m_models.size()) {
            ModelInfo& model_info = m_models[current_index];
            if (model_info.is_point_cloud) {
                // Map slider values to threshold range
                double range = model_info.max_value - model_info.min_value;
                double lower_threshold = model_info.min_value + (range * m_lower_threshold_slider->value() / 2000.0);
                double upper_threshold = model_info.min_value + (range * m_upper_threshold_slider->value() / 2000.0);
                
                // Update thresholds
                model_info.lower_threshold = lower_threshold;
                model_info.upper_threshold = upper_threshold;
                
                // Update threshold label
                m_threshold_label->setText(QString("%1 to %2")
                                          .arg(lower_threshold)
                                          .arg(upper_threshold));
                
                // Apply filtering
                filter_point_cloud(model_info);
            }
        }
    }
    
    void Window::update_point_cloud_hub_visibility()
    {
        int current_index = m_model_list_widget->currentRow();
        if (current_index >= 0 && current_index < m_models.size()) {
            ModelInfo& model_info = m_models[current_index];
            if (model_info.is_point_cloud) {
                // Show the hub
                m_point_cloud_hub->show();
                
                // Update the color buttons
                m_min_color_button->setStyleSheet(QString("background-color: %1;")
                                                  .arg(model_info.min_color.name()));
                m_max_color_button->setStyleSheet(QString("background-color: %1;")
                                                  .arg(model_info.max_color.name()));
                
                // Update the sliders
                double range = model_info.max_value - model_info.min_value;
                int lower_value = static_cast<int>(((model_info.lower_threshold - model_info.min_value) / range) * 2000.0);
                int upper_value = static_cast<int>(((model_info.upper_threshold - model_info.min_value) / range) * 2000.0);
                
                m_lower_threshold_slider->setValue(lower_value);
                m_upper_threshold_slider->setValue(upper_value);
                
                // Update threshold label
                m_threshold_label->setText(QString("%1 to %2")
                                          .arg(model_info.lower_threshold)
                                          .arg(model_info.upper_threshold));
            } else {
                // Hide the hub
                m_point_cloud_hub->hide();
            }
        } else {
            // Hide the hub
            m_point_cloud_hub->hide();
        }
    }
    
    void Window::update_point_cloud_colors()
    {
        int current_index = m_model_list_widget->currentRow();
        if (current_index >= 0 && current_index < m_models.size()) {
            ModelInfo& model_info = m_models[current_index];
            if (model_info.is_point_cloud) {
                apply_color_mapping(model_info);
            }
        }
    }
    
    void Window::on_threshold_range_changed(double lower, double upper)
    {
        int current_index = m_model_list_widget->currentRow();
        if (current_index >= 0 && current_index < m_models.size()) {
            ModelInfo& model_info = m_models[current_index];
            if (model_info.is_point_cloud) {
                model_info.lower_threshold = lower;
                model_info.upper_threshold = upper;
                filter_point_cloud(model_info);
            }
        }
    }
}
