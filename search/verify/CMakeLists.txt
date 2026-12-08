# SPDX-License-Identifier: Apache-2.0
# The tools on the output streams of structures given at run time (MELTY2_VERIFY of ../CMakeLists.txt): build/gen,
# genlow and genpair, and build/bcsub with TestU01 (MELTY2_VERIFY_BCSUB), by the generator of generator.hpp, which
# compiles a structure by the C++ compiler of this build into a shared object (cached in build/verify_cache), with the
# flags of the CPU code of the search.
add_library(melty2_verify_generator STATIC generator.cc)
target_link_libraries(melty2_verify_generator PUBLIC melty2_search_common ${CMAKE_DL_LIBS})
target_compile_definitions(melty2_verify_generator PRIVATE
  MELTY2_VERIFY_CXX="${CMAKE_CXX_COMPILER}"
  MELTY2_VERIFY_CXXFLAGS="-O3$<$<BOOL:${MELTY2_SEARCH_NATIVE}>: -march=native>"
  MELTY2_VERIFY_CACHE="${CMAKE_BINARY_DIR}/verify_cache")
target_compile_options(melty2_verify_generator PRIVATE -Wall -Wextra)

if(MELTY2_VERIFY)
  foreach(t gen genlow genpair)
    add_executable(${t} ${t}.cc)
    target_link_libraries(${t} PRIVATE melty2_verify_generator)
    target_compile_options(${t} PRIVATE -Wall -Wextra)
  endforeach()
endif()

if(MELTY2_VERIFY_BCSUB)
  # TestU01: an installation (under TestU01_ROOT if given)
  find_path(MELTY2_TESTU01_INCLUDE_DIR bbattery.h HINTS ${TestU01_ROOT}/include REQUIRED)
  foreach(l testu01 probdist mylib)
    find_library(MELTY2_TESTU01_${l} ${l} HINTS ${TestU01_ROOT}/lib REQUIRED)
  endforeach()
  add_executable(bcsub bcsub.cc)
  target_include_directories(bcsub PRIVATE ${MELTY2_TESTU01_INCLUDE_DIR})
  target_link_libraries(bcsub PRIVATE melty2_verify_generator ${MELTY2_TESTU01_testu01} ${MELTY2_TESTU01_probdist}
                                      ${MELTY2_TESTU01_mylib} m)
  target_compile_options(bcsub PRIVATE -Wall -Wextra)
endif()
