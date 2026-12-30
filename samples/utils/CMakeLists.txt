# SPDX-FileCopyrightText: 2020-2026 NVIDIA CORPORATION
# SPDX-License-Identifier: Apache-2.0

# common third-party dependencies shared by both utils_static and utils_dynamic
add_library( utils_deps INTERFACE )
target_link_libraries( utils_deps INTERFACE
	glfw
	glm::glm
	glslang::glslang
	glslang::glslang-default-resource-limits
	glslang::SPIRV )

if( NOT VULKAN_HPP_BUILD_CXX_MODULE )
	foreach( LINKAGE static dynamic )
		vulkan_hpp__setup_library(
			NAME utils_${LINKAGE}
			HEADERS math.hpp shaders.hpp utils.hpp
			SOURCES math.cpp shaders.cpp utils.cpp
			FOLDER "Samples" )

		if( VULKAN_HPP_RUN_GENERATOR )
			add_dependencies( utils_${LINKAGE} build_vulkan_hpp )
		endif()

		target_link_libraries( utils_${LINKAGE} PUBLIC utils_deps )
		if( VULKAN_HPP_PRECOMPILE )
			target_precompile_headers( utils_${LINKAGE} PRIVATE "pch.hpp" )
		endif()
	endforeach()

	target_compile_definitions( utils_static  PUBLIC VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=0 )
	target_compile_definitions( utils_dynamic PUBLIC VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1 )
else()
	# utils, as a C++ named module (no PCH: the module interface uses `import std;` instead).
	# Like utils_static/utils_dynamic, the samples choose their dispatcher per LINKAGE, independently of
	# VULKAN_HPP_DISPATCH_LOADER_DYNAMIC. A module bakes that choice in, so each LINKAGE gets its own `vulkan` module,
	# rather than Vulkan::HppModule (which also carries VULKAN_HPP_DISPATCH_LOADER_DYNAMIC).
	foreach( LINKAGE static dynamic )
		set( VULKAN_MODULE VulkanHppModule_samples_${LINKAGE} )
		vulkan_hpp__setup_vulkan_module( NAME ${VULKAN_MODULE} )
		vulkan_hpp__setup_vulkan_include_dirs( NAME ${VULKAN_MODULE} SCOPE PUBLIC )
		# utils' Debug-only code prints with vk::to_string, so VULKAN_HPP_NO_TO_STRING only applies to non-Debug builds
		vulkan_hpp__setup_vulkan_definitions( NAME ${VULKAN_MODULE} SCOPE PUBLIC EXCLUDE VULKAN_HPP_NO_TO_STRING )
		if( VULKAN_HPP_NO_TO_STRING )
			target_compile_definitions( ${VULKAN_MODULE} PUBLIC $<$<NOT:$<CONFIG:Debug>>:VULKAN_HPP_NO_TO_STRING> )
		endif()
		set_target_properties( ${VULKAN_MODULE} PROPERTIES FOLDER "Samples" )

		vulkan_hpp__setup_cxx_module(
			NAME utils_module_${LINKAGE}
			ALIAS utils::module_${LINKAGE}
			FILE_SET_NAME utils_module_file
			FILE_SET "${CMAKE_CURRENT_SOURCE_DIR}/utils.cppm"
			LINK_LIBRARIES utils_deps ${VULKAN_MODULE} glm::module )
		# no vulkan_hpp__setup_target_defaults (warning level) here: those flags leak into CMake's synthetic
		# rebuilds of transitively-imported modules (std, glm), whose headers aren't warning-clean (same as VulkanHppModule/glm_module)
		vulkan_hpp__setup_platform( NAME utils_module_${LINKAGE} )
		set_target_properties( utils_module_${LINKAGE} PROPERTIES FOLDER "Samples" )

		if( VULKAN_HPP_RUN_GENERATOR )
			add_dependencies( utils_module_${LINKAGE} build_vulkan_hpp )
		endif()
	endforeach()

	target_compile_definitions( VulkanHppModule_samples_static  PUBLIC VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=0 )
	target_compile_definitions( VulkanHppModule_samples_dynamic PUBLIC VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1 )
	if( UNIX )
		target_link_libraries( VulkanHppModule_samples_dynamic PUBLIC ${CMAKE_DL_LIBS} )
	endif()
endif()
