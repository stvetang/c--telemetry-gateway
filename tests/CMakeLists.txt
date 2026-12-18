add_executable(core_tests test_version.cpp test_crc16.cpp test_frame.cpp test_parser.cpp test_ring_buffer.cpp test_text_convert.cpp test_replay_source.cpp)
target_link_libraries(core_tests PRIVATE gateway_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(core_tests)
