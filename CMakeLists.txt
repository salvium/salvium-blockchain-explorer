cmake_minimum_required(VERSION 3.10)

if(UNIX AND NOT APPLE)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-z,noexecstack")
endif()

set(PROJECT_NAME
        xmrblocks)


project(${PROJECT_NAME})

set(CMAKE_CXX_STANDARD 17)

if (WIN32)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wa,-mbig-obj -O3")
endif()

set(MONERO_DIR $ENV{MONERO_DIR})
if (NOT MONERO_DIR)
    message(FATAL_ERROR "MONERO_DIR must point to the Salvium source tree")
endif()

set(MONERO_SOURCE_DIR ${MONERO_DIR})

if (DEFINED ENV{MONERO_BUILD_DIR} AND NOT "$ENV{MONERO_BUILD_DIR}" STREQUAL "")
    set(MONERO_BUILD_DIR $ENV{MONERO_BUILD_DIR})
elseif (EXISTS ${MONERO_SOURCE_DIR}/build/x86_64-linux-gnu/release)
    set(MONERO_BUILD_DIR ${MONERO_SOURCE_DIR}/build/x86_64-linux-gnu/release)
elseif (EXISTS ${MONERO_SOURCE_DIR}/build/release)
    set(MONERO_BUILD_DIR ${MONERO_SOURCE_DIR}/build/release)
elseif (EXISTS ${MONERO_SOURCE_DIR}/build/Linux/master/release)
    set(MONERO_BUILD_DIR ${MONERO_SOURCE_DIR}/build/Linux/master/release)
else()
    message(FATAL_ERROR "Salvium libraries were not found under ${MONERO_SOURCE_DIR}/build")
endif()

set(MONERO_BUILD_DIR ${MONERO_BUILD_DIR} CACHE PATH "Path to the Salvium build directory")

message(STATUS MONERO_DIR ": ${MONERO_DIR}")

message(STATUS MONERO_SOURCE_DIR ": ${MONERO_SOURCE_DIR}")
message(STATUS MONERO_BUILD_DIR ": ${MONERO_BUILD_DIR}")

if (NOT EXISTS ${MONERO_BUILD_DIR})   
  message(FATAL_ERROR "Monero libraries not found in: ${MONERO_BUILD_DIR}")
endif()

set(MY_CMAKE_DIR "${CMAKE_CURRENT_LIST_DIR}/cmake"
        CACHE PATH "The path to the cmake directory of the current project")

list(APPEND CMAKE_MODULE_PATH "${MY_CMAKE_DIR}")

set(CMAKE_LIBRARY_PATH ${CMAKE_LIBRARY_PATH} "${MONERO_BUILD_DIR}"
        CACHE PATH "Add Monero directory for library searching")
include(MyUtils)

find_package(Monero)

# Find Boost headers first so header-only Boost.System releases do not require
# a library package that no longer exists. Older releases still need it.
find_package(Boost REQUIRED)
set(EXPLORER_BOOST_COMPONENTS
        filesystem
        thread
        date_time
        chrono
        regex
        serialization
        program_options)
if (Boost_VERSION_STRING VERSION_LESS "1.69.0")
    list(APPEND EXPLORER_BOOST_COMPONENTS system)
endif()
find_package(Boost COMPONENTS ${EXPLORER_BOOST_COMPONENTS} REQUIRED)
if (Boost_INCLUDE_DIR)
    set(Boost_INCLUDE_DIRS "${Boost_INCLUDE_DIR}")
endif()

# Salvium carries a std::variant serialization shim for older Boost releases.
# New Boost releases provide the same implementation in variant.hpp; suppress
# the shim only when that installed header actually contains std::variant.
foreach(BOOST_INCLUDE_DIR ${Boost_INCLUDE_DIRS})
    set(BOOST_VARIANT_HEADER "${BOOST_INCLUDE_DIR}/boost/serialization/variant.hpp")
    if (EXISTS "${BOOST_VARIANT_HEADER}")
        file(READ "${BOOST_VARIANT_HEADER}" BOOST_VARIANT_HEADER_CONTENTS)
        string(FIND "${BOOST_VARIANT_HEADER_CONTENTS}" "std::variant<" BOOST_HAS_STD_VARIANT)
        if (NOT BOOST_HAS_STD_VARIANT EQUAL -1)
            add_definitions(-DBOOST_SERIALIZATION_STD_VARIANT_HPP)
        endif()
        break()
    endif()
endforeach()

#info https://github.com/arsenm/sanitizers-cmake
find_package(Sanitizers)

if(APPLE)
    include_directories(/usr/local/opt/openssl@1.1/include)
    link_directories(/usr/local/opt/openssl@1.1/lib)
    link_directories(/usr/local/lib)
endif()

MESSAGE(STATUS "Looking for libunbound") # FindUnbound.cmake from monero repo

FIND_PATH(UNBOUND_INCLUDE_DIR
  NAMES unbound.h
  PATH_SUFFIXES include/ include/unbound/
  PATHS "${PROJECT_SOURCE_DIR}"
  ${UNBOUND_ROOT}
  $ENV{UNBOUND_ROOT}
  /usr/local/
  /usr/
)

find_library (UNBOUND_LIBRARY unbound)
if (WIN32 OR (${UNBOUND_LIBRARY} STREQUAL "UNBOUND_LIBRARY-NOTFOUND"))
    add_library(unbound STATIC IMPORTED)
    set_property(TARGET unbound PROPERTY IMPORTED_LOCATION ${MONERO_BUILD_DIR}/external/unbound/libunbound.a)
endif()

if("${Xmr_WALLET-CRYPTO_LIBRARIES}" STREQUAL "Xmr_WALLET-CRYPTO_LIBRARY-NOTFOUND")
  set(WALLET_CRYPTO "")
else()
  set(WALLET_CRYPTO ${Xmr_WALLET-CRYPTO_LIBRARIES})
endif()

# include boost headers
include_directories(${Boost_INCLUDE_DIRS})

# include monero
include_directories(${MONERO_SOURCE_DIR}/build)

include_directories("ext/mstch/include")
include_directories("ext/mstch/include/src")
include_directories("ext/crow")

# add ext/ subfolder
add_subdirectory(ext/)

# add src/ subfolder
add_subdirectory(src/)


set(SOURCE_FILES
        main.cpp)

#ADD_CUSTOM_TARGET(driver DEPENDS src/templates/index.html)

add_executable(${PROJECT_NAME}
        ${SOURCE_FILES})

add_sanitizers(${PROJECT_NAME})

create_git_version()

configure_files(${CMAKE_CURRENT_SOURCE_DIR}/src/templates ${CMAKE_CURRENT_BINARY_DIR}/templates)
configure_files(${CMAKE_CURRENT_SOURCE_DIR}/src/templates/css ${CMAKE_CURRENT_BINARY_DIR}/templates/css)
configure_files(${CMAKE_CURRENT_SOURCE_DIR}/src/templates/partials ${CMAKE_CURRENT_BINARY_DIR}/templates/partials)
configure_files(${CMAKE_CURRENT_SOURCE_DIR}/src/templates/js ${CMAKE_CURRENT_BINARY_DIR}/templates/js)

set(LIBRARIES
        myxrm
        myext
        mstch
        wallet
        cryptonote_core
        carrot_core
        carrot_impl
        cryptonote_basic
        cryptonote_protocol
        cryptonote_format_utils_basic
        blockchain_db
        device
        ${WALLET_CRYPTO} 
        multisig
        daemonizer
        blocks
        lmdb
        ringct
        ringct_basic
        oracle
        common
        mnemonics
        easylogging
        checkpoints
        cncrypto        
        miniupnpc
        version
        epee
        hardforks
        randomx
        mx25519
        sodium
        ${Boost_LIBRARIES}
        pthread
        unbound
        crypto
        ssl)

if(APPLE)
    set(LIBRARIES ${LIBRARIES} "-framework IOKit -framework Foundation")
else()
    set(LIBRARIES ${LIBRARIES} atomic)
endif()

find_library(UNWIND_LIBRARY unwind)
if (${UNWIND_LIBRARY} STREQUAL "UNWIND_LIBRARY-NOTFOUND")
  message (STATUS "unwind library not found")
  set (UNWIND_LIBRARY "")
else ()
  message (STATUS "Found unwind library: ${UNWIND_LIBRARY}")
endif ()

if (NOT ${CMAKE_SYSTEM_NAME} MATCHES "Darwin" AND NOT WIN32)
    set(LIBRARIES ${LIBRARIES} ${UNWIND_LIBRARY})
endif()

if (WIN32)
    set(LIBRARIES ${LIBRARIES}
            wsock32
            ntdll
            ws2_32
            Iphlpapi
            )
else()
    set(LIBRARIES ${LIBRARIES} dl)
endif()

find_package(HIDAPI)
set(LIBRARIES ${LIBRARIES} ${HIDAPI_LIBRARIES})

target_link_libraries(${PROJECT_NAME} ${LIBRARIES})

option(BUILD_SECURITY_TESTS "Build explorer security regression tests" OFF)
if (BUILD_SECURITY_TESTS)
    enable_testing()
    add_executable(public_render_policy_test tests/public_render_policy.cpp)
    target_include_directories(public_render_policy_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_options(public_render_policy_test PRIVATE -UNDEBUG)
    add_test(NAME public_render_policy_test COMMAND public_render_policy_test)
    add_executable(request_body_limit_test tests/request_body_limit.cpp)
    target_include_directories(request_body_limit_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(request_body_limit_test
        ${Boost_SYSTEM_LIBRARY}
        pthread
        crypto
        ssl)
    target_compile_options(request_body_limit_test PRIVATE -UNDEBUG)
    add_test(NAME request_body_limit_test COMMAND request_body_limit_test)
endif()
