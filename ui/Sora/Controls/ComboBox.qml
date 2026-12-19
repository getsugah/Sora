import QtQuick
import QtQuick.Templates as T
import Sora.UI as UI

T.ComboBox {
    id: control
    // Couleur du texte par la palette (surcharge possible par l'application), valeurs Sora par défaut.
    palette.text: UI.Theme.text
    palette.disabled.text: UI.Theme.textDisabled
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding, implicitIndicatorHeight + topPadding + bottomPadding)
    leftPadding: 10; rightPadding: 30
    font.family: UI.Theme.font; font.pixelSize: UI.Theme.fontBody
    delegate: MenuItem {
        required property var model
        required property int index
        width: ListView.view.width
        text: model[control.textRole] !== undefined ? model[control.textRole] : (typeof model.modelData === "string" ? model.modelData : "")
        highlighted: control.highlightedIndex === index
        checkable: true; checked: control.currentIndex === index
    }
    indicator: Text {
        x: control.width - width - 11; y: (control.height - height) / 2
        text: "⌄"; color: UI.Theme.textSecondary; font.pixelSize: 15
    }
    contentItem: T.TextField {
        text: control.editable ? control.editText : control.displayText
        enabled: control.editable; readOnly: !control.editable
        font: control.font; color: control.palette.text
        selectionColor: UI.Theme.selection; verticalAlignment: Text.AlignVCenter
        background: null
    }
    background: Rectangle {
        implicitWidth: 160; implicitHeight: 32; radius: UI.Theme.radiusControl
        color: control.down ? Qt.darker(UI.Theme.control, 1.6) : control.hovered ? UI.Theme.hover : UI.Theme.control
        border.color: control.editable && control.activeFocus ? UI.Theme.accent : "transparent"
        UI.FocusRing { visible: control.visualFocus }
    }
    popup: Popup {
        y: control.height + 4; width: control.width; padding: 6
        implicitHeight: Math.min(contentItem.implicitHeight + topPadding + bottomPadding, 320)
        contentItem: ListView {
            clip: true; implicitHeight: contentHeight
            model: control.delegateModel; currentIndex: control.highlightedIndex
            ScrollIndicator.vertical: ScrollIndicator { }
        }
    }
}
