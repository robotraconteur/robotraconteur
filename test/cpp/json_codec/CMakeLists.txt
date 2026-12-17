rr_test_add_executable(
    robotraconteur_json_codec_test
    SRC
    json_codec_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../message_serialization/src/message_test_util.cpp
    INCLUDE
    ${CMAKE_CURRENT_SOURCE_DIR}/../message_serialization/include
    ${CMAKE_SOURCE_DIR}/RobotRaconteurCore/src
    DEPS
    robotraconteur_test_lfsr
    RobotRaconteurCore
    robotraconteur_test_cpp_common
    GTest::Main)

target_compile_definitions(
    robotraconteur_json_codec_test PUBLIC ROBOTRACONTEUR_TEST_ROBDEF_DIR="${ROBOTRACONTEUR_TEST_ROBDEF_DIR}"
                                          ROBOTRACONTEUR_TEST_JSON_OUT_DIR="${CMAKE_BINARY_DIR}/test/json_out")
