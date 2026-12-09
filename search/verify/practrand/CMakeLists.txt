# SPDX-License-Identifier: Apache-2.0
# build/practrand, PractRand on the output stream of the flags of ../dynrng_stream.h (see practrand.cc), and
# build/RNG_test of PractRand 0.94 (public domain), which it runs (MELTY2_VERIFY_PRACTRAND of ../../CMakeLists.txt).
# The source is downloaded from SourceForge (checked by its SHA-256), patched by the *.patch here (by patch), and
# built as unix/makefile of its distribution builds it, as it has no CMake build of its own.
include(FetchContent)
find_program(MELTY2_VERIFY_PATCH patch REQUIRED)
FetchContent_Declare(practrand
  URL https://downloads.sourceforge.net/project/pracrand/PractRand_0.94.zip
  URL_HASH SHA256=3e6e52d8ddfc1060d0de7a354f6bc813f8717987786b43e441c901fa64236849
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  PATCH_COMMAND ${MELTY2_VERIFY_PATCH} -p1 -i ${CMAKE_CURRENT_SOURCE_DIR}/practrand-0.94-fix-missing-return.patch
        COMMAND ${MELTY2_VERIFY_PATCH} -p1 -i ${CMAKE_CURRENT_SOURCE_DIR}/practrand-0.94-fix-include-case.patch
)
FetchContent_MakeAvailable(practrand)
file(GLOB practrand_sources ${practrand_SOURCE_DIR}/src/*.cpp ${practrand_SOURCE_DIR}/src/RNGs/*.cpp
                            ${practrand_SOURCE_DIR}/src/RNGs/other/*.cpp)
find_package(Threads REQUIRED)
add_executable(RNG_test ${practrand_sources} ${practrand_SOURCE_DIR}/tools/RNG_test.cpp)
target_include_directories(RNG_test PRIVATE ${practrand_SOURCE_DIR}/include ${practrand_SOURCE_DIR}/tools)
set_target_properties(RNG_test PROPERTIES CXX_STANDARD 11 CXX_EXTENSIONS OFF)
target_compile_options(RNG_test PRIVATE ${cpu_flags} -w)
target_link_libraries(RNG_test PRIVATE Threads::Threads)

add_executable(practrand practrand.cc)
target_link_libraries(practrand PRIVATE melty2_verify_dynrng)
target_compile_definitions(practrand PRIVATE MELTY2_VERIFY_RNG_TEST="$<TARGET_FILE:RNG_test>")
target_compile_options(practrand PRIVATE -Wall -Wextra)
add_dependencies(practrand RNG_test)
