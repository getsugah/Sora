# Kotoba, terminal de Sora (inclus par experiments/panel/CMakeLists.txt).
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(qtermwidget6 REQUIRED)
add_executable(kotoba main.cpp kotoba.cpp kotoba.h ../common/soratheme.h)
target_compile_definitions(kotoba PRIVATE KOTOBA_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(kotoba PRIVATE sorawidgetstyle Qt6::Widgets qtermwidget6)
