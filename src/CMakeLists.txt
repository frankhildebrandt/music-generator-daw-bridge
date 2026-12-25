find_package(Threads REQUIRED)

# Connection, song requests and audio. Knows neither the DAW nor any window.
add_library(bridge_core STATIC
    app/connection.cpp
    app/mcp_client.cpp
    app/music_generator.cpp
    app/session.cpp
    app/song_file.cpp
    app/song_request.cpp
    audio/playback_plan.cpp
    audio/sinc_interpolator.cpp
    audio/wav_file.cpp
    $<IF:$<BOOL:${WIN32}>,platform/private_file_win.cpp,platform/private_file_posix.cpp>
)
target_include_directories(bridge_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_BINARY_DIR}/generated)
target_link_libraries(bridge_core PUBLIC header_only Threads::Threads)
if(WIN32)
    target_link_libraries(bridge_core PUBLIC ws2_32)
endif()

add_library(bridge_panel STATIC
    panel/main_page.cpp
    panel/panel.cpp
    panel/plain_workspace.cpp
    panel/report_page.cpp
    panel/setup_page.cpp
    panel/take_row.cpp
    panel/text.cpp
    panel/text_field.cpp
    panel/theme.cpp
    panel/transport.cpp
    panel/widgets.cpp
    panel/workspace.cpp
)
target_include_directories(bridge_panel SYSTEM PUBLIC ${CMAKE_SOURCE_DIR}/external/vst3sdk/vstgui4)
# VSTGUI's classes change with its build options, but the library does not pass them on.
target_compile_definitions(bridge_panel PUBLIC $<TARGET_PROPERTY:vstgui,COMPILE_DEFINITIONS>)
target_link_libraries(bridge_panel PUBLIC bridge_core vstgui)

add_library(bridge_ara STATIC
    ara/ara_workspace.cpp
    ara/bridge_document.cpp
    ara/bridge_modification.cpp
    ara/bridge_renderer.cpp
    ara/bridge_source.cpp
    ara/loaded_take.cpp
    ara/music_reader.cpp
)
target_link_libraries(bridge_ara PUBLIC bridge_panel ARA_PlugIn_Library)

# Separate, so tests can put their own folders in place of the user's.
if(APPLE)
    add_library(bridge_platform STATIC platform/desktop_mac.mm platform/user_folders_mac.mm)
    target_compile_options(bridge_platform PRIVATE -fobjc-arc)
    target_link_libraries(bridge_platform PUBLIC bridge_core "-framework AppKit")
else()
    add_library(bridge_platform STATIC platform/desktop_win.cpp platform/user_folders_win.cpp)
    target_link_libraries(bridge_platform PUBLIC bridge_core shell32 ole32)
endif()

foreach(library bridge_core bridge_panel bridge_ara bridge_platform)
    target_compile_options(${library} PRIVATE $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra>)
endforeach()

set(vst3_sources ${public_sdk_SOURCE_DIR}/source/vst)
smtg_add_vst3plugin(MusicGeneratorBridge PACKAGE_NAME "Music Generator Bridge" SOURCES_LIST
    vst3/bridge_plugin.cpp
    vst3/factory.cpp
    vst3/plugin_editor.cpp
    vst3/transport_reader.cpp
    ${vst3_sources}/vstguieditor.cpp
    ${vst3_sources}/vstsinglecomponenteffect.cpp
)
target_link_libraries(MusicGeneratorBridge PRIVATE bridge_ara bridge_platform sdk)
if(APPLE)
    set_target_properties(MusicGeneratorBridge PROPERTIES
        BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/resources/Info.plist.in
        LINK_DEPENDS ${CMAKE_SOURCE_DIR}/resources/Info.plist.in)
    # Hide everything else, or Objective-C++ code of other plug-ins could be mixed up with ours.
    target_link_options(MusicGeneratorBridge PRIVATE
        "LINKER:-exported_symbols_list,${public_sdk_SOURCE_DIR}/source/main/macexport.exp" LINKER:-dead_strip)
    add_custom_command(TARGET MusicGeneratorBridge POST_BUILD
        COMMAND codesign --force --sign - $<TARGET_PROPERTY:MusicGeneratorBridge,SMTG_PLUGIN_PACKAGE_PATH>
        COMMENT "Signing the finished bundle for this computer")
endif()
