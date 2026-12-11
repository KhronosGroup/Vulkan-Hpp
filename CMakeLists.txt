# Copyright(c) 2015-2018, NVIDIA CORPORATION. All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
#  * Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
#  * Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the distribution.
#  * Neither the name of NVIDIA CORPORATION nor the names of its
#    contributors may be used to endorse or promote products derived
#    from this software without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS ``AS IS'' AND ANY
# EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
# IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
# PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
# CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
# EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
# PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
# PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
# OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
# (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

cmake_minimum_required( VERSION 3.22 )
include_guard()
include( CMakeDependentOption )
project( VulkanHppGenerator LANGUAGES CXX )

if( NOT DEFINED CMAKE_CXX_STANDARD AND PROJECT_IS_TOP_LEVEL )
	set( CMAKE_CXX_STANDARD 11 )
endif()

# all the options for this project
option( VULKAN_HPP_PRECOMPILE "Precompile vulkan.hpp and vulkan_raii.hpp for sample builds" ON )
option( VULKAN_HPP_RUN_GENERATOR "Run the HPP generator" OFF )
option( VULKAN_HPP_GENERATOR_BUILD "Build the HPP generator" ${PROJECT_IS_TOP_LEVEL} )
option( VULKAN_HPP_SAMPLES_BUILD "Build samples" OFF )
option( VULKAN_HPP_TESTS_BUILD "Build tests" OFF )
option( VULKAN_HPP_TESTS_CTEST "Build tests for ctest, enabling wider test coverage" OFF )
option( VULKAN_HPP_BUILD_WITH_LOCAL_VULKAN_HPP "Build with local Vulkan headers" ON )
# The C++ named module imports the C++ standard library module (`import std;`), which requires CMake 4.5 or later.
# It is only available when CMake finds that the generator, compiler, and standard library support `import std`,
# in which case it sets CMAKE_CXX_STDLIB_MODULES_JSON.
# When available, the module is enabled by default, and may be disabled with -D VULKAN_HPP_BUILD_CXX_MODULE=OFF.
# See https://cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html
cmake_dependent_option( VULKAN_HPP_BUILD_CXX_MODULE "Build and test the C++ named module." ON
	[[ CMAKE_CXX_STDLIB_MODULES_JSON ]] OFF )
cmake_dependent_option( VULKAN_HPP_SAMPLES_BUILD_MODULES_ONLY "Build only the C++ module (MODULE_*) sample variants, skipping the plain ones" OFF "VULKAN_HPP_BUILD_CXX_MODULE" OFF )

# options for vulkan hpp compile definitions (see https://github.com/KhronosGroup/Vulkan-Hpp/tree/main?tab=readme-ov-file#configuration-options for details)
option( VULKAN_HPP_DISABLE_ENHANCED_MODE "Disable all enhanced functionality apart from scoped enums, bitmasks, default initialization and vk::StructureChain" OFF )
option( VULKAN_HPP_DISPATCH_LOADER_DYNAMIC "Select the dynamic (ON) or static (OFF) dispatch loader (defaults to VK_NO_PROTOTYPES)" ${VK_NO_PROTOTYPES} )
option( VULKAN_HPP_FLAGS_MASK_TYPE_AS_PUBLIC "Change the m_mask access modifier in vk::Flags to public" OFF )
option( VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS "Handles VK_ERROR_OUT_OF_DATE_KHR like a success code" OFF )
option( VULKAN_HPP_HANDLES_MOVE_EXCHANGE "Enable 'm_handle = exchange( rhs.m_handle, {} )' in move constructors" OFF )
option( VULKAN_HPP_NO_CONSTRUCTORS "Remove constructors from structs and unions to enable C++20 designated initializers" OFF )
option( VULKAN_HPP_NO_DEFAULT_DISPATCHER "Remove the default dispatcher argument from functions, requiring manually specifying one" OFF )
option( VULKAN_HPP_NO_EXCEPTIONS "Do not throw exceptions when vulkan functions return an error code" OFF )
option( VULKAN_HPP_NO_NODISCARD_WARNINGS "Remove C++17 [[nodiscard]] from function signatures that return something" OFF )
option( VULKAN_HPP_NO_SETTERS "Remove setters for structs and unions" OFF )
option( VULKAN_HPP_NO_SMART_HANDLE "Remove the vk::UniqueHandle helper class" OFF )
option( VULKAN_HPP_NO_SPACESHIP_OPERATOR "Remove the C++20 <=> (spaceship) operator" OFF )
option( VULKAN_HPP_NO_TO_STRING "Remove inclusion of vulkan_to_string.hpp from vulkan.hpp" OFF )
option( VULKAN_HPP_NO_WIN32_PROTOTYPES "Remove HINSTANCE, LoadLibraryA and other symbols, which are declared if VULKAN_HPP_ENABLE_DYNAMIC_LOADER_TOOL is enabled on Win32" OFF )
option( VULKAN_HPP_RAII_NO_EXCEPTIONS "Do not throw exceptions when vulkan functions from vk::raii return an error code." OFF )
option( VULKAN_HPP_SMART_HANDLE_IMPLICIT_CAST "Enable implicit casts from vk::UniqueHandle and vk::SharedHandle to their matching vk::Handle" OFF )
option( VULKAN_HPP_TYPESAFE_CONVERSION "Enable copy constructors for non-dispatchable handles" ON )
option( VULKAN_HPP_USE_REFLECT "Adds reflect function to structures, which returns an iterable tuple" OFF )
option( VULKAN_HPP_USE_STD_EXPECTED "Use std::expected for functions returning VkResult and a value" OFF )

# manually set VK_NO_PROTOTYPES if undefined
if( NOT DEFINED VK_NO_PROTOTYPES )
	set ( VK_NO_PROTOTYPES ${VULKAN_HPP_DISPATCH_LOADER_DYNAMIC} )
endif()

function( vulkan_hpp__setup_warning_level )
	set( options )
	set( oneValueArgs NAME )
	set( multiValueArgs )
	cmake_parse_arguments( TARGET "{options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )

	if( MSVC )
		target_compile_options(${TARGET_NAME} PRIVATE /W4 /WX )
		if( MSVC_VER GREATER_EQUAL 1910 )
			target_compile_options( ${TARGET_NAME} PRIVATE /permissive- )
		endif()
	else()
		target_compile_options( ${TARGET_NAME} PRIVATE -Wall -Wextra -Wpedantic -Werror )
	endif()
endfunction()

# Build Vulkan-Hpp and Video-Hpp generators
if( VULKAN_HPP_GENERATOR_BUILD )
	set_property( GLOBAL PROPERTY USE_FOLDERS ON )

	# look for the file vk.xml, the ultimate source of truth for vulkan, to generate the headers from
	if( NOT DEFINED VulkanRegistry_DIR )
		if( DEFINED VULKAN_HPP_VULKAN_HEADERS_SRC_DIR )
			set( VulkanRegistry_DIR "${VULKAN_HPP_VULKAN_HEADERS_SRC_DIR}/registry" )
		else()
			set( VulkanRegistry_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Vulkan-Headers/registry" )
		endif()
	endif()
	file( TO_NATIVE_PATH ${VulkanRegistry_DIR}/vk.xml vk_spec )
	string( REPLACE "\\" "\\\\" vk_spec ${vk_spec} )

	# gather the tinyxml2 sources, to be used directly in the generator project
	if( NOT DEFINED VULKAN_HPP_TINYXML2_SRC_DIR )
		set( VULKAN_HPP_TINYXML2_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tinyxml2" )
	endif()
	set( TINYXML2_SOURCES ${VULKAN_HPP_TINYXML2_SRC_DIR}/tinyxml2.cpp )
	set( TINYXML2_HEADERS ${VULKAN_HPP_TINYXML2_SRC_DIR}/tinyxml2.h )
	source_group( TinyXML2 FILES ${TINYXML2_HEADERS} ${TINYXML2_SOURCES} )

	# The generator executable
	set( GENERATOR_SOURCES generator/VulkanHppGenerator.cpp generator/VkXMLParser.cpp generator/DependencyParser.cpp )
	set( GENERATOR_HEADERS generator/VulkanHppGenerator.hpp generator/VkXMLParser.hpp generator/XMLHelper.hpp generator/DependencyParser.hpp )
	add_executable( VulkanHppGenerator ${GENERATOR_SOURCES} ${GENERATOR_HEADERS} ${TINYXML2_SOURCES} ${TINYXML2_HEADERS} )
	vulkan_hpp__setup_warning_level( NAME VulkanHppGenerator )
	target_compile_definitions( VulkanHppGenerator PUBLIC BASE_PATH="${CMAKE_CURRENT_SOURCE_DIR}" VK_SPEC="${vk_spec}" )
	target_include_directories( VulkanHppGenerator PRIVATE ${VULKAN_HPP_TINYXML2_SRC_DIR} )
	set_target_properties( VulkanHppGenerator PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON )
	if( UNIX )
		target_link_libraries( VulkanHppGenerator PUBLIC pthread )
	endif()

	# The video generator executable
  set( VIDEO_GENERATOR_SOURCES generator/VideoHppGenerator.cpp generator/VideoXMLParser.cpp )
  set( VIDEO_GENERATOR_HEADERS generator/VideoHppGenerator.hpp generator/VideoXMLParser.hpp generator/XMLHelper.hpp )
	add_executable( VideoHppGenerator ${VIDEO_GENERATOR_SOURCES} ${VIDEO_GENERATOR_HEADERS} ${TINYXML2_SOURCES} ${TINYXML2_HEADERS} )
	vulkan_hpp__setup_warning_level( NAME VideoHppGenerator )
	file( TO_NATIVE_PATH ${VulkanRegistry_DIR}/video.xml video_spec )
	string( REPLACE "\\" "\\\\" video_spec ${video_spec} )
	target_compile_definitions( VideoHppGenerator PUBLIC BASE_PATH="${CMAKE_CURRENT_SOURCE_DIR}" VIDEO_SPEC="${video_spec}" )
	target_include_directories( VideoHppGenerator PRIVATE  ${VULKAN_HPP_TINYXML2_SRC_DIR} )
	set_target_properties( VideoHppGenerator PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON )

	# find a clang-format version to format the generated header files
	find_program(CLANG_FORMAT_EXECUTABLE clang-format HINTS ${VULKAN_HPP_CLANG_FORMAT_PATH_HINT})
	if( CLANG_FORMAT_EXECUTABLE )
		# get the clang-format version string
		execute_process( COMMAND ${CLANG_FORMAT_EXECUTABLE} "--version" OUTPUT_VARIABLE clangFormatVersion )
		# filter out the actual version
		string( REGEX MATCH [0123456789.]+ clangFormatVersion "${clangFormatVersion}" )
		# we need at least version 7.0.0 !
		if( clangFormatVersion VERSION_LESS 7.0.0 )
			message( WARNING " Found too old clang-format version <" ${clangFormatVersion} ">, we need version 7 and up to nicely format vulkan.hpp and vulkan_raii.hpp" )
		else()
			message( STATUS " Found clang-format version <" ${clangFormatVersion} ">." )
			if( clangFormatVersion VERSION_LESS 11.0.0 )
				message( STATUS " Using .clang-format version 7." )
				file( READ "generator/.clang-format_7" clangFormat )
			elseif( clangFormatVersion VERSION_LESS 12.0.0 )
				message( STATUS " Using .clang-format version 11." )
				file( READ "generator/.clang-format_11" clangFormat )
			elseif( clangFormatVersion VERSION_LESS 13.0.0 )
				message( STATUS " Using .clang-format version 12." )
				file( READ "generator/.clang-format_12" clangFormat )
			elseif( clangFormatVersion VERSION_LESS 14.0.0 )
				message( STATUS " Using .clang-format version 13." )
				file( READ "generator/.clang-format_13" clangFormat )
			elseif( clangFormatVersion VERSION_LESS 15.0.0 )
				message( STATUS " Using .clang-format version 14." )
				file( READ "generator/.clang-format_14" clangFormat )
			elseif( clangFormatVersion VERSION_LESS 16.0.0 )
				message( STATUS " Using .clang-format version 15." )
				file( READ "generator/.clang-format_15" clangFormat )
			elseif( clangFormatVersion VERSION_LESS 17.0.0 )
				message( STATUS " Using .clang-format version 16." )
				file( READ "generator/.clang-format_16" clangFormat )
			elseif( clangFormatVersion VERSION_LESS 18.0.0 )
				message( STATUS " Using .clang-format version 17." )
				file( READ "generator/.clang-format_17" clangFormat )
			elseif( clangFormatVersion VERSION_LESS 19.0.0 )
				message( STATUS " Using .clang-format version 18." )
				file( READ "generator/.clang-format_18" clangFormat )
			elseif( clangFormatVersion VERSION_LESS 20.0.0 )
				message( STATUS " Using .clang-format version 19." )
				file( READ "generator/.clang-format_19" clangFormat )
			elseif( clangFormatVersion VERSION_LESS 21.0.0 )
				message( STATUS " Using .clang-format version 20." )
				file( READ "generator/.clang-format_20" clangFormat )
			elseif( clangFormatVersion VERSION_LESS 22.0.0 )
				message( STATUS " Using .clang-format version 21." )
				file( READ "generator/.clang-format_21" clangFormat )
			elseif( clangFormatVersion VERSION_LESS 23.0.0 )
				message( STATUS " Using .clang-format version 22." )
				file( READ "generator/.clang-format_22" clangFormat )
			else()
				message(STATUS " Using .clang-format version 23." )
				file( READ "generator/.clang-format_23" clangFormat )
			endif()
			file( WRITE ".clang-format" ${clangFormat} )
			target_compile_definitions( VulkanHppGenerator PUBLIC CLANG_FORMAT_EXECUTABLE="${CLANG_FORMAT_EXECUTABLE}" )
			target_compile_definitions( VideoHppGenerator PUBLIC CLANG_FORMAT_EXECUTABLE="${CLANG_FORMAT_EXECUTABLE}" )
		endif()
	else()
		message( WARNING " Could not find clang-format. Generated vulkan.hpp and vulkan_raii.hpp will not be nicely formatted." )
	endif()
endif()

# if the generators are to be run, add a custom commands and targets
if( VULKAN_HPP_RUN_GENERATOR )
	if( NOT DEFINED VulkanHeaders_INCLUDE_DIR )
		if( DEFINED VULKAN_HPP_PATH )
			set( VulkanHeaders_INCLUDE_DIR ${VULKAN_HPP_PATH} )
		else()
			set( VulkanHeaders_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}" )
		endif()
	endif()

	file( TO_NATIVE_PATH ${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan.hpp vulkan_hpp )
	string( REPLACE "\\" "\\\\" vulkan_hpp ${vulkan_hpp} )

	add_custom_command(
		COMMAND VulkanHppGenerator
		OUTPUT "${vulkan_hpp}"
		WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
		COMMENT "run VulkanHppGenerator"
		DEPENDS VulkanHppGenerator "${vk_spec}" )
	add_custom_target( build_vulkan_hpp ALL DEPENDS "${vulkan_hpp}" "${vk_spec}" )

	file( TO_NATIVE_PATH ${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_video.hpp vulkan_video_hpp )
	string( REPLACE "\\" "\\\\" vulkan_video_hpp ${vulkan_video_hpp} )

	add_custom_command(
		COMMAND VideoHppGenerator
		OUTPUT "${vulkan_video_hpp}"
		WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
		COMMENT "run VideoHppGenerator"
		DEPENDS VideoHppGenerator "${video_spec}" )
	add_custom_target( build_video_hpp ALL DEPENDS "${vulkan_video_hpp}" "${video_spec}" )
endif()

# declares a target providing one or more C++ named modules (FILE_SET of *.cppm files); usable from subdirectories too
function( vulkan_hpp__setup_cxx_module )
	set( options )
	set( oneValueArgs NAME FILE_SET_NAME )
	set( multiValueArgs FILE_SET ALIAS LINK_LIBRARIES )
	cmake_parse_arguments( TARGET "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )

	if ( NOT TARGET_NAME )
		message( FATAL_ERROR "NAME must be defined in vulkan_hpp__setup_cxx_module" )
	endif()

	add_library( ${TARGET_NAME} )
	foreach( TARGET_ALIAS_NAME IN LISTS TARGET_ALIAS )
		add_library(${TARGET_ALIAS_NAME} ALIAS ${TARGET_NAME})
	endforeach()
	target_compile_features( ${TARGET_NAME} PUBLIC cxx_std_20 )
	set_target_properties( ${TARGET_NAME} PROPERTIES CXX_SCAN_FOR_MODULES ON )

	# Clang building `import std;` against MSVC's STL isn't warning-clean yet (https://github.com/microsoft/STL/issues/5975).
	# Propagate these flags to module consumers so their synthetic module builds use the same options.
	if( CMAKE_CXX_COMPILER_ID STREQUAL "Clang" )
		if( CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" )
			target_compile_options( ${TARGET_NAME} PUBLIC /clang:-Wno-reserved-module-identifier /clang:-Wno-include-angled-in-module-purview )
		else()
			target_compile_options( ${TARGET_NAME} PUBLIC -Wno-reserved-module-identifier -Wno-include-angled-in-module-purview )
		endif()
	endif()

	if ( NOT TARGET_FILE_SET )
		message( FATAL_ERROR "FILE_SET must be defined in vulkan_hpp__setup_cxx_module" )
	endif()

	list(LENGTH TARGET_FILE_SET TARGET_FILE_SET_LENGTH)
	if ( TARGET_FILE_SET_LENGTH LESS 1 )
		message(FATAL_ERROR "FILE_SET in vulkan_hpp__setup_cxx_module must at least one source file")
	endif()

	target_sources( ${TARGET_NAME} PUBLIC
		FILE_SET ${TARGET_FILE_SET_NAME}
		BASE_DIRS ${CMAKE_CURRENT_FUNCTION_LIST_DIR}
		TYPE CXX_MODULES
		FILES ${TARGET_FILE_SET} )
	if( TARGET_LINK_LIBRARIES )
		target_link_libraries( ${TARGET_NAME} PUBLIC ${TARGET_LINK_LIBRARIES} )
	endif()
endfunction()

# declares a target providing VulkanHpp and VulkanVideoHpp as the C++ named modules `vulkan` and `vulkan_video`;
# its include directories and compile definitions come from LINK_LIBRARIES (e.g. Vulkan::Hpp), or are set by the caller
function( vulkan_hpp__setup_vulkan_module )
	set( options )
	set( oneValueArgs NAME )
	set( multiValueArgs ALIAS LINK_LIBRARIES )
	cmake_parse_arguments( TARGET "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )

	vulkan_hpp__setup_cxx_module( NAME ${TARGET_NAME}
		ALIAS ${TARGET_ALIAS}
		FILE_SET_NAME vulkan_module_file
		FILE_SET
			"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/vulkan/vulkan.cppm"
			"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/vulkan/vulkan_video.cppm"
		LINK_LIBRARIES ${TARGET_LINK_LIBRARIES} )
	# platform-conditional constants (e.g. KHRWin32SurfaceExtensionName) are baked into the module at
	# build time, so the module needs the same VK_USE_PLATFORM_* macro as any other consuming target.
	vulkan_hpp__setup_platform( NAME ${TARGET_NAME} )
	if( VULKAN_HPP_RUN_GENERATOR )
		add_dependencies( ${TARGET_NAME} build_vulkan_hpp build_video_hpp )
	endif()
endfunction()

# builds glm's C++ named module (glm/glm/glm.cppm), reusing the header-only glm::glm target for its dependencies.
function( vulkan_hpp__setup_glm_module )
	vulkan_hpp__setup_cxx_module(
		NAME glm_module
		ALIAS glm::module
		FILE_SET_NAME glm_module_file
		FILE_SET "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/glm/glm/glm.cppm"
		LINK_LIBRARIES glm::glm )
	# without these, glm.cppm only exports lookAt/perspective/radians/... as glm::gtc::x / glm::ext::x
	target_compile_definitions( glm_module PRIVATE GLM_GTC_INLINE_NAMESPACE GLM_EXT_INLINE_NAMESPACE )
endfunction()

# applies the compile definitions selected by the VULKAN_HPP_* options to target NAME, with the given SCOPE.
# The dispatcher (VULKAN_HPP_DISPATCH_LOADER_DYNAMIC, VK_NO_PROTOTYPES) is left to the caller, as are the options in EXCLUDE.
function( vulkan_hpp__setup_vulkan_definitions )
	set( options )
	set( oneValueArgs NAME SCOPE )
	set( multiValueArgs EXCLUDE )
	cmake_parse_arguments( TARGET "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )

	# most options map 1:1 to an identically named compile definition
	foreach( VULKAN_HPP_OPTION
		VULKAN_HPP_DISABLE_ENHANCED_MODE
		VULKAN_HPP_FLAGS_MASK_TYPE_AS_PUBLIC
		VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS
		VULKAN_HPP_HANDLES_MOVE_EXCHANGE
		VULKAN_HPP_NO_CONSTRUCTORS
		VULKAN_HPP_NO_DEFAULT_DISPATCHER
		VULKAN_HPP_NO_EXCEPTIONS
		VULKAN_HPP_NO_NODISCARD_WARNINGS
		VULKAN_HPP_NO_SETTERS
		VULKAN_HPP_NO_SMART_HANDLE
		VULKAN_HPP_NO_SPACESHIP_OPERATOR
		VULKAN_HPP_NO_TO_STRING
		VULKAN_HPP_NO_WIN32_PROTOTYPES
		VULKAN_HPP_RAII_NO_EXCEPTIONS
		VULKAN_HPP_SMART_HANDLE_IMPLICIT_CAST
		VULKAN_HPP_USE_REFLECT
		VULKAN_HPP_USE_STD_EXPECTED )
		if( ${VULKAN_HPP_OPTION} AND NOT VULKAN_HPP_OPTION IN_LIST TARGET_EXCLUDE )
			target_compile_definitions( ${TARGET_NAME} ${TARGET_SCOPE} "${VULKAN_HPP_OPTION}" )
		endif()
	endforeach()
	# VULKAN_HPP_TYPESAFE_CONVERSION is inverted and carries an explicit value when disabled
	if( NOT VULKAN_HPP_TYPESAFE_CONVERSION AND NOT "VULKAN_HPP_TYPESAFE_CONVERSION" IN_LIST TARGET_EXCLUDE )
		target_compile_definitions( ${TARGET_NAME} ${TARGET_SCOPE} "VULKAN_HPP_TYPESAFE_CONVERSION=0" )
	endif()
endfunction()

function( vulkan_hpp__setup_vulkan_include_dirs )
	set( options )
	set( oneValueArgs NAME SCOPE )
	set( multiValueArgs )
	cmake_parse_arguments( TARGET "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )

	if( VULKAN_HPP_BUILD_WITH_LOCAL_VULKAN_HPP )
		# Vulkan C++ headers
		target_include_directories( ${TARGET_NAME} ${TARGET_SCOPE} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}" )
		# Vulkan C headers
		target_include_directories( ${TARGET_NAME} ${TARGET_SCOPE} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/Vulkan-Headers/include" )
	else()
		find_package( Vulkan REQUIRED )
		target_include_directories( ${TARGET_NAME} ${TARGET_SCOPE} "${Vulkan_INCLUDE_DIRS}" )
	endif()
endfunction()

function( vulkan_hpp__setup_vulkan_targets )
	# Create Vulkan-Hpp interface target
	add_library( VulkanHpp INTERFACE )
	add_library( Vulkan::Hpp ALIAS VulkanHpp )
	vulkan_hpp__setup_vulkan_include_dirs( NAME VulkanHpp SCOPE INTERFACE )
	if( VULKAN_HPP_RUN_GENERATOR )
		add_dependencies( VulkanHpp build_vulkan_hpp build_video_hpp )
	endif()

	# set up compile definitions
	vulkan_hpp__setup_vulkan_definitions( NAME VulkanHpp SCOPE INTERFACE )
	if( VK_NO_PROTOTYPES )
		target_compile_definitions( VulkanHpp INTERFACE "VK_NO_PROTOTYPES" )
	endif()
	if( VULKAN_HPP_DISPATCH_LOADER_DYNAMIC )
		target_compile_definitions(VulkanHpp INTERFACE "VULKAN_HPP_DISPATCH_LOADER_DYNAMIC" )
		if( UNIX )
			target_link_libraries( VulkanHpp INTERFACE ${CMAKE_DL_LIBS} )
		endif()
	else()
		find_package( Vulkan )
		if ( Vulkan_FOUND )
			target_link_libraries( VulkanHpp INTERFACE ${Vulkan_LIBRARIES} )
		else()
			message(WARNING "Could not link to system Vulkan libraries, consider using VULKAN_HPP_DISPATCH_LOADER_DYNAMIC")
		endif()
	endif()

	# Build Vulkan-Hpp as a module
	if( VULKAN_HPP_BUILD_CXX_MODULE )
		vulkan_hpp__setup_vulkan_module( NAME VulkanHppModule ALIAS Vulkan::HppModule LINK_LIBRARIES Vulkan::Hpp )
	endif()
endfunction()

function( vulkan_hpp__setup_platform )
	set( options )
	set( oneValueArgs NAME )
	set( multiValueArgs )
	cmake_parse_arguments( TARGET "{options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )

	if( WIN32 )
		target_compile_definitions( ${TARGET_NAME} PUBLIC VK_USE_PLATFORM_WIN32_KHR )
	elseif( APPLE )
		target_compile_definitions( ${TARGET_NAME} PUBLIC VK_USE_PLATFORM_METAL_EXT )
	elseif( UNIX )
		target_compile_definitions( ${TARGET_NAME} PUBLIC VK_USE_PLATFORM_XCB_KHR )
	else()
		message( FATAL_ERROR, "Vulkan-Hpp: unhandled platform!" )
	endif()
	if( !MSVC )
		target_compile_options( ${TARGET_NAME} PRIVATE -fno-strict-aliasing )
	endif()
endfunction()

# common per-target setup shared by libraries and samples
function( vulkan_hpp__setup_target_defaults )
	set( options )
	set( oneValueArgs NAME )
	set( multiValueArgs )
	cmake_parse_arguments( TARGET "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )

	vulkan_hpp__setup_platform( NAME ${TARGET_NAME} )
	vulkan_hpp__setup_warning_level( NAME ${TARGET_NAME} )
	set_target_properties( ${TARGET_NAME} PROPERTIES CXX_STANDARD_REQUIRED ON )
endfunction()

function( vulkan_hpp__setup_project )
	set( options )
	set( oneValueArgs NAME )
	set( multiValueArgs )
	cmake_parse_arguments( TARGET "{options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )

	project( ${TARGET_NAME} LANGUAGES CXX )
endfunction()

function( vulkan_hpp__setup_library )
	set( options SHARED )
	set( oneValueArgs FOLDER NAME )
	set( multiValueArgs HEADERS SOURCES )
	cmake_parse_arguments( TARGET "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )

	vulkan_hpp__setup_project( NAME ${TARGET_NAME} )

	if( "${TARGET_SOURCES}" STREQUAL "" )
		add_library( ${TARGET_NAME} INTERFACE ${TARGET_HEADERS} )
	else()
		if( ${TARGET_SHARED} )
			add_library( ${TARGET_NAME} SHARED ${TARGET_SOURCES} ${TARGET_HEADERS} )
		else()
			add_library( ${TARGET_NAME} ${TARGET_SOURCES} ${TARGET_HEADERS} )
		endif()
		vulkan_hpp__setup_target_defaults( NAME ${TARGET_NAME} )
		vulkan_hpp__setup_vulkan_include_dirs( NAME ${TARGET_NAME} SCOPE PUBLIC )
	endif()
	set_target_properties( ${TARGET_NAME} PROPERTIES FOLDER ${TARGET_FOLDER} )
endfunction()

function( vulkan_hpp__setup_sample )
	set( options )
	set( oneValueArgs FOLDER NAME PCH_REUSE )
	set( multiValueArgs HEADERS LIBS PCH SOURCES )
	cmake_parse_arguments( TARGET "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )

	vulkan_hpp__setup_project( NAME ${TARGET_NAME} )
	add_executable( ${TARGET_NAME} ${TARGET_HEADERS} ${TARGET_SOURCES} )
	if( VULKAN_HPP_BUILD_CXX_MODULE )
		vulkan_hpp__setup_platform( NAME ${TARGET_NAME} )
		target_compile_definitions( ${TARGET_NAME} PRIVATE VULKAN_HPP_USE_CXX_MODULE )
		set_target_properties( ${TARGET_NAME} PROPERTIES
			CXX_STANDARD_REQUIRED ON
			CXX_SCAN_FOR_MODULES ON )
	else()
		vulkan_hpp__setup_target_defaults( NAME ${TARGET_NAME} )
	endif()

	if( TARGET_FOLDER )
		set_target_properties( ${TARGET_NAME} PROPERTIES FOLDER "${TARGET_FOLDER}" )
	endif()

	if( TARGET_LIBS )
		target_link_libraries( ${TARGET_NAME} PRIVATE "${TARGET_LIBS}" )
	endif()

	if( VULKAN_HPP_PRECOMPILE AND NOT VULKAN_HPP_BUILD_CXX_MODULE )
		if( TARGET_PCH_REUSE )
			target_precompile_headers( ${TARGET_NAME} REUSE_FROM "${TARGET_PCH_REUSE}" )
		elseif( TARGET_PCH )
			target_precompile_headers( ${TARGET_NAME} PRIVATE "${TARGET_PCH}" )
		endif()
	endif()
endfunction()

# sets up a sample executable reusing utils_<LINKAGE>; RAII prefixes the name and switches to RAII_Samples
# CTEST registers the sample as a smoke test; only use it for samples that need nothing but the Vulkan loader (no device, no window)
# REQUIRES_TO_STRING marks samples printing with vk::to_string outside of Debug-only code: their plain variants include
# vulkan_to_string.hpp themselves, but their module variants can't, so these are skipped with VULKAN_HPP_NO_TO_STRING
function( vulkan_hpp__setup_sample_variant )
	set( options CTEST RAII REQUIRES_TO_STRING )
	set( oneValueArgs NAME LINKAGE )
	set( multiValueArgs HEADERS SOURCES )
	cmake_parse_arguments( TARGET "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )

	if( NOT TARGET_NAME )
		message( FATAL_ERROR "NAME must be defined in vulkan_hpp__setup_sample_variant" )
	endif()
	if( NOT TARGET_LINKAGE )
		message( FATAL_ERROR "LINKAGE must be defined in vulkan_hpp__setup_sample_variant" )
	endif()
	if( NOT TARGET_SOURCES )
		set( TARGET_SOURCES ${TARGET_NAME}.cpp )
	endif()

	if( TARGET_RAII )
		set( SAMPLE_NAME   RAII_${TARGET_NAME} )
		set( SAMPLE_FOLDER RAII_Samples )
	else()
		set( SAMPLE_NAME   ${TARGET_NAME} )
		set( SAMPLE_FOLDER Samples )
	endif()

	if( VULKAN_HPP_BUILD_CXX_MODULE )
		if( TARGET_REQUIRES_TO_STRING AND VULKAN_HPP_NO_TO_STRING )
			message( STATUS "Skipping MODULE_${SAMPLE_NAME}: it needs vk::to_string, which VULKAN_HPP_NO_TO_STRING removes from the vulkan module" )
			return()
		endif()
		set( SAMPLE_TARGET_NAME MODULE_${SAMPLE_NAME} )
		if( TARGET_RAII )
			set( SAMPLE_LIBS RAII_utils::module )
		else()
			set( SAMPLE_LIBS utils::module_${TARGET_LINKAGE} )
		endif()
	else()
		set( SAMPLE_TARGET_NAME ${SAMPLE_NAME} )
		set( SAMPLE_LIBS utils_${TARGET_LINKAGE} )
		set( SAMPLE_PCH_REUSE utils_${TARGET_LINKAGE} )
	endif()
	if( TARGET_LINKAGE STREQUAL "static" )
		find_package( Vulkan REQUIRED )
		list( APPEND SAMPLE_LIBS ${Vulkan_LIBRARIES} )
	endif()

	vulkan_hpp__setup_sample(
		NAME      ${SAMPLE_TARGET_NAME}
		FOLDER    ${SAMPLE_FOLDER}
		PCH_REUSE ${SAMPLE_PCH_REUSE}
		HEADERS   ${TARGET_HEADERS}
		SOURCES   ${TARGET_SOURCES}
		LIBS      ${SAMPLE_LIBS} )

	if( TARGET_CTEST )
		add_test( NAME ${SAMPLE_TARGET_NAME} COMMAND ${SAMPLE_TARGET_NAME} )
	endif()
endfunction()

function( vulkan_hpp__setup_sample_raii )
	vulkan_hpp__setup_sample_variant( LINKAGE dynamic RAII ${ARGN} )
endfunction()

# set up CTest or add_subdirectory test
function( vulkan_hpp__setup_test )
	set( options CXX_MODULE IMPORT_STD )
	set( oneValueArgs NAME )
	set( multiValueArgs )
	cmake_parse_arguments( TARGET "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )

	if( VULKAN_HPP_TESTS_CTEST )
		# test to execute will be the passed NAME
		set( TARGET_TEST ${TARGET_NAME} )

		# change target name to reflect module setup
		if ( TARGET_CXX_MODULE )
			set( TARGET_NAME "MODULE_${TARGET_NAME}" )
		endif()

		# create isolated test environment
		add_test(NAME ${TARGET_NAME}
			COMMAND ${CMAKE_CTEST_COMMAND}
				--build-and-test
					"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/tests/${TARGET_TEST}"
					"${CMAKE_CURRENT_BINARY_DIR}/tests/${TARGET_NAME}"
				--build-generator ${CMAKE_GENERATOR}
				--build-options
					-D TARGET_NAME=${TARGET_NAME}
					-D TARGET_TEST=${TARGET_TEST}
					# forward vulkan options
					-D VULKAN_HPP_PRECOMPILE=${VULKAN_HPP_PRECOMPILE}
					-D VULKAN_HPP_RUN_GENERATOR=OFF
					-D VULKAN_HPP_GENERATOR_BUILD=OFF
					-D VULKAN_HPP_SAMPLES_BUILD=OFF
					-D VULKAN_HPP_TESTS_BUILD=OFF
					-D VULKAN_HPP_TESTS_CTEST=ON
					-D VULKAN_HPP_BUILD_WITH_LOCAL_VULKAN_HPP=${VULKAN_HPP_BUILD_WITH_LOCAL_VULKAN_HPP}
					-D VULKAN_HPP_BUILD_CXX_MODULE=${TARGET_CXX_MODULE}
					# forward specific compile definitions
					-D VULKAN_HPP_DISABLE_ENHANCED_MODE=${VULKAN_HPP_DISABLE_ENHANCED_MODE}
					-D VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=${VULKAN_HPP_DISPATCH_LOADER_DYNAMIC}
					-D VULKAN_HPP_FLAGS_MASK_TYPE_AS_PUBLIC=${VULKAN_HPP_FLAGS_MASK_TYPE_AS_PUBLIC}
					-D VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS=${VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS}
					-D VULKAN_HPP_HANDLES_MOVE_EXCHANGE=${VULKAN_HPP_HANDLES_MOVE_EXCHANGE}
					-D VULKAN_HPP_NO_CONSTRUCTORS=${VULKAN_HPP_NO_CONSTRUCTORS}
					-D VULKAN_HPP_NO_EXCEPTIONS=${VULKAN_HPP_NO_EXCEPTIONS}
					-D VULKAN_HPP_NO_NODISCARD_WARNINGS=${VULKAN_HPP_NO_NODISCARD_WARNINGS}
					-D VULKAN_HPP_NO_SETTERS=${VULKAN_HPP_NO_SETTERS}
					-D VULKAN_HPP_NO_SMART_HANDLE=${VULKAN_HPP_NO_SMART_HANDLE}
					-D VULKAN_HPP_NO_SPACESHIP_OPERATOR=${VULKAN_HPP_NO_SPACESHIP_OPERATOR}
					-D VULKAN_HPP_NO_TO_STRING=${VULKAN_HPP_NO_TO_STRING}
					-D VULKAN_HPP_NO_WIN32_PROTOTYPES=${VULKAN_HPP_NO_WIN32_PROTOTYPES}
					-D VULKAN_HPP_RAII_NO_EXCEPTIONS=${VULKAN_HPP_RAII_NO_EXCEPTIONS}
					-D VULKAN_HPP_SMART_HANDLE_IMPLICIT_CAST=${VULKAN_HPP_SMART_HANDLE_IMPLICIT_CAST}
					-D VULKAN_HPP_TYPESAFE_CONVERSION=${VULKAN_HPP_TYPESAFE_CONVERSION}
					-D VULKAN_HPP_USE_REFLECT=${VULKAN_HPP_USE_REFLECT}
					# forward compiler setup
					-D CMAKE_EXE_LINKER_FLAGS=${CMAKE_EXE_LINKER_FLAGS}
					-D CMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
					-D CMAKE_CXX_STANDARD=${CMAKE_CXX_STANDARD}
					-D CMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
					-D CMAKE_CXX_FLAGS=${CMAKE_CXX_FLAGS}
					-D CMAKE_CXX_STDLIB_MODULES_JSON=${CMAKE_CXX_STDLIB_MODULES_JSON})
	else()
		add_subdirectory( ${TARGET_NAME} )
	endif()
endfunction()

# set up single test project (called within tests/<test_name>/CMakeLists.txt)
function( vulkan_hpp__setup_test_project )
	# TARGET_* variables set in the specific test instance (see vulkan_hpp__setup_test)
	if( VULKAN_HPP_TESTS_CTEST )
		add_executable( ${TARGET_NAME} "${TARGET_TEST}.cpp" )
		vulkan_hpp__setup_warning_level( NAME ${TARGET_NAME} )
		if ( VULKAN_HPP_BUILD_CXX_MODULE )
			target_link_libraries( ${TARGET_NAME} PRIVATE Vulkan::HppModule )
			target_compile_definitions( ${TARGET_NAME} PRIVATE VULKAN_HPP_USE_CXX_MODULE )
			set_target_properties( ${TARGET_NAME} PROPERTIES
				CXX_SCAN_FOR_MODULES ON )
		else()
			target_link_libraries( ${TARGET_NAME} PRIVATE Vulkan::Hpp )
		endif()
	else()
		set( CPP_FILE ${TARGET_NAME}.cpp )

		vulkan_hpp__setup_project( NAME ${TARGET_NAME} )
		add_executable( ${TARGET_NAME} ${CPP_FILE} )

		target_link_libraries( ${TARGET_NAME} PUBLIC Vulkan::Hpp )
		target_compile_definitions( ${TARGET_NAME} PUBLIC ${TARGET_COMPILE_DEFINITIONS} )

		vulkan_hpp__setup_platform( NAME ${TARGET_NAME} )
		vulkan_hpp__setup_warning_level( NAME ${TARGET_NAME} )

		set_target_properties( ${TARGET_NAME} PROPERTIES CXX_STANDARD_REQUIRED ON FOLDER "Tests" )
		target_link_libraries( ${TARGET_NAME} PRIVATE ${TARGET_LIBRARIES} )
	endif()
endfunction()

# create Vulkan::Hpp and possibly Vulkan::HppModule targets
vulkan_hpp__setup_vulkan_targets()

if( VULKAN_HPP_SAMPLES_BUILD )
	# external libraries
	# glm's C++ named module (glm.cppm) only comes with the bundled glm/ submodule, so module builds always use that one
	if( NOT VULKAN_HPP_BUILD_CXX_MODULE )
		find_package( glm QUIET )
	endif()
	if( VULKAN_HPP_BUILD_CXX_MODULE OR NOT glm_FOUND )
		add_subdirectory( glm )
		if( VULKAN_HPP_BUILD_CXX_MODULE )
			# build glm's C++ named module (glm.cppm), reused by utils::module_* below
			vulkan_hpp__setup_glm_module()
		endif()
	endif()

	find_package( glfw3 QUIET )
	if( NOT glfw3_FOUND )
		set( GLFW_BUILD_EXAMPLES OFF )
		set( GLFW_BUILD_TESTS OFF )
		add_subdirectory( glfw )
	endif()

	find_package( glslang QUIET )
	if( NOT glslang_FOUND )
		set( ENABLE_OPT OFF ) # could use ALLOW_EXTERNAL_SPIRV_TOOLS=ON instead
		add_subdirectory( glslang )
	endif()

	add_subdirectory( samples/utils )
	add_subdirectory( RAII_Samples/utils )
endif()

if( VULKAN_HPP_SAMPLES_BUILD )
	# samples, some of which register themselves as smoke tests (see vulkan_hpp__setup_sample_variant)
	enable_testing()
	add_subdirectory( samples )
	add_subdirectory( RAII_Samples )
endif()

if( VULKAN_HPP_TESTS_BUILD )
	enable_testing()
	add_subdirectory( tests )
endif()

if( ${VULKAN_HPP_INSTALL} )
	include( GNUInstallDirs )

	set( VK_GENERATED_VULKAN_HEADERS
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_enums.hpp
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_format_traits.hpp
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_funcs.hpp
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_handles.hpp
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_hash.hpp
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_hpp_macros.hpp
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_raii.hpp
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_static_assertions.hpp
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_structs.hpp
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_to_string.hpp
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_video.hpp
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan.cppm
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan_video.cppm
		${VulkanHeaders_INCLUDE_DIR}/vulkan/vulkan.hpp
	)
	install( FILES ${VK_GENERATED_VULKAN_HEADERS} DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/vulkan )

endif()
