//
// Created by AmazingBuff on 2025/12/7.
//

#pragma once

#include <pcl/PCLPointCloud2.h>
#include <pcl/PolygonMesh.h>

namespace Amazing
{
    using PointCloud = pcl::PCLPointCloud2;
    using PointCloudPtr = pcl::PCLPointCloud2::Ptr;

    using Mesh = pcl::PolygonMesh;
    using MeshPtr = pcl::PolygonMesh::Ptr;
}
