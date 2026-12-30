if(NOT RR_NET_BUILD_NATIVE_ONLY)

    set(RR_NET_FRAMEWORK_VERSION "v4.5.2" CACHE STRING ".NET Framework version for library")

    include(${CMAKE_SOURCE_DIR}/RobotRaconteurGen/cmake/RobotRaconteurGenerateThunk.cmake)

    if(NOT RobotRaconteur_GEN)
        set(RobotRaconteur_GEN RobotRaconteurGen)
    endif()

    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/test")

    robotraconteur_generate_thunk(
        RR_THUNK_SRCS
        com.robotraconteur.testing.TestService1.robdef
        com.robotraconteur.testing.TestService2.robdef
        com.robotraconteur.testing.TestService3.robdef
        com.robotraconteur.testing.TestService4.robdef
        com.robotraconteur.testing.TestService5.robdef
        LANG
        csharp
        INCLUDE_DIRS
        "${CMAKE_SOURCE_DIR}/test/robdef"
        OUTDIR
        "${CMAKE_CURRENT_BINARY_DIR}/test")

    add_custom_target(RobotRaconteurNETTest_gen DEPENDS ${RR_THUNK_SRCS})
    # add_dependencies(RobotRaconteurNETNative RobotRaconteurNETTest_gen)

    if(WIN32)
        add_custom_target(
            RobotRaconteurNETTest ALL
            msbuild $<$<CONFIG:debug>:/p:Configuration=Debug>$<$<CONFIG:release>:/p:Configuration=Release> /t:rebuild
            RobotRaconteurNETTest.csproj WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
    else()
        find_program(XBUILD_EXECUTABLE NAMES xbuild msbuild)
        add_custom_target(
            RobotRaconteurNETTest ALL
            "${XBUILD_EXECUTABLE}"
            $<$<CONFIG:debug>:/p:Configuration=Debug>$<$<CONFIG:release>:/p:Configuration=Release>
            RobotRaconteurNETTest.csproj
            WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
    endif()
    add_dependencies(RobotRaconteurNETTest RobotRaconteurNET RobotRaconteurNETTest_gen)

    if(WIN32)
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(RR_PREFER_32BIT "<Prefer32Bit>false</Prefer32Bit>")
        else()
            set(RR_PREFER_32BIT "<Prefer32Bit>true</Prefer32Bit>")
        endif()
    endif()

    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/RobotRaconteurNETTest/RobotRaconteurNETTest.csproj.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/RobotRaconteurNETTest.csproj" @ONLY)

    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/netstandard/RobotRaconteurNETTest.csproj.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/netstandard/Test/RobotRaconteurNETTest.csproj" @ONLY)

    if(WIN32)
        set(RR_NET_TEST_CMD "\"${CMAKE_COMMAND}\"")
        set(RR_NET_TEST_CMD_ARGS
            "-E env PATH=\"%PATH%\\\;${CMAKE_BINARY_DIR}/@OUT_DIR_NAME@/NET/Native\" ${CMAKE_BINARY_DIR}/test/@OUT_DIR_NAME@/NET/RobotRaconteurNETTest"
        )
    else()
        find_program(MONO_EXECUTABLE mono)
        set(RR_NET_TEST_CMD "\"${CMAKE_COMMAND}\"")
        set(RR_NET_TEST_CMD_ARGS
            "-E env LD_LIBRARY_PATH=$LD_LIBRARY_PATH:${CMAKE_BINARY_DIR}/@OUT_DIR_NAME@/NET/Native\ DYLD_LIBRARY_PATH=$DYLD_LIBRARY_PATH:${CMAKE_BINARY_DIR}/@OUT_DIR_NAME@/NET/Native\ ${MONO_EXECUTABLE} ${CMAKE_BINARY_DIR}/test/@OUT_DIR_NAME@/NET/RobotRaconteurNETTest.exe"
        )
    endif()
    rrconfiguretest(test_prog_net "${RR_NET_TEST_CMD}" "test_prog" NOCTEST ARGS "${RR_NET_TEST_CMD_ARGS}")
    rrconfiguretest(test_net_loopback "${RR_NET_TEST_CMD}" "test_prog" ARGS "${RR_NET_TEST_CMD_ARGS} loopback")
    rrconfiguretest(test_net_loopback2 "${RR_NET_TEST_CMD}" "test_prog" ARGS "${RR_NET_TEST_CMD_ARGS} loopback2")
    rrconfiguretest(test_net_loopback3 "${RR_NET_TEST_CMD}" "test_prog" ARGS "${RR_NET_TEST_CMD_ARGS} loopback3")
    rrconfiguretest(test_net_managed "${RR_NET_TEST_CMD}" "test_prog" ARGS "${RR_NET_TEST_CMD_ARGS} managed")
    rrconfiguretest(test_net_messageelement_scalar "${RR_NET_TEST_CMD}" "test_prog" ARGS
                    "${RR_NET_TEST_CMD_ARGS} messageelement_scalar")

    if(WIN32 AND (MSVC_VERSION GREATER 1900))
        add_custom_target(
            RobotRaconteurNETTest_standard ALL
            msbuild /verbosity:quiet /restore
            $<$<CONFIG:debug>:/p:Configuration=Debug>$<$<CONFIG:release>:/p:Configuration=Release> /t:rebuild
            RobotRaconteurNETTest.csproj
            WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/netstandard/Test")
        add_dependencies(RobotRaconteurNETTest_standard RobotRaconteurNET_standard RobotRaconteurNETTest_gen)

        set(RR_NET_STD_TEST_CMD "\"${CMAKE_COMMAND}\"")
        set(RR_NET_STD_TEST_CMD_ARGS
            "-E env PATH=\"%PATH%\\\;${CMAKE_BINARY_DIR}/@OUT_DIR_NAME@/NET/Native\" dotnet ${CMAKE_BINARY_DIR}/test/@OUT_DIR_NAME@/NET/RobotRaconteurNETTest"
        )
    endif()

endif()

rrconfiguretest(test_net_monitor_lock "${RR_NET_TEST_CMD}" "test_prog" ARGS "${RR_NET_TEST_CMD_ARGS} monitor_lock")

rrconfiguretest(test_net_subscription_release_client "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} subscription_release_client")

rrconfiguretest(test_net_subscription_async_default_client "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} subscription_async_default_client")

rrconfiguretest(test_net_exit_without_shutdown "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} exit_without_shutdown")

rrconfiguretest(test_net_subscription_disconnect_stub "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} subscription_disconnect_stub")

rrconfiguretest(test_net_subscription_connect_failed_throw "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} subscription_connect_failed_throw")

rrconfiguretest(test_net_subscription_manager_remove_no_close "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} subscription_manager_remove_no_close")

rrconfiguretest(test_net_async_connect_listener_stub "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} async_connect_listener_stub")

rrconfiguretest(test_net_servicefactory_servicedef_parse_error "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} servicefactory_servicedef_parse_error")

rrconfiguretest(test_net_subscription_manager_default_details "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} subscription_manager_default_details")

rrconfiguretest(test_net_varvalue_bool_complex "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} varvalue_bool_complex")

rrconfiguretest(test_net_version_equals "${RR_NET_TEST_CMD}" "test_prog" ARGS "${RR_NET_TEST_CMD_ARGS} version_equals")

rrconfiguretest(test_net_service_listener_event_type "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} service_listener_event_type")

rrconfiguretest(test_net_json "${RR_NET_TEST_CMD}" "test_prog" ARGS "${RR_NET_TEST_CMD_ARGS} json")

rrconfiguretest(test_net_custom_authenticator "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} custom_authenticator")

rrconfiguretest(test_net_nodesetup_preregistered "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} nodesetup_preregistered")

rrconfiguretest(test_net_service_listener_context "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} service_listener_context")

rrconfiguretest(test_net_director_return_copy "${RR_NET_TEST_CMD}" "test_prog" ARGS
                "${RR_NET_TEST_CMD_ARGS} director_return_copy")
