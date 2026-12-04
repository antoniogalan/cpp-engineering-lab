foreach(mode control invalid)
  execute_process(COMMAND "${CMAKE_COMMAND}" --build "${BUILD_DIR}"
    --config "${CONFIG}" --target "${CASE}_${mode}"
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
  file(WRITE "${BUILD_DIR}/${CASE}-${mode}.log" "${output}\n${error}")
  if(mode STREQUAL "control" AND NOT result STREQUAL "0")
    message(FATAL_ERROR "Positive control failed: ${output}\n${error}")
  elseif(mode STREQUAL "invalid" AND result STREQUAL "0")
    message(FATAL_ERROR "Invalid use unexpectedly compiled: ${CASE}")
  endif()
  if(mode STREQUAL "invalid")
    set(diagnostics "${output}\n${error}")
    # GCC and Clang must report a source-level conversion error, rather than
    # a failed build command, missing header, linker error or stale target.
    if(NOT diagnostics MATCHES "${CASE}\\.cpp:[0-9]+:[0-9]+: error:" OR
       NOT diagnostics MATCHES "conversion|convert|no matching" OR
       diagnostics MATCHES "No such file|file not found|fatal error:")
      message(FATAL_ERROR "Unexpected failure for ${CASE}: ${diagnostics}")
    endif()
  endif()
endforeach()
