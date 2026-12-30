# SPDX-FileCopyrightText: 2019-2026 NVIDIA CORPORATION
# SPDX-License-Identifier: Apache-2.0

vulkan_hpp__setup_sample_raii(
    NAME RayTracing
    REQUIRES_TO_STRING
    HEADERS
        CameraManipulator.hpp
    SOURCES
        CameraManipulator.cpp
        RayTracing.cpp)
