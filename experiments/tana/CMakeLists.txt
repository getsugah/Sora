# Tana, logithèque de Sora (inclus par experiments/panel/CMakeLists.txt).
find_package(Qt6 REQUIRED COMPONENTS Quick Concurrent DBus Test)
find_package(PkgConfig REQUIRED)
pkg_check_modules(FLATPAK REQUIRED IMPORTED_TARGET flatpak gio-unix-2.0)
find_package(packagekitqt6 REQUIRED)
find_package(AppStreamQt REQUIRED)
add_library(tana-core STATIC catalog.cpp catalog.h debian.cpp debian.h flatpakapps.cpp flatpakapps.h
            sources.cpp sources.h tana.cpp tana.h)
target_link_libraries(tana-core PUBLIC Qt6::Quick Qt6::Concurrent Qt6::DBus PkgConfig::FLATPAK PK::packagekitqt6 AppStreamQt)
target_compile_definitions(tana-core PRIVATE QT_NO_KEYWORDS)
add_executable(tana main.cpp ../common/soratheme.h ../common/sorathemeqml.h)
target_link_libraries(tana PRIVATE tana-core)
target_compile_definitions(tana PRIVATE SORA_UI_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../../ui"
                                        TANA_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_executable(tana-test tana-test.cpp)
target_link_libraries(tana-test PRIVATE tana-core Qt6::Test)
target_compile_definitions(tana-test PRIVATE TANA_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME tana COMMAND tana-test)
set_tests_properties(tana PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
