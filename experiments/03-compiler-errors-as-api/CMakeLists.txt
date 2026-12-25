set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(compiler_errors INTERFACE)
target_include_directories(compiler_errors INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")

add_executable(compiler_errors_example examples/main.cpp)
target_link_libraries(compiler_errors_example PRIVATE compiler_errors)

if(BUILD_TESTING)
  add_executable(compiler_errors_runtime_tests tests/runtime_tests.cpp)
  target_link_libraries(compiler_errors_runtime_tests PRIVATE compiler_errors)
  add_test(NAME compiler_errors.runtime COMMAND compiler_errors_runtime_tests)

  function(add_diagnostic_object target source)
    add_library(${target} OBJECT EXCLUDE_FROM_ALL tests/compile_fail/${source}.cpp)
    target_link_libraries(${target} PRIVATE compiler_errors)
  endfunction()

  function(expect_diagnostic name control invalid evidence)
    add_test(NAME compiler_errors.compile_fail.${name}
      COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${PROJECT_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
        "-DCONTROL=${control}" "-DINVALID=${invalid}" "-DEVIDENCE=${evidence}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/ExpectDiagnostic.cmake")
    set_tests_properties(compiler_errors.compile_fail.${name} PROPERTIES RUN_SERIAL TRUE)
  endfunction()

  set(message_cases missing_id missing_serializer incompatible_buffer incorrect_return mutable_serializer)
  set(message_types MissingIdentifier MissingSerializer IncompatibleBuffer IncorrectReturn MutableSerializer)
  set(assertion_fragments
    "Message id() must be callable on const"
    "must be callable on const with a writable byte span"
    "must be callable on const with a writable byte span"
    "must return a byte count convertible to std::size_t"
    "must be callable on const with a writable byte span")

  foreach(design unconstrained asserted constrained)
    set(control compiler_errors_${design}_control)
    add_diagnostic_object(${control} message)
    target_compile_definitions(${control} PRIVATE SERIALIZER=${design} MESSAGE_CASE=0)

    foreach(index RANGE 0 4)
      list(GET message_cases ${index} case)
      list(GET message_types ${index} evidence)
      if(design STREQUAL "asserted")
        list(GET assertion_fragments ${index} evidence)
      endif()
      math(EXPR message_case "${index} + 1")
      set(invalid compiler_errors_${design}_${case})
      add_diagnostic_object(${invalid} message)
      target_compile_definitions(${invalid} PRIVATE SERIALIZER=${design} MESSAGE_CASE=${message_case})
      expect_diagnostic(${design}.${case} ${control} ${invalid} "${evidence}")
    endforeach()
  endforeach()

  foreach(case overload channel)
    add_diagnostic_object(compiler_errors_${case}_control ${case})
    add_diagnostic_object(compiler_errors_${case}_invalid ${case})
    target_compile_definitions(compiler_errors_${case}_invalid PRIVATE EXERCISE_INVALID_USE)
  endforeach()
  expect_diagnostic(overload compiler_errors_overload_control compiler_errors_overload_invalid
    "route requires an integral argument")
  expect_diagnostic(channel compiler_errors_channel_control compiler_errors_channel_invalid
    "validated_channel")
endif()
