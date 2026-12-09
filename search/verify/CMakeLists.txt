# SPDX-License-Identifier: Apache-2.0
# build/generate on the output streams of structures given at run time (MELTY2_VERIFY of ../CMakeLists.txt). The
# library melty2_verify_generator of the tools of verify/ (generate, bcsub/, practrand/ and hwd/): the stream of their
# common flags (stream.hpp), by the generator of generator.hpp, which compiles a structure by the C++ compiler of this
# build into a shared object (cached in build/verify_cache), with the flags of the CPU code of the search.
add_library(melty2_verify_generator STATIC generator.cc stream.cc)
target_link_libraries(melty2_verify_generator PUBLIC melty2_search_common ${CMAKE_DL_LIBS})
target_compile_definitions(melty2_verify_generator PRIVATE
  MELTY2_VERIFY_CXX="${CMAKE_CXX_COMPILER}"
  MELTY2_VERIFY_CXXFLAGS="-O3$<$<BOOL:${MELTY2_SEARCH_NATIVE}>: -march=native>"
  MELTY2_VERIFY_CACHE="${CMAKE_BINARY_DIR}/verify_cache")
target_compile_options(melty2_verify_generator PRIVATE -Wall -Wextra)

if(MELTY2_VERIFY)
  add_executable(generate generate.cc)
  target_link_libraries(generate PRIVATE melty2_verify_generator)
  target_compile_options(generate PRIVATE -Wall -Wextra)
endif()
