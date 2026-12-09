# TestU01 battery runner.
# TestU01 (its library testu01 of the batteries, with probdist and mylib) is that of the modules of testu01_gpu
# (the submodule ../../third_party/testu01_gpu). If TESTU01_GPU_BUILD_TESTU01 (shared with testu01_gpu) is set,
# it's built from source (donwnloaded from GitHub https://github.com/umontreal-simul/TestU01-2009/); otherwise
# system installation is used.
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/testu01_gpu/cmake)
if(TESTU01_GPU_BUILD_TESTU01)
  include(BuildTestU01)
else()
  find_package(TestU01 REQUIRED COMPONENTS testu01)
endif()

add_executable(bcsub bcsub.cc)
target_link_libraries(bcsub PRIVATE melty2_verify_dynrng TestU01::testu01)
target_compile_options(bcsub PRIVATE -Wall -Wextra)
