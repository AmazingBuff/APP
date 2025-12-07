//
// Created by AmazingBuff on 2025/12/7.
//

#include "io/load.h"

#include <vtkPolyData.h>
#include <vtkSTLReader.h>
#include <vtkOBJReader.h>
#include <vtkPLYReader.h>
#include <vtkPolyDataReader.h>
#include <vtkSmartPointer.h>
#include <string>
#include <iostream>

namespace Amazing::IO
{
    vtkSmartPointer<vtkPolyData> load_model(const char* file_path)
    {
        if (!file_path)
        {
            std::cerr << "Error: Invalid file path." << std::endl;
            return nullptr;
        }

        std::string path(file_path);
        std::string extension = path.substr(path.find_last_of(".") + 1);

        vtkSmartPointer<vtkPolyData> poly_data = nullptr;

        // 根据文件扩展名选择合适的读取器
        if (extension == "stl" || extension == "STL")
        {
            auto reader = vtkSmartPointer<vtkSTLReader>::New();
            reader->SetFileName(file_path);
            reader->Update();
            poly_data = reader->GetOutput();
        }
        else if (extension == "obj" || extension == "OBJ")
        {
            auto reader = vtkSmartPointer<vtkOBJReader>::New();
            reader->SetFileName(file_path);
            reader->Update();
            poly_data = reader->GetOutput();
        }
        else if (extension == "ply" || extension == "PLY")
        {
            auto reader = vtkSmartPointer<vtkPLYReader>::New();
            reader->SetFileName(file_path);
            reader->Update();
            poly_data = reader->GetOutput();
        }
        else if (extension == "vtk" || extension == "VTK")
        {
            auto reader = vtkSmartPointer<vtkPolyDataReader>::New();
            reader->SetFileName(file_path);
            reader->Update();
            poly_data = reader->GetOutput();
        }
        else
        {
            std::cerr << "Error: Unsupported file format. Supported formats: STL, OBJ, PLY, VTK." << std::endl;
            return nullptr;
        }

        // 检查是否成功加载数据
        if (!poly_data || poly_data->GetNumberOfPoints() == 0)
        {
            std::cerr << "Error: Failed to load model or model is empty." << std::endl;
            return nullptr;
        }

        return poly_data;
    }

    vtkSmartPointer<vtkPolyData> load_model(std::string_view file_path)
    {
        return load_model(file_path.data());
    }
}
