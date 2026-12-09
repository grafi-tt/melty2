# SPDX-License-Identifier: Apache-2.0
# build/hwd32, the Hamming-weight dependency test of 32bit words (MELTY2_VERIFY_HWD of ../../CMakeLists.txt), on the
# output stream of the flags of ../dynrng_stream.h made in the process (see hwd_main.cc): hwd.c of Blackman and Vigna
# (GPL; hwd32 is GPL as well), downloaded from the repository github.com/vigna/hwd-repr at a fixed commit (checked by
# its SHA-256), with prngs_hwd.c and hwd_main.cc here. The test is the same as that of https://prng.di.unimi.it/hwd.c
# (which differs in comments and in the allocation of the memory, with no version).
include(FetchContent)
FetchContent_Declare(hwd
  URL https://raw.githubusercontent.com/vigna/hwd-repr/c4c188d4efd2aa5c23d53182d5b750b1e8345952/hwd.c
  URL_HASH SHA256=daf276af8373224a0a2d14e7a1e0ec4793dfb2eb5792fd059323ebcb77ebc671
  DOWNLOAD_NO_EXTRACT TRUE
)
FetchContent_MakeAvailable(hwd)
add_executable(hwd32 ${hwd_SOURCE_DIR}/hwd.c hwd_main.cc)
target_include_directories(hwd32 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(hwd32 PRIVATE HWD_BITS=32)
# the main() of hwd.c is called by that of hwd_main.cc, which takes the flags of the stream
set_source_files_properties(${hwd_SOURCE_DIR}/hwd.c PROPERTIES COMPILE_DEFINITIONS main=hwd_main)
set_target_properties(hwd32 PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
target_compile_options(hwd32 PRIVATE ${cpu_flags})
target_link_libraries(hwd32 PRIVATE melty2_verify_dynrng m)
