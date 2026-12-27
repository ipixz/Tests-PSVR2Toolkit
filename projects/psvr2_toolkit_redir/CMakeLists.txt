# Required for the DLL (version.dll) hijack.
enable_language(ASM_MASM)

add_library(psvr2_toolkit_redir SHARED
  dllmain.c
  version.asm
  version.def
)
set_target_properties(psvr2_toolkit_redir PROPERTIES OUTPUT_NAME version)

# Keep this away from our own executables. SDL imports version.dll, so psvr2_toolkit_app would load this one and get terminated.
get_property(IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if (IS_MULTI_CONFIG)
  set(REDIR_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/$<CONFIG>/official-app-blocker")
else()
  set(REDIR_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/official-app-blocker")
endif()
set_target_properties(psvr2_toolkit_redir PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${REDIR_OUTPUT_DIRECTORY}")
