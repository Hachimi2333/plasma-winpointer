# Frozen Windows 11 Q16.16 pointer engine and 160-step state baseline.
set(frozen_files
    "src/core/pointer_engine.cpp|3de037052acd11b621609f73690e0e72dc226a2e45b8ba0b5366a1ec6d7fc46d"
    "src/core/pointer_engine.hpp|164f4fb90262ed8050bc69ce29e30aafb249974ab282bf71b3f345f54f113217"
    "tests/engine/state_baseline.hpp|f3bec13c3469847100d94197ed365fd9a8a932ba8066a9433aa65625c28a6b8f")
foreach(entry IN LISTS frozen_files)
  string(REPLACE "|" ";" pair "${entry}")
  list(GET pair 0 path)
  list(GET pair 1 expected)
  file(SHA256 "${PW_SOURCE_DIR}/${path}" actual)
  if(NOT actual STREQUAL expected)
    message(FATAL_ERROR "Frozen engine/baseline changed: ${path}. Do not regenerate the expected digest.")
  endif()
endforeach()
