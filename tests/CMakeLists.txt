add_library(test_support STATIC fake_app.cpp)
target_include_directories(test_support PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(test_support PUBLIC header_only)

add_executable(core_tests audio_test.cpp connection_test.cpp session_test.cpp song_request_test.cpp main.cpp)
target_link_libraries(core_tests PRIVATE test_support bridge_core)
add_test(NAME core COMMAND core_tests)

include(HostTools.cmake)
