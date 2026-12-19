# Portable tools of fixed versions, downloaded once into .tools in the project root.
# Nothing has to be installed by hand and the build gives the same result on every computer.

set(TOOLS_DIR ${CMAKE_CURRENT_LIST_DIR}/../.tools)
get_filename_component(TOOLS_DIR ${TOOLS_DIR} ABSOLUTE)

cmake_host_system_information(RESULT TOOLS_HOST_CPU QUERY OS_PLATFORM)
if(TOOLS_HOST_CPU MATCHES "^(arm64|ARM64|aarch64)$")
    set(TOOLS_CPU arm64)
else()
    set(TOOLS_CPU x64)
endif()

if(CMAKE_HOST_WIN32)
    set(TOOLS_PLATFORM win32-x64) # runs on ARM64 as well
    set(TOOLS_ARCHIVE zip)
elseif(CMAKE_HOST_APPLE)
    set(TOOLS_PLATFORM darwin-${TOOLS_CPU})
    set(TOOLS_ARCHIVE tar.gz)
else()
    set(TOOLS_PLATFORM linux-${TOOLS_CPU})
    set(TOOLS_ARCHIVE tar.gz)
endif()

# GCC does not open files with paths over 260 characters on Windows, its own headers need about 140 of them
string(LENGTH "${TOOLS_DIR}" TOOLS_DIR_LENGTH)
if(CMAKE_HOST_WIN32 AND TOOLS_DIR_LENGTH GREATER 115)
    message(FATAL_ERROR "The path to the project is too long, move it closer to the disk root, e.g. to C:/Projects")
endif()

# fetch_tool(<folder> <name> <version> <platform> <sha256> [<platform> <sha256>]...)
# Unpacks the xPack release of the tool into ${TOOLS_DIR}/<folder>
function(fetch_tool DESTINATION NAME VERSION)
    set(STAMP ${TOOLS_DIR}/${DESTINATION}/.version)
    set(INSTALLED "")

    # CLion may load several profiles at once
    file(MAKE_DIRECTORY ${TOOLS_DIR})
    file(LOCK ${TOOLS_DIR}/lock GUARD FUNCTION TIMEOUT 3600)

    if(EXISTS ${STAMP})
        file(READ ${STAMP} INSTALLED)
    endif()
    if(INSTALLED STREQUAL VERSION)
        return()
    endif()

    cmake_parse_arguments(PARSE_ARGV 3 HASH "" "win32-x64;linux-x64;linux-arm64;darwin-x64;darwin-arm64" "")
    set(FOLDER xpack-${NAME}-${VERSION})
    set(FILE ${FOLDER}-${TOOLS_PLATFORM}.${TOOLS_ARCHIVE})
    set(URL https://github.com/xpack-dev-tools/${NAME}-xpack/releases/download/v${VERSION}/${FILE})

    message(STATUS "Downloading ${NAME} ${VERSION} (only once): ${URL}")
    file(DOWNLOAD ${URL} ${TOOLS_DIR}/${FILE} SHOW_PROGRESS STATUS RESULT TLS_VERIFY ON)
    list(GET RESULT 0 CODE)
    if(NOT CODE EQUAL 0)
        file(REMOVE ${TOOLS_DIR}/${FILE})
        message(FATAL_ERROR "Cannot download ${URL}: ${RESULT}")
    endif()
    file(SHA256 ${TOOLS_DIR}/${FILE} ACTUAL)
    if(NOT ACTUAL STREQUAL "${HASH_${TOOLS_PLATFORM}}")
        file(REMOVE ${TOOLS_DIR}/${FILE})
        message(FATAL_ERROR "Checksum of ${FILE} does not match, download it again")
    endif()

    message(STATUS "Unpacking ${FILE}")
    file(REMOVE_RECURSE ${TOOLS_DIR}/${DESTINATION} ${TOOLS_DIR}/${FOLDER})
    file(ARCHIVE_EXTRACT INPUT ${TOOLS_DIR}/${FILE} DESTINATION ${TOOLS_DIR})
    file(RENAME ${TOOLS_DIR}/${FOLDER} ${TOOLS_DIR}/${DESTINATION})
    file(REMOVE ${TOOLS_DIR}/${FILE})
    file(WRITE ${STAMP} ${VERSION})
endfunction()
