# SPDX-License-Identifier: Apache-2.0
# build/bcsub, tests of TestU01 on the output stream of a structure (MELTY2_VERIFY_BCSUB of ../../CMakeLists.txt), by
# the generator of ../generator.hpp. TestU01 (its library testu01 of the batteries, with probdist and mylib) is that of
# the modules of testu01_gpu (the submodule ../../third_party/testu01_gpu): built from its source, downloaded from
# GitHub, if TESTU01_GPU_BUILD_TESTU01 (shared with testu01_gpu when it is built along), else an installation (under
# TestU01_ROOT if given).
set(testu01_gpu_cmake ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/testu01_gpu/cmake)
if(NOT EXISTS ${testu01_gpu_cmake}/BuildTestU01.cmake)
  message(FATAL_ERROR "bcsub takes the modules of TestU01 from testu01_gpu, not checked out at ${testu01_gpu_cmake} "
    "(git submodule update --init search/third_party/testu01_gpu)")
endif()
list(APPEND CMAKE_MODULE_PATH ${testu01_gpu_cmake})
if(TESTU01_GPU_BUILD_TESTU01)
  include(BuildTestU01)
else()
  find_package(TestU01 REQUIRED COMPONENTS testu01)
endif()
add_executable(bcsub bcsub.cc)
target_link_libraries(bcsub PRIVATE melty2_verify_generator TestU01::testu01)
target_compile_options(bcsub PRIVATE -Wall -Wextra)
