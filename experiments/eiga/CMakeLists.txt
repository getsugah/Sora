# Eiga, vidéos de Sora (inclus par experiments/panel/CMakeLists.txt) : libmpv pour la lecture,
# ffmpeg et ffprobe (programmes) pour les informations, vignettes et modifications.
find_package(Qt6 REQUIRED COMPONENTS Quick OpenGL DBus Test)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MPV REQUIRED IMPORTED_TARGET mpv)
add_library(eiga-core STATIC media.cpp media.h exporter.cpp exporter.h)
target_link_libraries(eiga-core PUBLIC Qt6::Gui)
add_executable(eiga main.cpp eiga.h mpvitem.cpp mpvitem.h ../common/soratheme.h ../common/sorathemeqml.h)
target_link_libraries(eiga PRIVATE eiga-core Qt6::Quick Qt6::OpenGL Qt6::DBus PkgConfig::MPV)
target_compile_definitions(eiga PRIVATE SORA_UI_DIR="${SORA_UI_IMPORT_DIR}" EIGA_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_executable(eiga-test eiga-test.cpp)
target_link_libraries(eiga-test PRIVATE eiga-core Qt6::Test)
add_test(NAME eiga COMMAND eiga-test)
set_tests_properties(eiga PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;EIGA_ENCODER=software" TIMEOUT 120)
