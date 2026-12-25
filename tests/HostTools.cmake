# The official test programs of both SDKs, run against the finished plug-in.
set(plugin_path $<TARGET_PROPERTY:MusicGeneratorBridge,SMTG_PLUGIN_PACKAGE_PATH>)

add_custom_target(validator_tool ALL DEPENDS validator)
add_test(NAME vst3_validator COMMAND validator ${plugin_path})

# The SDK's own build of ARATestHost needs Xcode and links plug-ins into the user's folder, so build only the host.
set(ara_examples ${CMAKE_SOURCE_DIR}/external/ARA_SDK/ARA_Examples)
file(GLOB ara_host_sources ${ara_examples}/TestHost/*.cpp ${ara_examples}/TestHost/ARAHostInterfaces/*.cpp)
list(FILTER ara_host_sources EXCLUDE REGEX "/main\\.cpp$")
add_library(ara_test_host STATIC
    ${ara_host_sources}
    ${ara_examples}/3rdParty/ICST_AudioFile/AudioFile.cpp
    ${ara_examples}/3rdParty/cpp-base64/base64.cpp
    ${ara_examples}/3rdParty/pugixml/src/pugixml.cpp
    ${ara_examples}/ExamplesCommon/Archives/Archives.cpp
    ${ara_examples}/ExamplesCommon/AudioFiles/AudioFiles.cpp
    ${ara_examples}/ExamplesCommon/PlugInHosting/VST3Loader.cpp
    ${ara_examples}/ExamplesCommon/SignalProcessing/PulsedSineSignal.c
    ${CMAKE_SOURCE_DIR}/external/ARA_SDK/ARA_Library/Debug/ARADebug.c
)
target_include_directories(ara_test_host SYSTEM PUBLIC
    ${ara_examples} ${ara_examples}/TestHost ${CMAKE_SOURCE_DIR}/external/vst3sdk)
target_compile_definitions(ara_test_host PUBLIC
    ARA_ENABLE_VST3=1
    ARA_ENABLE_CLAP=0
    ARA_VALIDATE_API_CALLS=1
    ARA_ENABLE_INTERNAL_ASSERTS=1
    ARA_ENABLE_DEBUG_OUTPUT=1
    ARA_MAJOR_VERSION=${ARA_MAJOR_VERSION}
    ARA_MINOR_VERSION=${ARA_MINOR_VERSION}
    ARA_PATCH_VERSION=${ARA_PATCH_VERSION}
    ARA_BUILD_VERSION=${ARA_BUILD_VERSION}
)
target_compile_options(ara_test_host PRIVATE $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-w>)
target_link_libraries(ara_test_host PUBLIC ARA_Host_Library)
if(APPLE)
    target_sources(ara_test_host PRIVATE ${ara_examples}/ExamplesCommon/PlugInHosting/AudioUnitLoader.m)
    target_link_libraries(ara_test_host PUBLIC "-framework CoreServices" "-framework AVFoundation"
        "-framework AudioUnit" "-framework AudioToolbox" "-framework ApplicationServices")
endif()

add_executable(ARATestHost ${ara_examples}/TestHost/main.cpp)
target_link_libraries(ARATestHost PRIVATE ara_test_host)
add_test(NAME ara_test_host COMMAND ARATestHost -vst3 ${plugin_path})
# The host logs to the system log, unless this variable sends it to the terminal.
set_tests_properties(ara_test_host PROPERTIES ENVIRONMENT "OS_ACTIVITY_DT_MODE=YES")

add_executable(ara_tests main.cpp ara_test.cpp ara_fixture.cpp desktop_stub.cpp)
target_link_libraries(ara_tests PRIVATE test_support ara_test_host bridge_ara)
add_test(NAME ara COMMAND ara_tests)

add_executable(panel_tests panel_test.cpp ara_fixture.cpp desktop_stub.cpp)
target_link_libraries(panel_tests PRIVATE test_support ara_test_host bridge_ara)
add_test(NAME panel COMMAND panel_tests ${CMAKE_BINARY_DIR}/panel-images)

if(APPLE)
    set(hosting ${public_sdk_SOURCE_DIR}/source/vst/hosting)
    add_executable(plugin_tests plugin_test.mm ${hosting}/module_mac.mm
        ${public_sdk_SOURCE_DIR}/source/common/memorystream.cpp)
    target_compile_options(plugin_tests PRIVATE -fobjc-arc)
    target_link_libraries(plugin_tests PRIVATE test_support sdk_hosting "-framework AppKit")
    add_dependencies(plugin_tests MusicGeneratorBridge)
    add_test(NAME plugin COMMAND plugin_tests ${plugin_path})
endif()
