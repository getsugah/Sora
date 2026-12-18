# Kagami, visionneuse de photos de Sora (inclus par experiments/panel/CMakeLists.txt).
find_package(Qt6 REQUIRED COMPONENTS Quick Test)
find_package(PkgConfig REQUIRED)
pkg_check_modules(EXIV2 REQUIRED IMPORTED_TARGET exiv2)
add_library(kagami-core STATIC photos.cpp photos.h kagami.h)
target_link_libraries(kagami-core PUBLIC Qt6::Quick PkgConfig::EXIV2)
add_executable(kagami main.cpp ../common/soratheme.h ../common/sorathemeqml.h)
target_link_libraries(kagami PRIVATE kagami-core)
target_compile_definitions(kagami PRIVATE SORA_UI_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../../ui"
                                          KAGAMI_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_executable(kagami-test kagami-test.cpp ../common/soratheme.h)
target_link_libraries(kagami-test PRIVATE kagami-core Qt6::Test)
target_compile_definitions(kagami-test PRIVATE SORA_UI_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../../ui"
                                               KAGAMI_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME kagami COMMAND kagami-test)
set_tests_properties(kagami PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
