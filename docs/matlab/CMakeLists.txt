if(BUILD_DOCUMENTATION)
    find_program(SPHINX_EXECUTABLE NAMES sphinx-build)

    if(NOT SPHINX_EXECUTABLE)
        message(WARNING "Sphinx is required to build MATLAB documentation")
    else()
        file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/docs/matlab)

        add_custom_target(
            RobotRaconteurMatlab_doc
            COMMAND ${SPHINX_EXECUTABLE} -c ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/source
                    ${CMAKE_BINARY_DIR}/docs/matlab
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
            COMMENT "Generating MATLAB documentation with Sphinx"
            VERBATIM)
    endif()
endif()
