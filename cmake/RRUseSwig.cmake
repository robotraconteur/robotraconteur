if(${CMAKE_VERSION} VERSION_GREATER "3.13.0" OR ${CMAKE_VERSION} VERSION_EQUAL "3.13.0")
    cmake_policy(SET CMP0078 NEW)
endif()

if(${CMAKE_VERSION} VERSION_GREATER "3.14.0" OR ${CMAKE_VERSION} VERSION_EQUAL "3.14.0")
    cmake_policy(SET CMP0086 NEW)
endif()

if(${CMAKE_VERSION} VERSION_GREATER "3.21.0" OR ${CMAKE_VERSION} VERSION_EQUAL "3.21.0")
    cmake_policy(SET CMP0122 NEW)
endif()

include(UseSWIG)

if(${CMAKE_VERSION} VERSION_GREATER "3.8.0" OR ${CMAKE_VERSION} VERSION_EQUAL "3.8.0")
    macro(RR_SWIG_ADD_MODULE name language)
        swig_add_library(
            ${name}
            LANGUAGE ${language}
            TYPE MODULE
            SOURCES ${ARGN})
    endmacro()
else()

    macro(RR_SWIG_ADD_MODULE name language)
        swig_add_module(${name} ${language} ${ARGN})
    endmacro()
endif()

# ManagedTransport is compiled into core unless disabled. Keep the wrappers consistent with core.
if(DEFINED RobotRaconteur_USE_MANAGED_TRANSPORT AND NOT RobotRaconteur_USE_MANAGED_TRANSPORT)
    list(APPEND CMAKE_SWIG_FLAGS "-DROBOTRACONTEUR_NO_MANAGED_TRANSPORT")
endif()
