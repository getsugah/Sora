# Style Qt Widgets de Sora : bibliothèque statique (Fude, Kotoba), greffon de style (qt6ct, applications tierces)
# et banc d'essai (capture en clair et en sombre, test « widgets »).
find_package(Qt6 REQUIRED COMPONENTS Widgets)
set(CMAKE_AUTOMOC ON)
add_library(sorawidgetstyle STATIC sorastyle.cpp sorastyle.h)
set_target_properties(sorawidgetstyle PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(sorawidgetstyle PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(sorawidgetstyle PUBLIC Qt6::Widgets)

add_library(sora-qstyle MODULE plugin.cpp)
target_link_libraries(sora-qstyle PRIVATE sorawidgetstyle)
set_target_properties(sora-qstyle PROPERTIES OUTPUT_NAME sorastyle PREFIX "lib"
                      LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qtplugins/styles)

add_executable(sora-widgets-demo demo.cpp)
target_link_libraries(sora-widgets-demo PRIVATE sorawidgetstyle)
add_test(NAME widgets COMMAND sora-widgets-demo --capture ${CMAKE_BINARY_DIR}/widgets-capture)
set_tests_properties(widgets PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
