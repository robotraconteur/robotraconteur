include(${CMAKE_CURRENT_LIST_DIR}/cmake/macros.cmake)

if(NOT ROBOTRACONTEUR_GENERATE_THUNK)
    include(${CMAKE_SOURCE_DIR}/RobotRaconteurGen/cmake/RobotRaconteurGenerateThunk.cmake)
endif()

robotraconteur_generate_thunk(
    RR_THUNK_SRCS
    RR_THUNK_HDRS
    com.robotraconteur.testing.TestService1.robdef
    com.robotraconteur.testing.TestService2.robdef
    com.robotraconteur.testing.TestService3.robdef
    com.robotraconteur.testing.TestService4.robdef
    com.robotraconteur.testing.TestService5.robdef
    MASTER_HEADER
    INCLUDE_DIRS
    ${ROBOTRACONTEUR_TEST_ROBDEF_DIR})

rr_test_embed_binary(
    INPUT
    "${ROBOTRACONTEUR_TEST_VECTORS_BIN}"
    OUTPUT
    "${CMAKE_CURRENT_BINARY_DIR}/test_vectors_data.cpp"
    NAMESPACE
    RobotRaconteurTest
    NAME
    test_vectors_data)

rr_service_test_add_lib(
    service_lib
    SRC
    ServiceTest.cpp
    ServiceTestClient.cpp
    ServiceTest2.cpp
    ServiceTestClient2.cpp
    ServiceTest3.cpp
    ServiceTestClient3.cpp
    CompareArray.cpp
    service_test_utils.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/test_vectors_data.cpp"
    ${RR_THUNK_SRCS})

rr_service_test_add_test(service SRC service_test.cpp ${RR_THUNK_SRCS})

if(NOT (WIN32 AND BUILD_SHARED_LIBS))
    rr_service_test_add_test(single_thread_service SRC single_thread_test.cpp ${RR_THUNK_SRCS})
endif()

rr_service_test_add_test(service2 SRC service_test2.cpp ${RR_THUNK_SRCS})

rr_service_test_add_test(service3 SRC service_test3.cpp ${RR_THUNK_SRCS})

rr_service_test_add_test(json_codec_interop SRC json_codec_interop_test.cpp)
target_compile_definitions(robotraconteur_test_json_codec_interop
                           PRIVATE ROBOTRACONTEUR_TEST_JSON_OUT_DIR="${CMAKE_BINARY_DIR}/test/json_out")

rr_service_test_add_test(special_request_single_entry SRC special_request_single_entry_test.cpp)

rr_service_test_add_test(node_setup_connect_during_setup SRC node_setup_connect_during_setup_test.cpp)

rr_service_test_add_test(transport_not_registered_connect SRC transport_not_registered_connect_test.cpp)

rr_service_test_add_test(released_skel_async_reply SRC released_skel_async_reply_test.cpp)

rr_service_test_add_test(services_lock_callback SRC services_lock_callback_test.cpp)

rr_service_test_add_test(subscription_retry_after_giveup SRC subscription_retry_after_giveup_test.cpp)

rr_service_test_add_test(client_logout_user SRC client_logout_user_test.cpp)

rr_service_test_add_test(server_endpoint_remote_node SRC server_endpoint_remote_node_test.cpp)

rr_service_test_add_test(subscription_manager_duplicate SRC subscription_manager_duplicate_test.cpp)

rr_service_test_add_test(skel_init_error SRC skel_init_error_test.cpp)

rr_service_test_add_test(rrnamedarray_iterators SRC rrnamedarray_iterators_test.cpp)

rr_service_test_add_test(objectlock_skel_order SRC objectlock_skel_order_test.cpp)

rr_service_test_add_test(endpoint_user_race SRC endpoint_user_race_test.cpp)

rr_service_test_add_test(monitor_exit_lock SRC monitor_exit_lock_test.cpp)
rr_service_test_add_test(node_setup_require_tls_window SRC node_setup_require_tls_window_test.cpp)
rr_service_test_add_test(node_setup_failure_shutdown SRC node_setup_failure_shutdown_test.cpp)

rr_service_test_add_test(monitor_exit_spin SRC monitor_exit_spin_test.cpp)

rr_service_test_add_test(event_during_client_connect SRC event_during_client_connect_test.cpp)

rr_service_test_add_test(object_type_name_once SRC object_type_name_once_test.cpp)

rr_service_test_add_test(pipe_closed_callback_shutdown SRC pipe_closed_callback_shutdown_test.cpp)

# The behavior of SO_REUSEADDR depends on the platform
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    rr_service_test_add_test(tcp_server_restart SRC tcp_server_restart_test.cpp)
endif()

rr_service_test_add_exe(server SRC test_server.cpp service_test_utils.cpp)

rr_service_test_add_exe(findservicebytype SRC findservicebytype.cpp)

rr_service_test_add_exe(findnodebyname SRC findnodebyname.cpp)

rr_service_test_add_exe(findnodebyid SRC findnodebyid.cpp)

rr_service_test_add_exe(stresstestclient SRC stresstestclient.cpp)

rr_service_test_add_exe(latencytestclient SRC latencytestclient.cpp)

rr_service_test_add_exe(peeridentity SRC peeridentity.cpp)

rr_service_test_add_exe(idleclient SRC idleclient.cpp)

rr_service_test_add_exe(subscribertest SRC subscribertest.cpp)

rr_service_test_add_exe(subscriberfiltertest SRC subscriberfiltertest.cpp)

rr_service_test_add_exe(serviceinfo2subscribertest SRC serviceinfo2subscribertest.cpp)

rr_service_test_add_exe(subscriberurltest SRC subscriberurltest.cpp)

if(NOT ROBOTRACONTEUR_TESTING_DISABLE_DISCOVERY_LOOPBACK)
    rr_service_test_add_test(discovery_loopback SRC discovery_loopback.cpp)
endif()

rr_service_test_add_test(intra_loopback SRC intra_loopback.cpp)

rr_service_test_add_test(websocket_loopback SRC websocket_loopback.cpp)

rr_service_test_add_exe(
    certauthserver
    SRC
    certauthserver.cpp
    ServiceTest.cpp
    ServiceTest2.cpp
    ServiceTest3.cpp
    CompareArray.cpp
    service_test_utils.cpp)

rr_service_test_add_exe(certauthclient SRC certauthclient.cpp)

rr_service_test_add_lib(
    server_lib
    SERVICELIB
    TYPE
    SHARED
    DEFINE
    ROBOTRACONTEUR_TEST_SERVER_LIB_EXPORTS
    SRC
    test_server_lib.cpp
    service_test_utils.cpp)

# The managed transport test and its test broker need C++11
get_target_property(RR_MANAGED_TEST_CORE_DEFS RobotRaconteurCore INTERFACE_COMPILE_DEFINITIONS)
string(FIND "${RR_MANAGED_TEST_CORE_DEFS}" "ROBOTRACONTEUR_NO_CXX11" RR_MANAGED_TEST_NO_CXX11)
if(NOT WIN32
   AND NOT EMSCRIPTEN
   AND RobotRaconteur_USE_MANAGED_TRANSPORT
   AND RR_MANAGED_TEST_NO_CXX11 EQUAL -1)
    rr_service_test_add_test(managed_transport SRC managed_transport_test.cpp)
endif()
