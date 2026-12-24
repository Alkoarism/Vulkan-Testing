cmake_minimum_required(VERSION 3.20.0)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
project(Triangulo1000linhas LANGUAGES C)
set(ROOTFOLDER_NAME VulkanTesting)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# --------------------------- Lista de diretorios ---------------------------
set(OUTDIR ${ROOTFOLDER_NAME}/bin)

# --------------------------- Lista de fontes ---------------------------
file(GLOB SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.c)
file(GLOB HEADERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.h)

# --------------------------- Lista de bibliotecas ---------------------------
find_package(Vulkan REQUIRED)

# Adequacao para compilacao em windows
find_package(glfw3 3.3 QUIET)
if(NOT glfw3_FOUND)
    include(FetchContent)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOOL "" FORCE)
    FetchContent_Declare(glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4)
    FetchContent_MakeAvailable(glfw)
endif()

# --------------------------- Adiciona executavel de saida ---------------------------
set(APP_NAME 1000_line_triangle)
add_executable(
    ${APP_NAME}
    ${SOURCES}
    ${HEADERS}
)

if(MSVC)
    # /RTC1 (a CMake Debug default) can't be combined with AddressSanitizer
    string(REPLACE "/RTC1" "" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    target_compile_options(
        ${APP_NAME} PRIVATE
        /W4 $<$<CONFIG:Debug>:/fsanitize=address>)
    target_link_options(
        ${APP_NAME} PRIVATE
        $<$<CONFIG:Debug>:/INCREMENTAL:NO>)
else()
    target_compile_options(
        ${APP_NAME} PRIVATE
        -Wall -Wextra
        $<$<CONFIG:Debug>:-fsanitize=address,undefined -fno-omit-frame-pointer>)
    target_link_options(
        ${APP_NAME} PRIVATE
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
endif()

# --------------------------- Linkagem de bibliotecas ---------------------------
target_link_libraries(
    ${APP_NAME} PRIVATE
    Vulkan::Vulkan
    glfw
)

install(TARGETS ${APP_NAME} DESTINATION ${OUTDIR})
