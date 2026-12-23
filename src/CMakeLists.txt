# Declare object library of melty2_rawblkgen.c for an instruction set
macro(melty2_add_rawblkgen_lib_ suffix)
  add_library(melty2_rawblkgen_${suffix}_ OBJECT melty2_rawblkgen.c)
  target_include_directories(melty2_rawblkgen_${suffix}_ PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)
  target_compile_features(melty2_rawblkgen_${suffix}_ PRIVATE c_std_99)
  if(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
    target_compile_options(melty2_rawblkgen_${suffix}_ PRIVATE -std=c99 -Wall -Wextra -Wpedantic -Werror $<$<NOT:$<CONFIG:Debug>>:-O3>)
  endif()
  if(MELTY2_ENABLE_CPU_FEATURES)
    target_compile_definitions(melty2_rawblkgen_${suffix}_ PRIVATE MELTY2_RAWBLKGEN_SUFFIX=${suffix})
  endif()
endmacro()

# Add the build rule of an object library for melty2_rawblkgen.c, compiled with the options given after suffix
macro(melty2_use_rawblkgen_lib_ suffix)
  target_compile_options(melty2_rawblkgen_${suffix}_ PRIVATE ${ARGN})
  list(APPEND MELTY2_RAWBLKGEN_LIBS melty2_rawblkgen_${suffix}_)
endmacro()

melty2_add_rawblkgen_lib_(avx512)
melty2_add_rawblkgen_lib_(avx2)
melty2_add_rawblkgen_lib_(sse2)
melty2_add_rawblkgen_lib_(sve)
melty2_add_rawblkgen_lib_(neon)
melty2_add_rawblkgen_lib_(generic)

melty2_use_rawblkgen_lib_(generic)

if(MELTY2_ENABLE_CPU_FEATURES)
  add_library(melty2_rawblkgen_dispatch_ OBJECT melty2_rawblkgen_dispatch.c)
  target_include_directories(melty2_rawblkgen_dispatch_ PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/cpu_features/include
  )
  target_compile_features(melty2_rawblkgen_dispatch_ PRIVATE c_std_11)
  if(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
    target_compile_options(melty2_rawblkgen_dispatch_ PRIVATE -std=c11 -Wall -Wextra -Wpedantic -Werror)
  endif()
  if(MSVC)
    target_compile_options(melty2_rawblkgen_dispatch_ PRIVATE /experimental:c11atomics)
  endif()
  list(APPEND MELTY2_RAWBLKGEN_LIBS melty2_rawblkgen_dispatch_)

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
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm64|ARM64|aarch64)")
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

# Header-only GPU implementation (melty2_gpu.h) for CUDA and HIP
add_library(melty2_gpu INTERFACE)
target_include_directories(melty2_gpu INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
  $<INSTALL_INTERFACE:include>
)

install(TARGETS melty2 melty2_gpu EXPORT melty2-config)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../include/ DESTINATION include)
install(EXPORT melty2-config DESTINATION lib/cmake/melty2)
# find_package(melty2 0.2) takes any 0.2.x, whose outputs are the same, and not 0.1 or 0.3 or later
include(CMakePackageConfigHelpers)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/melty2-config-version.cmake
                                 COMPATIBILITY SameMinorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/melty2-config-version.cmake DESTINATION lib/cmake/melty2)
