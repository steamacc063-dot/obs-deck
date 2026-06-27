cmake_minimum_required(VERSION 3.20)
project(obs-deck VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- OBS libraries ---------------------------------------------------------
# These config packages ship with OBS dev files and with obs-plugintemplate.
find_package(libobs REQUIRED)
find_package(obs-frontend-api REQUIRED)

# --- Vendored single-header deps (downloaded at configure time) ------------
include(FetchContent)

FetchContent_Declare(httplib
	GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
	GIT_TAG v0.18.3)
FetchContent_MakeAvailable(httplib)

FetchContent_Declare(nlohmann_json
	GIT_REPOSITORY https://github.com/nlohmann/json.git
	GIT_TAG v3.11.3)
FetchContent_MakeAvailable(nlohmann_json)

# --- The plugin module -----------------------------------------------------
add_library(${PROJECT_NAME} MODULE
	src/plugin-main.cpp
	src/deck-server.cpp
	src/actions.cpp
	src/config.cpp
	src/menu.cpp
	src/obs-query.cpp)

target_link_libraries(${PROJECT_NAME}
	OBS::libobs
	OBS::obs-frontend-api
	httplib::httplib
	nlohmann_json::nlohmann_json)

# Optional HTTPS for webhooks (Discord etc.). If OpenSSL is present, use it.
find_package(OpenSSL QUIET)
if(OpenSSL_FOUND)
	target_compile_definitions(${PROJECT_NAME}
		PRIVATE CPPHTTPLIB_OPENSSL_SUPPORT)
	target_link_libraries(${PROJECT_NAME}
		OpenSSL::SSL OpenSSL::Crypto)
	message(STATUS "obs-deck: HTTPS webhooks ENABLED")
else()
	message(WARNING "obs-deck: OpenSSL not found -> http:// webhooks only")
endif()

# --- Install ---------------------------------------------------------------
# Drop the built module + the data/ dir into your OBS plugins folder.
# Adjust OBS_PLUGIN_DESTINATION for your install if needed.
if(APPLE)
	set(_default_dest "$ENV{HOME}/Library/Application Support/obs-studio/plugins/${PROJECT_NAME}")
elseif(WIN32)
	set(_default_dest "$ENV{APPDATA}/obs-studio/plugins/${PROJECT_NAME}")
else()
	set(_default_dest "$ENV{HOME}/.config/obs-studio/plugins/${PROJECT_NAME}")
endif()
set(OBS_PLUGIN_DESTINATION "${_default_dest}" CACHE PATH "Where to install the plugin")

install(TARGETS ${PROJECT_NAME}
	LIBRARY DESTINATION "${OBS_PLUGIN_DESTINATION}/bin")
install(DIRECTORY data/
	DESTINATION "${OBS_PLUGIN_DESTINATION}/data")
