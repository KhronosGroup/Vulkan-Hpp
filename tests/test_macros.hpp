// SPDX-FileCopyrightText: 2026 NVIDIA CORPORATION
// SPDX-License-Identifier: Apache-2.0

#pragma once
#include <cstdlib>
#include <iostream>
#ifdef _MSC_VER
#  define VULKAN_HPP_TEST_ASSERT_WARNING_PUSH __pragma( warning( push ) ) __pragma( warning( disable : 4127 ) )
#  define VULKAN_HPP_TEST_ASSERT_WARNING_POP __pragma( warning( pop ) )
#else
#  define VULKAN_HPP_TEST_ASSERT_WARNING_PUSH
#  define VULKAN_HPP_TEST_ASSERT_WARNING_POP
#endif
#define release_assert( x )                                                                            \
  do                                                                                                   \
  {                                                                                                    \
    VULKAN_HPP_TEST_ASSERT_WARNING_PUSH                                                                 \
    if ( !( x ) )                                                                                      \
    {                                                                                                  \
      std::cout << __FILE__ << ':' << __LINE__ << ": Assertion \'" << #x << "\' failed." << std::endl; \
      std::abort();                                                                                    \
    }                                                                                                  \
    VULKAN_HPP_TEST_ASSERT_WARNING_POP                                                                  \
  } while ( false )

