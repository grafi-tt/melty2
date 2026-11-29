# Declare object library of melty2_rawblkgen.c for an instruction set
macro(melty2_add_rawblkgen_lib_ suffix)
  # melty2_rawblkgen_${suffix}_ for melty2, and melty2_rawblkgen_swap32ctr_${suffix}_ for melty2_bulkgen_swap32ctr (see below).
  foreach(o melty2_rawblkgen_${suffix}_ melty2_rawblkgen_swap32ctr_${suffix}_)
    add_library(${o} OBJECT melty2_rawblkgen.c)
    target_include_directories(${o} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)
    target_compile_features(${o} PRIVATE c_std_99)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
      target_compile_options(${o} PRIVATE -std=c99 -Wall -Wextra -Wpedantic -Werror $<$<NOT:$<CONFIG:Debug>>:-O3>)
    endif()
  endforeach()
  target_compile_definitions(melty2_rawblkgen_swap32ctr_${suffix}_ PRIVATE MELTY2_INTERNAL_SWAP32_CTR)
  set_target_properties(melty2_rawblkgen_swap32ctr_${suffix}_ PROPERTIES EXCLUDE_FROM_ALL ON)
  if(MELTY2_ENABLE_CPU_FEATURES)
    target_compile_definitions(melty2_rawblkgen_${suffix}_ PRIVATE MELTY2_RAWBLKGEN_SUFFIX=${suffix})
    target_compile_definitions(melty2_rawblkgen_swap32ctr_${suffix}_ PRIVATE MELTY2_RAWBLKGEN_SUFFIX=${suffix})
  endif()
endmacro()

# Add the build rule of an object library for melty2_rawblkgen.c, compiled with the options given after suffix
macro(melty2_use_rawblkgen_lib_ suffix)
  foreach(o melty2_rawblkgen_${suffix}_ melty2_rawblkgen_swap32ctr_${suffix}_)
    target_compile_options(${o} PRIVATE ${ARGN})
  endforeach()
  list(APPEND MELTY2_RAWBLKGEN_LIBS melty2_rawblkgen_${suffix}_)
  list(APPEND MELTY2_RAWBLKGEN_SWAP32CTR_LIBS melty2_rawblkgen_swap32ctr_${suffix}_)
endmacro()

melty2_add_rawblkgen_lib_(avx512)
melty2_add_rawblkgen_lib_(avx2)
melty2_add_rawblkgen_lib_(sse2)
melty2_add_rawblkgen_lib_(sve)
melty2_add_rawblkgen_lib_(neon)
melty2_add_rawblkgen_lib_(generic)

melty2_use_rawblkgen_lib_(generic)

if(MELTY2_ENABLE_CPU_FEATURES)
  foreach(l_ melty2_rawblkgen_dispatch_ melty2_rawblkgen_swap32ctr_dispatch_)
    add_library(${l_} OBJECT melty2_rawblkgen_dispatch.c)
    target_include_directories(${l_} PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/../include
      ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/cpu_features/include
    )
    target_compile_features(${l_} PRIVATE c_std_11)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
      target_compile_options(${l_} PRIVATE -std=c11 -Wall -Wextra -Wpedantic -Werror)
    endif()
    if(MSVC)
      target_compile_options(${l_} PRIVATE /experimental:c11atomics)
    endif()
  endforeach()
  target_compile_definitions(melty2_rawblkgen_swap32ctr_dispatch_ PRIVATE MELTY2_INTERNAL_SWAP32_CTR)
  set_target_properties(melty2_rawblkgen_swap32ctr_dispatch_ PROPERTIES EXCLUDE_FROM_ALL ON)
  list(APPEND MELTY2_RAWBLKGEN_LIBS melty2_rawblkgen_dispatch_)
  list(APPEND MELTY2_RAWBLKGEN_SWAP32CTR_LIBS melty2_rawblkgen_swap32ctr_dispatch_)

  if(MSVC)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
      melty2_use_rawblkgen_lib_(avx512 /arch:AVX512)
      melty2_use_rawblkgen_lib_(avx2 /arch:AVX2)
    endif()
  else()
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
      melty2_use_rawblkgen_lib_(avx512 -mavx512f)
      melty2_use_rawblkgen_lib_(avx2 -mavx2)
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^i.86$")
      melty2_use_rawblkgen_lib_(avx2 -mavx2)
      melty2_use_rawblkgen_lib_(sse2 -msse2)
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm64|ARM64|aarch64)" )
      melty2_use_rawblkgen_lib_(sve -march=armv8.2-a+sve)
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^arm")
      melty2_use_rawblkgen_lib_(neon -mfpu=neon)
    endif()
  endif()
endif()

foreach(l ${MELTY2_RAWBLKGEN_LIBS})
  list(APPEND MELTY2_RAWBLKGEN_OBJS $<TARGET_OBJECTS:${l}>)
endforeach()
add_library(melty2 melty2_gen.c melty2_init.c ${MELTY2_RAWBLKGEN_OBJS})

target_include_directories(melty2 PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
  $<INSTALL_INTERFACE:include>
)
target_compile_features(melty2 PUBLIC c_std_99)
set_target_properties(melty2 PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION ${PROJECT_VERSION_MAJOR})
if(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
  target_compile_options(melty2 PRIVATE -std=c99 -Wall -Wextra -Wpedantic -Werror)
endif()
if(MELTY2_ENABLE_CPU_FEATURES)
  target_link_libraries(melty2 PRIVATE cpu_features)
endif()

get_target_property(melty2_use_pic_ melty2 POSITION_INDEPENDENT_CODE)
set_target_properties(${MELTY2_RAWBLKGEN_LIBS} PROPERTIES POSITION_INDEPENDENT_CODE ${melty2_use_pic_})

# The library melty2_bulkgen_swap32ctr is for the bulk generation with the lower and upper 32bit of the counter swapped,
# built from the same sources with MELTY2_INTERNAL_SWAP32_CTR. It is for the testing, such as the statistical tests of
# the other counter order (the upper 32bit incrementing first) by bigcrush/; it is not a part of the melty2 API and is
# not installed. It is built only for the targets linking it.
foreach(l ${MELTY2_RAWBLKGEN_SWAP32CTR_LIBS})
  list(APPEND MELTY2_RAWBLKGEN_SWAP32CTR_OBJS $<TARGET_OBJECTS:${l}>)
endforeach()
add_library(melty2_bulkgen_swap32ctr STATIC EXCLUDE_FROM_ALL melty2_gen.c ${MELTY2_RAWBLKGEN_SWAP32CTR_OBJS})

target_compile_definitions(melty2_bulkgen_swap32ctr PRIVATE MELTY2_INTERNAL_SWAP32_CTR)
target_include_directories(melty2_bulkgen_swap32ctr PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(melty2_bulkgen_swap32ctr PUBLIC c_std_99)
if(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
  target_compile_options(melty2_bulkgen_swap32ctr PRIVATE -std=c99 -Wall -Wextra -Wpedantic -Werror)
endif()
target_link_libraries(melty2_bulkgen_swap32ctr PUBLIC melty2)
if(MELTY2_ENABLE_CPU_FEATURES)
  target_link_libraries(melty2_bulkgen_swap32ctr PRIVATE cpu_features)
endif()

# Header-only GPU implementation (melty2_gpu.h) for CUDA and HIP
add_library(melty2_gpu INTERFACE)
target_include_directories(melty2_gpu INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
  $<INSTALL_INTERFACE:include>
)

install(TARGETS melty2 melty2_gpu EXPORT melty2-config)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../include/ DESTINATION include)
install(EXPORT melty2-config DESTINATION lib/cmake/melty2)
# find_package(melty2 0.1) takes any 0.1.x, whose outputs are the same, and not 0.2 or later
include(CMakePackageConfigHelpers)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/melty2-config-version.cmake
                                 COMPATIBILITY SameMinorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/melty2-config-version.cmake DESTINATION lib/cmake/melty2)
