# Tsutsumi, archives de Sora (inclus par experiments/panel/CMakeLists.txt).
find_package(Qt6 REQUIRED COMPONENTS Quick Concurrent Test)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBARCHIVE REQUIRED IMPORTED_TARGET libarchive)
add_library(tsutsumi-core STATIC archive.cpp archive.h tsutsumi.h)
target_link_libraries(tsutsumi-core PUBLIC Qt6::Quick Qt6::Concurrent PkgConfig::LIBARCHIVE)
add_executable(tsutsumi main.cpp ../common/soratheme.h ../common/sorathemeqml.h)
target_link_libraries(tsutsumi PRIVATE tsutsumi-core)
target_compile_definitions(tsutsumi PRIVATE SORA_UI_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../../ui"
                                            TSUTSUMI_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_executable(tsutsumi-test tsutsumi-test.cpp ../common/soratheme.h)
target_link_libraries(tsutsumi-test PRIVATE tsutsumi-core Qt6::Test)
target_compile_definitions(tsutsumi-test PRIVATE SORA_UI_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../../ui"
                                                 TSUTSUMI_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME tsutsumi COMMAND tsutsumi-test)
set_tests_properties(tsutsumi PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
