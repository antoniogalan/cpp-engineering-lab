foreach(mode control invalid)
  execute_process(COMMAND "${CMAKE_COMMAND}" --build "${BUILD_DIR}"
    --config "${CONFIG}" --target "copying_payload_move_only_${mode}"
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
  file(WRITE "${BUILD_DIR}/copying_payload_move_only-${mode}.log" "${output}\n${error}")
  if(mode STREQUAL "control" AND NOT result STREQUAL "0")
    message(FATAL_ERROR "Reference control failed: ${output}\n${error}")
  elseif(mode STREQUAL "invalid" AND (NOT result MATCHES "^[0-9]+$" OR result STREQUAL "0"))
    message(FATAL_ERROR "Expected the by-value object build to fail: ${output}\n${error}")
  endif()
  # A build-tool failure is insufficient. Check the source location, without
  # matching the compiler's explanation of the deleted constructor.
  if(mode STREQUAL "invalid" AND NOT "${output}\n${error}" MATCHES "move_only\\.cpp:[0-9]+:[0-9]+:")
    message(FATAL_ERROR "Expected a diagnostic in the fixture: ${output}\n${error}")
  endif()
endforeach()
