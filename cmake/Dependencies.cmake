# The SDKs would otherwise link every build into the plug-in folder of the user.
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
set(SMTG_RUN_VST_VALIDATOR OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_AUV2_BUILDS OFF CACHE BOOL "" FORCE)
set(SMTG_BUILD_UNIVERSAL_BINARY OFF CACHE BOOL "" FORCE)

# Used by the SDK's functions to add the module entry point.
set(public_sdk_SOURCE_DIR ${CMAKE_SOURCE_DIR}/external/vst3sdk/public.sdk)

add_subdirectory(external/vst3sdk EXCLUDE_FROM_ALL SYSTEM)
add_subdirectory(external/ARA_SDK/ARA_Library EXCLUDE_FROM_ALL SYSTEM)

add_library(header_only INTERFACE)
target_include_directories(header_only SYSTEM INTERFACE
    ${CMAKE_SOURCE_DIR}/external/cpp-httplib
    ${CMAKE_SOURCE_DIR}/external/json/include
)
