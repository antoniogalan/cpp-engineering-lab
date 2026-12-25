set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(copying_payload INTERFACE)
target_include_directories(copying_payload INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")

add_executable(copying_payload_example examples/main.cpp)
target_link_libraries(copying_payload_example PRIVATE copying_payload)

if(BUILD_TESTING)
  add_executable(copying_payload_runtime_tests tests/runtime_tests.cpp)
  target_link_libraries(copying_payload_runtime_tests PRIVATE copying_payload)
  add_test(NAME copying_payload.runtime COMMAND copying_payload_runtime_tests)

  foreach(mode control invalid)
    add_library(copying_payload_move_only_${mode} OBJECT EXCLUDE_FROM_ALL
      tests/compile_fail/move_only.cpp)
    target_link_libraries(copying_payload_move_only_${mode} PRIVATE copying_payload)
  endforeach()
  target_compile_definitions(copying_payload_move_only_invalid PRIVATE EXERCISE_INVALID_USE)
  add_test(NAME copying_payload.compile_fail.move_only
    COMMAND "${CMAKE_COMMAND}" -DBUILD_DIR=${PROJECT_BINARY_DIR}
      -DCONFIG=$<CONFIG> -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/ExpectMoveOnlyFailure.cmake")
  set_tests_properties(copying_payload.compile_fail.move_only PROPERTIES RUN_SERIAL TRUE)
endif()

option(COPYING_PAYLOAD_BUILD_UNSAFE "Build standalone examples with undefined behavior" OFF)
if(COPYING_PAYLOAD_BUILD_UNSAFE)
  foreach(container map unordered_map vector)
    add_executable(copying_payload_unsafe_${container} unsafe/${container}.cpp)
    target_link_libraries(copying_payload_unsafe_${container} PRIVATE copying_payload)
  endforeach()
endif()
