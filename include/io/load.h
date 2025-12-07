//
// Created by AmazingBuff on 2025/12/7.
//

#ifndef APP_LOAD_H
#define APP_LOAD_H

#include <vtkSmartPointer.h>
class vtkPolyData;

namespace Amazing::IO
{
    /**
         * Load a 3D model file and return as vtkPolyData.
         * Supported formats: STL, OBJ, PLY, VTK.
         * @param file_path Path to the model file.
         * @return Loaded model as vtkPolyData, or nullptr if failed.
         */
    vtkSmartPointer<vtkPolyData> load_model(const char* file_path);
    vtkSmartPointer<vtkPolyData> load_model(std::string_view file_path);
}

#endif //APP_LOAD_H
