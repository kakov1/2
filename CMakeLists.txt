cmake_minimum_required(VERSION 3.14)
project(monitor)

set(CMAKE_CXX_STANDARD 17)

include(FetchContent)

FetchContent_Declare(
    httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.15.3
)
FetchContent_MakeAvailable(httplib)

FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(json)

find_library(PROCPS_LIB procps REQUIRED)

add_executable(backend src/main.cpp src/monitor.cpp)

target_include_directories(backend PRIVATE inc/)

target_link_libraries(backend PRIVATE
    httplib::httplib
    nlohmann_json::nlohmann_json
    ${PROCPS_LIB}
)

find_program(NPM_EXECUTABLE NAMES npm REQUIRED)

if(NPM_EXECUTABLE)
    message(STATUS "Found npm: ${NPM_EXECUTABLE}. Configuring frontend build...")

    add_custom_command(
        OUTPUT ${CMAKE_SOURCE_DIR}/frontend/dist/index.html
        COMMAND ${NPM_EXECUTABLE} install
        COMMAND ${NPM_EXECUTABLE} run build
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/frontend
        COMMENT "Building Vue 3 frontend with Vite..."
    )

    add_custom_target(build_frontend ALL
        DEPENDS ${CMAKE_SOURCE_DIR}/frontend/dist/index.html
    )

    add_dependencies(backend build_frontend)

    add_custom_command(
        TARGET backend POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/frontend/dist
        $<TARGET_FILE_DIR:backend>/public
        COMMENT "Copying frontend static files to ./public directory..."
    )
endif()
