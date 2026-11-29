# SPDX-License-Identifier: Apache-2.0
# build/hwd32, the Hamming-weight dependency test of 32bit words (MELTY2_VERIFY_HWD of ../../CMakeLists.txt), on the
# output stream of the structure MELTY2_VERIFY_HWD_STRUCTURE made in the process (see hwd_gen.cc): hwd.c of Blackman
# and Vigna (GPL; hwd32 is GPL as well), downloaded from the repository github.com/vigna/hwd-repr at a fixed commit
# (checked by its SHA-256), with prngs_hwd.c here. The test is the same as that of https://prng.di.unimi.it/hwd.c
# (which differs in comments and in the allocation of the memory, with no version).
# The structure is compiled in by kern.hpp of ../mkkern.py --prefixes, remade at the build when the files it reads
# change (by its DEPFILE, without the configuration again).
set(MELTY2_VERIFY_HWD_STRUCTURE kMelty2 CACHE STRING
    "the structure of hwd32: a name kXxx of ../arx.hpp (e.g. kMelty2), or @FILE, FILE holding the ops (relative to ../..)")
include(FetchContent)
FetchContent_Declare(hwd
  URL https://raw.githubusercontent.com/vigna/hwd-repr/c4c188d4efd2aa5c23d53182d5b750b1e8345952/hwd.c
  URL_HASH SHA256=daf276af8373224a0a2d14e7a1e0ec4793dfb2eb5792fd059323ebcb77ebc671
  DOWNLOAD_NO_EXTRACT TRUE
)
FetchContent_MakeAvailable(hwd)
find_package(Python3 3.14 REQUIRED COMPONENTS Interpreter)
set(kern ${CMAKE_CURRENT_BINARY_DIR}/kern.hpp)
add_custom_command(OUTPUT ${kern}
  COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/../mkkern.py --prefixes "${MELTY2_VERIFY_HWD_STRUCTURE}"
          --output ${kern} --depfile ${kern}.d
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../mkkern.py ${CMAKE_CURRENT_SOURCE_DIR}/../../arx.py
  DEPFILE ${kern}.d
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  COMMENT "kern.hpp of hwd32: ${MELTY2_VERIFY_HWD_STRUCTURE}"
  VERBATIM
)
add_executable(hwd32 ${hwd_SOURCE_DIR}/hwd.c hwd_gen.cc ${kern})
target_include_directories(hwd32 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_compile_definitions(hwd32 PRIVATE HWD_BITS=32)
set_target_properties(hwd32 PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
target_compile_options(hwd32 PRIVATE ${cpu_flags})
target_link_libraries(hwd32 PRIVATE melty2_search_common m)
