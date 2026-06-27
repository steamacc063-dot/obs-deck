#!/usr/bin/env bash
# Build obs-deck against a released OBS and install it into your local OBS.
# Verified on macOS (Apple Silicon) with OBS Studio 32.x + Xcode + Homebrew openssl@3.
#
# It uses the official obs-plugintemplate purely as a build harness: the template
# downloads matching prebuilt libobs/obs-frontend-api, handles the macOS .plugin
# bundle + ad-hoc codesign, and we drop our src/ and data/ on top.
set -euo pipefail

REPO="$(cd "$(dirname "$0")/.." && pwd)"
WORK="${TMPDIR:-/tmp}/obs-deck-build"
TEMPLATE="$WORK/obs-plugintemplate"
DEST="$HOME/Library/Application Support/obs-studio/plugins"

echo "==> Fetching obs-plugintemplate"
rm -rf "$WORK"; mkdir -p "$WORK"
git clone -q --depth 1 https://github.com/obsproject/obs-plugintemplate.git "$TEMPLATE"

echo "==> Merging obs-deck sources"
rm -f "$TEMPLATE/src/plugin-main.c"
cp "$REPO/src/"*.cpp "$REPO/src/"*.hpp "$TEMPLATE/src/"
mkdir -p "$TEMPLATE/data/web"
cp -R "$REPO/data/web/." "$TEMPLATE/data/web/"
cp "$REPO/data/buttons.json" "$TEMPLATE/data/buttons.json"

echo "==> Patching template buildspec + CMakeLists"
python3 - "$TEMPLATE" <<'PY'
import json, sys, pathlib
t = pathlib.Path(sys.argv[1])
spec = json.loads((t/"buildspec.json").read_text())
spec["name"] = "obs-deck"
spec["displayName"] = "OBS Deck"
spec["author"] = "Teodor Walter Vido"
spec["platformConfig"]["macos"]["bundleId"] = "com.sinoussi.obs-deck"
(t/"buildspec.json").write_text(json.dumps(spec, indent=2))

cml = t/"CMakeLists.txt"
s = cml.read_text()
s = s.replace(
    "target_sources(${CMAKE_PROJECT_NAME} PRIVATE src/plugin-main.c)",
    """include(FetchContent)
FetchContent_Declare(httplib GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git GIT_TAG v0.18.3)
FetchContent_MakeAvailable(httplib)
FetchContent_Declare(nlohmann_json GIT_REPOSITORY https://github.com/nlohmann/json.git GIT_TAG v3.11.3)
FetchContent_MakeAvailable(nlohmann_json)
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_sources(${CMAKE_PROJECT_NAME} PRIVATE src/plugin-main.cpp src/deck-server.cpp src/actions.cpp src/config.cpp src/menu.cpp src/obs-query.cpp)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE httplib::httplib nlohmann_json::nlohmann_json)
find_package(OpenSSL QUIET)
if(OpenSSL_FOUND)
  target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE CPPHTTPLIB_OPENSSL_SUPPORT)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OpenSSL::SSL OpenSSL::Crypto)
endif()""")
cml.write_text(s)
print("patched")
PY

echo "==> Configure (arm64, frontend API, HTTPS) + build"
export OPENSSL_ROOT_DIR="${OPENSSL_ROOT_DIR:-/opt/homebrew/opt/openssl@3}"
cmake -S "$TEMPLATE" --preset macos \
  -DENABLE_FRONTEND_API=ON \
  -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build "$TEMPLATE/build_macos" --config Release

echo "==> Install into OBS (OBS must be closed)"
if pgrep -x OBS >/dev/null; then
  echo "!! OBS is running — quit it, then this copy still proceeds but restart OBS after."
fi
BUNDLE="$TEMPLATE/build_macos/Release/obs-deck.plugin"
rm -rf "$DEST/obs-deck.plugin"
mkdir -p "$DEST"
cp -R "$BUNDLE" "$DEST/obs-deck.plugin"

echo "==> Done. Restart OBS, then open the deck on your phone:"
IP="$(ipconfig getifaddr en0 2>/dev/null || ipconfig getifaddr en1 2>/dev/null || echo '<your-LAN-IP>')"
echo "    http://$IP:4466"
