# Style Qt Quick Controls de Sora (QQuickStyle « Sora.Controls ») : contrôles dessinés avec les jetons
# de Sora UI ; ceux qui manquent viennent du style Basic de Qt.
file(GLOB qml_files RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/*.qml)
qt_policy(SET QTP0001 NEW)
qt_add_qml_module(sorastyle
    URI Sora.Controls
    VERSION 1.0
    PLUGIN_TARGET sorastyle
    OUTPUT_DIRECTORY ${SORA_UI_IMPORT_DIR}/Sora/Controls
    IMPORTS QtQuick.Controls.Basic
    DEPENDENCIES Sora.UI QtQuick.Templates QtQuick.Controls.impl
    QML_FILES ${qml_files}
)
