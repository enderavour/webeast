cmake_minimum_required(VERSION 3.10)

project(webeast CXX)

set(CMAKE_CXX_STANDARD 23)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

cmake_policy(SET CMP0167 NEW)

find_package(boost_regex CONFIG REQUIRED)
if (WIN32)
  find_package(boost_asio CONFIG REQUIRED)
endif()
find_package(Boost REQUIRED COMPONENTS url)
find_package(nlohmann_json CONFIG REQUIRED)
if (UNIX AND NOT APPLE)
    find_package(SQLite3 REQUIRED)
else()
    find_package(SQLite3 REQUIRED)
endif()

include(FetchContent)
fetchcontent_declare(jwt-cpp
    GIT_REPOSITORY https://github.com/Thalhammer/jwt-cpp.git
    GIT_TAG 08bcf77a687fb06e34138e9e9fa12a4ecbe12332
)
set(JWT_BUILD_EXAMPLES OFF CACHE BOOL "disable building examples" FORCE)
fetchcontent_makeavailable(jwt-cpp)

set(DOTENV_INCLUDE_DIR "${CMAKE_BINARY_DIR}/_deps/dotenv")

file(MAKE_DIRECTORY "${DOTENV_INCLUDE_DIR}")

if (NOT EXISTS "${DOTENV_INCLUDE_DIR}/dotenv.h")
	file(DOWNLOAD 
		"https://raw.githubusercontent.com/SermetPekin/dotenv/refs/heads/main/include/dotenv.h"
		"${DOTENV_INCLUDE_DIR}/dotenv.h"
		STATUS DOWNLOAD_STATUS
		TLS_VERIFY ON
	)

	list(GET DOWNLOAD_STATUS 0 DOWNLOAD_STATUS_CODE)

	if(NOT DOWNLOAD_STATUS_CODE EQUAL 0)
		message(FATAL_ERROR "Failed to download dotenv.h: ${DOWNLOAD_STATUS}")
	endif()
endif()


include_directories(${Boost_INCLUDE_DIR})

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(webeast ${SOURCES})

target_include_directories(webeast PRIVATE "${CMAKE_BINARY_DIR}/_deps/dotenv")


find_package(PkgConfig REQUIRED)

pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)

target_link_libraries(webeast PRIVATE PkgConfig::SODIUM)


if (WIN32)
	target_link_libraries(webeast PRIVATE Boost::regex)
	target_link_libraries(webeast PRIVATE Boost::asio)
	target_link_libraries(webeast PRIVATE nlohmann_json::nlohmann_json)
	target_link_libraries(webeast PRIVATE unofficial::sqlite3::sqlite3)
	target_link_libraries(webeast PRIVATE Boost::url)
	target_link_libraries(webeast PRIVATE jwt-cpp::jwt-cpp)
endif()


if (APPLE)
	target_link_libraries(webeast PRIVATE Boost::headers)
	target_link_libraries(webeast PRIVATE nlohmann_json::nlohmann_json)
	target_link_libraries(webeast PRIVATE sqlite3)
	target_link_libraries(webeast PRIVATE Boost::url)
	target_link_libraries(webeast PRIVATE jwt-cpp::jwt-cpp)
endif()

if (UNIX AND NOT APPLE)
  target_link_libraries(webeast PRIVATE Boost::regex)
	target_link_libraries(webeast PRIVATE nlohmann_json::nlohmann_json)
	target_link_libraries(webeast PRIVATE SQLite3::SQLite3)
	target_link_libraries(webeast PRIVATE Boost::url)
	target_link_libraries(webeast PRIVATE jwt-cpp::jwt-cpp)

	target_compile_options(webeast PRIVATE -fsanitize=address -g)
	target_link_options(webeast PRIVATE -fsanitize=address)
endif()

set(CMAKE_BUILD_TYPE Debug)

if (CMAKE_BUILD_TYPE STREQUAL "Release")
endif()

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
if (WIN32)
    target_compile_definitions(webeast PRIVATE _WIN32_WINNT=0x0A00)
    target_compile_options(webeast PRIVATE /Zi)
    target_compile_options(webeast PRIVATE /EHsc)
endif()

if (APPLE)
	target_compile_definitions(webeast PRIVATE BOOST_ASIO_DISABLE_IOCP)
endif()
endif()
