// SPDX-FileCopyrightText: 2026 NVIDIA CORPORATION
// SPDX-License-Identifier: Apache-2.0

// VulkanHpp Tests : SamplesUtilsHeaders
//                   Compile test on the headers shared by the samples' utils, which are used both as plain headers
//                   (in every C++ standard the samples support) and inside the `utils` C++ named module.

#include "../test_macros.hpp"

#include <vulkan/vulkan.hpp>

#include "../../samples/utils/geometries.hpp"
#include "../../samples/utils/shaders.hpp"
#include "../../samples/utils/utils.hpp"

int main()
{
  release_assert( vk::su::FenceTimeout == 100000000 );

  release_assert( sizeof( coloredCubeData ) / sizeof( coloredCubeData[0] ) == 36 );
  release_assert( sizeof( texturedCubeData ) / sizeof( texturedCubeData[0] ) == 36 );

  release_assert( vertexShaderText_PC_C.find( "#version" ) != std::string::npos );
  release_assert( vertexShaderText_PT_T.find( "#version" ) != std::string::npos );
  release_assert( fragmentShaderText_C_C.find( "#version" ) != std::string::npos );
  release_assert( fragmentShaderText_T_C.find( "#version" ) != std::string::npos );

  return 0;
}
