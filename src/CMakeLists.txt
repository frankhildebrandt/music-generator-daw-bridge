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
