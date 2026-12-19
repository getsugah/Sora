# Sora UI : module QML compilé (qmlcachegen) en un seul greffon, installé dans /usr/lib/sora/ui/Sora/UI.
# La liste des composants vient du qmldir des sources (utilisé tel quel par les maquettes).
file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/qmldir entries REGEX "\\.qml$")
# Reconfigurer automatiquement quand un composant est ajouté au qmldir.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/qmldir)
set(qml_files)
foreach(entry IN LISTS entries)
    string(REGEX MATCH "[A-Za-z]+\\.qml$" file "${entry}")
    list(APPEND qml_files ${file})
    if(entry MATCHES "^singleton ")
        set_source_files_properties(${file} PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
    endif()
endforeach()
qt_policy(SET QTP0001 NEW)
qt_add_qml_module(soraui
    URI Sora.UI
    VERSION 1.0
    PLUGIN_TARGET soraui
    OUTPUT_DIRECTORY ${SORA_UI_IMPORT_DIR}/Sora/UI
    QML_FILES ${qml_files}
)
