cmake_minimum_required(VERSION 3.13)
project(MallocChecker)

# Find LLVM
find_package(LLVM REQUIRED CONFIG)
find_package(Clang REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

# Include LLVM/Clang headers
include_directories(${LLVM_INCLUDE_DIRS} ${CLANG_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

# Build the plugin as a shared library (.so)
add_library(MallocChecker MODULE MallocChecker.cpp)

# Link against Clang libraries
target_link_libraries(MallocChecker
  PRIVATE
  clangAST
  clangBasic
  clangFrontend
  clangSerialization
)

# Use C++17
set_target_properties(MallocChecker PROPERTIES
  CXX_STANDARD 17
  CXX_STANDARD_REQUIRED ON
)
