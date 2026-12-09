# PractRand test.
# Use PractRand 0.94 (pujlic domain), which is downloaded from SourceForge and patched by the *.patch here.
# It doesn't have CMake support, so RNG_test is manually built here in the manner unix/makefile builds it.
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

# build the runner program which feeds an RNG stream to RNG_test process
add_executable(practrand practrand.cc)
target_link_libraries(practrand PRIVATE melty2_verify_dynrng)
target_compile_definitions(practrand PRIVATE MELTY2_VERIFY_RNG_TEST="$<TARGET_FILE:RNG_test>")
target_compile_options(practrand PRIVATE -Wall -Wextra)
add_dependencies(practrand RNG_test)
