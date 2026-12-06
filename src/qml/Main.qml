import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes

Window {
    id: root
    visible: false
    color: "transparent"
    flags: Qt.FramelessWindowHint

    property bool closing: false
    property bool everActive: false
    property bool entered: false
    property bool settingsOpen: false

    function iconGlyph(source) {
        var s = String(source || "").toLower();
        if (s.indexOf("folder") !== -1) return "📁";
        if (s.indexOf("search") !== -1) return "⌕";
        if (s.indexOf("shuffle") !== -1 || s.indexOf("random") !== -1) return "⤮";
        if (s.indexOf("configure") !== -1 || s.indexOf("settings") !== -1) return "⚙";
        if (s.indexOf("close") !== -1 || s.indexOf("window-close") !== -1) return "✕";
        if (s.indexOf("grid") !== -1 || s.indexOf("all") !== -1) return "▦";
        return "•";
    }

    component FolderIcon: Item {
        id: folderIcon
        property color iconColor: "#C4CCD8"
        implicitWidth: 16
        implicitHeight: 14

        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: 0
                fillColor: folderIcon.iconColor
                startX: 1
                startY: 3
                PathLine { x: 5.8; y: 3 }
                PathLine { x: 7.4; y: 4.7 }
                PathLine { x: 14; y: 4.7 }
                PathQuad { controlX: 15; controlY: 4.7; x: 15; y: 5.7 }
                PathLine { x: 15; y: 12 }
                PathQuad { controlX: 15; controlY: 13; x: 14; y: 13 }
                PathLine { x: 2; y: 13 }
                PathQuad { controlX: 1; controlY: 13; x: 1; y: 12 }
                PathLine { x: 1; y: 4 }
                PathQuad { controlX: 1; controlY: 3; x: 2; y: 3 }
            }
        }
    }

    function syncBlurRegions() {
        if (!visible || closing) {
            return;
        }
        var rects = [];
        // Compute unscaled final geometry so blur matches flush at scale=1.0
        var kx = (root.width - keyRoot.width) / 2;
        var ky = (root.height - keyRoot.height) / 2;
        var px = kx + (keyRoot.width - topPill.width) / 2;
        var py = ky;
        rects.push({ x: px, y: py, w: topPill.width, h: topPill.height, r: topPill.radius });
        if (settingsOpen) {
            var sx = Math.min(root.width - settingsPanel.width - 16, px + topPill.width - settingsPanel.width);
            var sy = py + topPill.height + 8;
            rects.push({ x: sx, y: sy, w: settingsPanel.width, h: settingsPanel.height, r: settingsPanel.radius });
        }
        // blur handled by compositor
    }

    onVisibleChanged: {
        if (visible) {
            entered = true;
            Qt.callLater(syncBlurRegions);
        }
    }
    onWidthChanged: syncBlurRegions()
    onHeightChanged: syncBlurRegions()
    onSettingsOpenChanged: Qt.callLater(syncBlurRegions)

    onActiveChanged: {
        if (active) {
            everActive = true;
        } else if (everActive && !closing && !controller.pickingFolder) {
            closing = true;
            Qt.quit();
        }
    }

    Connections {
        target: controller
        function onRequestClose() {
            root.closing = true;
            Qt.quit();
        }
        function onPickingFolderChanged() {
            if (controller.pickingFolder) {
                // Hide the layer-shell overlay so the external file dialog can
                // appear above it. Do NOT quit: the process must stay alive to
                // read the dialog result and restore the picker afterwards.
                root.everActive = false;
                root.visible = false;
            } else if (!root.closing) {
                root.visible = true;
                root.requestActivate();
                keyRoot.forceActiveFocus();
                Qt.callLater(root.syncBlurRegions);
            }
        }
    }

    readonly property color activeAccent: {
        if (controller.wallpaperCount > 0 && controller.currentIndex >= 0 && controller.currentIndex < controller.wallpaperCount) {
            return controller.itemAt(controller.currentIndex).accent;
        }
        return "#3C8CE7";
    }

    // Subtle configurable backdrop scrim
    Rectangle {
        anchors.fill: parent
        color: "#090B10"
        opacity: root.entered && !root.closing ? controller.backdropOpacity : 0.0
        Behavior on opacity { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }

        MouseArea {
            anchors.fill: parent
            onClicked: {
                if (root.settingsOpen) {
                    root.settingsOpen = false;
                } else {
                    root.closing = true;
                    Qt.quit();
                }
            }
        }
    }

    Item {
        id: keyRoot
        width: Math.min(1300, root.width - 72)
        height: 492
        anchors.centerIn: parent
        focus: true

        opacity: root.entered && !root.closing ? 1.0 : 0.0
        scale: root.entered && !root.closing ? 1.0 : 0.97
        Behavior on opacity { NumberAnimation { duration: 170; easing.type: Easing.OutCubic } }
        Behavior on scale { NumberAnimation { duration: 190; easing.type: Easing.OutCubic } }

        Keys.onEscapePressed: {
            if (root.settingsOpen) {
                root.settingsOpen = false;
            } else {
                root.closing = true;
                Qt.quit();
            }
        }
        Keys.onLeftPressed: if (!root.settingsOpen) carouselBox.stepBy(-1)
        Keys.onRightPressed: if (!root.settingsOpen) carouselBox.stepBy(1)
        Keys.onReturnPressed: if (!root.settingsOpen) controller.applyByIndex(controller.currentIndex)
        Keys.onEnterPressed: if (!root.settingsOpen) controller.applyByIndex(controller.currentIndex)
        Keys.onPressed: function(event) {
            if (event.key === Qt.Key_R && !searchField.activeFocus && !root.settingsOpen) {
                controller.selectRandom();
                event.accepted = true;
            } else if (event.key === Qt.Key_Slash && !searchField.activeFocus) {
                root.settingsOpen = false;
                searchField.forceActiveFocus();
                event.accepted = true;
            }
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 16

            // Top floating frosted pill
            Rectangle {
                id: topPill
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Math.min(parent.width - 20, topBarRow.implicitWidth + 28)
                Layout.preferredHeight: 46
                radius: 23
                color: "#C8111319"
                border.color: Qt.rgba(activeAccent.r, activeAccent.g, activeAccent.b, 0.38)
                border.width: 1

                onWidthChanged: root.syncBlurRegions()
                onHeightChanged: root.syncBlurRegions()

                Behavior on border.color { ColorAnimation { duration: 220 } }

                MouseArea {
                    anchors.fill: parent
                }

                RowLayout {
                    id: topBarRow
                    anchors.centerIn: parent
                    spacing: 10

                    // Folder picker button
                    Rectangle {
                        width: 28
                        height: 28
                        radius: 14
                        color: folderMouse.containsMouse ? "#22FFFFFF" : "transparent"
                        Behavior on color { ColorAnimation { duration: 130 } }
                        FolderIcon {
                            anchors.centerIn: parent
                            iconColor: folderMouse.containsMouse ? "#FFFFFF" : "#C4CCD8"
                        }

                        MouseArea {
                            id: folderMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: controller.chooseFolder()
                        }

                        ToolTip.visible: folderMouse.containsMouse
                        ToolTip.delay: 450
                        ToolTip.text: "Seleccionar carpeta de fondos"
                    }

                    // Auto-scanned category chips (hidden when folder has no subfolders)
                    Row {
                        visible: controller.hasCategories
                        spacing: 3
                        Repeater {
                            model: controller.categories
                            delegate: Rectangle {
                                readonly property bool active: controller.selectedCategory === modelData
                                width: catText.implicitWidth + 16
                                height: 28
                                radius: 14
                                color: active
                                    ? Qt.rgba(activeAccent.r, activeAccent.g, activeAccent.b, 0.26)
                                    : (catMouse.containsMouse ? "#18FFFFFF" : "transparent")
                                border.color: active
                                    ? Qt.rgba(activeAccent.r, activeAccent.g, activeAccent.b, 0.68)
                                    : "transparent"
                                border.width: 1

                                Behavior on color { ColorAnimation { duration: 140 } }

                                Text {
                                    id: catText
                                    anchors.centerIn: parent
                                    text: modelData
                                    color: active ? "#FFFFFF" : "#AEB7C4"
                                    font.pixelSize: 12
                                    font.weight: active ? Font.DemiBold : Font.Medium
                                }

                                MouseArea {
                                    id: catMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        controller.selectedCategory = modelData;
                                        keyRoot.forceActiveFocus();
                                    }
                                }
                            }
                        }
                    }

                    Rectangle {
                        visible: controller.hasCategories
                        width: 1
                        height: 18
                        color: "#22FFFFFF"
                    }

                    // Circular Color Swatch Filter Bar
                    Row {
                        spacing: 6
                        Repeater {
                            model: controller.colorBuckets
                            delegate: Item {
                                readonly property bool active: controller.selectedColor === modelData.id
                                width: 20
                                height: 20
                                anchors.verticalCenter: parent.verticalCenter

                                Rectangle {
                                    anchors.centerIn: parent
                                    width: 20
                                    height: 20
                                    radius: 10
                                    color: "transparent"
                                    border.color: active ? "#E8EEF6" : "transparent"
                                    border.width: 2
                                    opacity: active ? 1.0 : 0.0
                                    Behavior on opacity { NumberAnimation { duration: 150 } }
                                }

                                Rectangle {
                                    anchors.centerIn: parent
                                    width: active ? 12 : (swatchMouse.containsMouse ? 14 : 12)
                                    height: width
                                    radius: width / 2
                                    color: modelData.id === "all" ? "#2A2F3B" : modelData.hex
                                    border.color: modelData.id === "all" ? "#66FFFFFF" : "#30FFFFFF"
                                    border.width: 1

                                    Behavior on width { NumberAnimation { duration: 130; easing.type: Easing.OutCubic } }
                                }

                                MouseArea {
                                    id: swatchMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        controller.selectedColor = (active && modelData.id !== "all") ? "all" : modelData.id;
                                        keyRoot.forceActiveFocus();
                                    }
                                }

                                ToolTip.visible: swatchMouse.containsMouse
                                ToolTip.delay: 450
                                ToolTip.text: modelData.label
                            }
                        }
                    }

                    Rectangle {
                        width: 1
                        height: 18
                        color: "#22FFFFFF"
                    }

                    // Search pill
                    Rectangle {
                        width: 150
                        height: 28
                        radius: 14
                        color: searchField.activeFocus ? "#22FFFFFF" : "#14FFFFFF"
                        border.color: searchField.activeFocus ? activeAccent : "#1FFFFFFF"
                        border.width: 1

                        Behavior on border.color { ColorAnimation { duration: 150 } }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 9
                            anchors.rightMargin: 9
                            spacing: 6

                            Text {
        anchors.centerIn: parent
        width: 15
        height: 15
        font.pixelSize: 14
        color: "#C4CCD8"
        text: "⌕"    }

                            TextField {
                                id: searchField
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                placeholderText: "Buscar..."
                                placeholderTextColor: "#7E8794"
                                color: "#F0F4FA"
                                font.pixelSize: 12
                                verticalAlignment: TextInput.AlignVCenter
                                leftPadding: 0
                                rightPadding: 0
                                background: Item {}
                                onTextChanged: controller.searchQuery = text
                                Keys.onEscapePressed: {
                                    if (text.length > 0) {
                                        text = "";
                                    } else {
                                        root.closing = true;
                                        Qt.quit();
                                    }
                                }
                                Keys.onReturnPressed: {
                                    keyRoot.forceActiveFocus();
                                    controller.applyByIndex(controller.currentIndex);
                                }
                            }
                        }
                    }

                    // Random button
                    Rectangle {
                        width: 28
                        height: 28
                        radius: 14
                        color: randMouse.containsMouse ? "#22FFFFFF" : "transparent"
                        Behavior on color { ColorAnimation { duration: 130 } }

                        Text {
        anchors.centerIn: parent
        width: 15
        height: 15
        font.pixelSize: 14
        color: "#C4CCD8"
        text: "⤮"    }

                        MouseArea {
                            id: randMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: controller.selectRandom()
                        }

                        ToolTip.visible: randMouse.containsMouse
                        ToolTip.delay: 450
                        ToolTip.text: "Fondo aleatorio (R)"
                    }

                    // Settings gear button
                    Rectangle {
                        width: 28
                        height: 28
                        radius: 14
                        color: root.settingsOpen
                            ? Qt.rgba(activeAccent.r, activeAccent.g, activeAccent.b, 0.28)
                            : (settingsMouse.containsMouse ? "#22FFFFFF" : "transparent")
                        border.color: root.settingsOpen
                            ? Qt.rgba(activeAccent.r, activeAccent.g, activeAccent.b, 0.7)
                            : "transparent"
                        border.width: 1
                        Behavior on color { ColorAnimation { duration: 130 } }

                        Text {
        anchors.centerIn: parent
        width: 15
        height: 15
        font.pixelSize: 14
        color: "#C4CCD8"
        text: "⚙"    }

                        MouseArea {
                            id: settingsMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.settingsOpen = !root.settingsOpen
                        }

                        ToolTip.visible: settingsMouse.containsMouse
                        ToolTip.delay: 450
                        ToolTip.text: "Ajustes"
                    }

                    // Close button
                    Rectangle {
                        width: 28
                        height: 28
                        radius: 14
                        color: closeMouse.containsMouse ? "#3CE05260" : "transparent"
                        Behavior on color { ColorAnimation { duration: 130 } }

                        Text {
        anchors.centerIn: parent
        width: 15
        height: 15
        font.pixelSize: 14
        color: "#C4CCD8"
        text: "✕"    }

                        MouseArea {
                            id: closeMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.closing = true;
                                Qt.quit();
                            }
                        }

                        ToolTip.visible: closeMouse.containsMouse
                        ToolTip.delay: 450
                        ToolTip.text: "Cerrar (Esc)"
                    }
                }
            }

            // Seamless Infinite Circular Accordion Card Carousel
            Item {
                id: carouselBox
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: false

                readonly property int totalCount: controller.wallpaperCount
                readonly property bool infiniteLoop: totalCount >= 9
                readonly property int slotCount: infiniteLoop ? 15 : totalCount

                property int virtualIndex: controller.currentIndex
                property bool snapVisual: false
                property real visualPos: virtualIndex
                property real wheelAccum: 0
                property var previewOverrides: ({})

                Behavior on visualPos {
                    enabled: !carouselBox.snapVisual
                    NumberAnimation { duration: 250; easing.type: Easing.OutCubic }
                }

                function stepBy(delta) {
                    if (totalCount <= 0) return;
                    if (infiniteLoop) {
                        virtualIndex += delta;
                        controller.currentIndex = ((virtualIndex % totalCount) + totalCount) % totalCount;
                    } else {
                        var next = ((virtualIndex + delta) % totalCount + totalCount) % totalCount;
                        virtualIndex = next;
                        controller.currentIndex = next;
                    }
                }

                function resetToCurrent() {
                    snapVisual = true;
                    virtualIndex = controller.currentIndex;
                    snapVisual = false;
                }

                Connections {
                    target: controller
                    function onWallpapersChanged() {
                        carouselBox.resetToCurrent();
                    }
                    function onPreviewReady(path, uri) {
                        var m = Object.assign({}, carouselBox.previewOverrides);
                        m[path] = uri;
                        carouselBox.previewOverrides = m;
                    }
                }

                WheelHandler {
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    onWheel: function(event) {
                        if (root.settingsOpen) return;
                        var delta = Math.abs(event.angleDelta.y) >= Math.abs(event.angleDelta.x)
                            ? event.angleDelta.y
                            : event.angleDelta.x;
                        if (delta === 0) return;
                        carouselBox.wheelAccum += delta;
                        if (carouselBox.wheelAccum >= 120) {
                            carouselBox.stepBy(-1);
                            carouselBox.wheelAccum = 0;
                        } else if (carouselBox.wheelAccum <= -120) {
                            carouselBox.stepBy(1);
                            carouselBox.wheelAccum = 0;
                        }
                        event.accepted = true;
                    }
                }

                Repeater {
                    model: carouselBox.slotCount

                    delegate: Item {
                        id: cardRoot
                        readonly property int k: carouselBox.infiniteLoop
                            ? Math.round((carouselBox.visualPos - index) / 15.0) * 15 + index
                            : index
                        readonly property int itemIndex: carouselBox.totalCount > 0
                            ? ((k % carouselBox.totalCount) + carouselBox.totalCount) % carouselBox.totalCount
                            : 0
                        readonly property var itemData: carouselBox.totalCount > 0
                            ? controller.itemAt(itemIndex)
                            : null

                        readonly property real d: k - carouselBox.visualPos
                        readonly property real absD: Math.abs(d)
                        readonly property real focusFactor: Math.max(0.0, 1.0 - absD)
                        readonly property bool isCurrent: absD < 0.35

                        readonly property real cardW: 66.0 + (360.0 - 66.0) * focusFactor
                        readonly property real baseH: (296.0 + Math.max(0.0, 1.0 - absD / 3.0) * 52.0) + (404.0 - 348.0) * focusFactor
                        readonly property real cardH: baseH + (!isCurrent && cardMouse.containsMouse ? 14.0 : 0.0)
                        readonly property real xOffset: absD <= 1.0
                            ? d * 222.0
                            : (d > 0 ? 1.0 : -1.0) * (222.0 + (absD - 1.0) * 75.0)

                        readonly property string livePreviewUri: {
                            if (!itemData) return "";
                            return carouselBox.previewOverrides[itemData.path] || itemData.previewUri || "";
                        }

                        visible: itemData !== null && opacity > 0.01
                        opacity: carouselBox.infiniteLoop ? Math.max(0.0, Math.min(1.0, 7.2 - absD)) : 1.0
                        x: carouselBox.width / 2 + xOffset - cardW / 2
                        y: (carouselBox.height - cardH) / 2
                        width: cardW
                        height: cardH
                        z: Math.round(100 - absD * 10)

                        Behavior on height {
                            enabled: !cardRoot.isCurrent && Math.abs(carouselBox.visualPos - carouselBox.virtualIndex) < 0.01
                            NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
                        }

                        // Soft ambient accent halo behind focused card
                        Rectangle {
                            anchors.centerIn: parent
                            width: parent.width + 16
                            height: parent.height + 16
                            radius: 21
                            color: itemData ? Qt.rgba(Qt.color(itemData.accent).r, Qt.color(itemData.accent).g, Qt.color(itemData.accent).b, 0.14) : "transparent"
                            opacity: cardRoot.focusFactor
                        }

                        Rectangle {
                            anchors.centerIn: parent
                            width: parent.width + 7
                            height: parent.height + 7
                            radius: 17
                            color: itemData ? Qt.rgba(Qt.color(itemData.accent).r, Qt.color(itemData.accent).g, Qt.color(itemData.accent).b, 0.22) : "transparent"
                            opacity: cardRoot.focusFactor
                        }

                        Item {
                            id: cardContent
                            anchors.fill: parent
                            visible: true
                            layer.enabled: cardRoot.visible
                            layer.smooth: true
                            layer.effect: ShaderEffect {
                                property real itemWidth: cardContent.width
                                property real itemHeight: cardContent.height
                                property real radius: 16.0
                                fragmentShader: "qrc:/shaders/rounded_card.frag.qsb"
                            }

                            Image {
                                anchors.fill: parent
                                source: itemData ? itemData.thumbUri : ""
                                sourceSize.width: 480
                                sourceSize.height: 480
                                fillMode: Image.PreserveAspectCrop
                                asynchronous: true
                                cache: true
                                smooth: true
                            }

                            // 1:1 native card-cropped WebP AnimatedImage preview
                            AnimatedImage {
                                anchors.fill: parent
                                visible: cardRoot.isCurrent && itemData !== null && itemData.isVideo && controller.animatedPreviewEnabled && cardRoot.livePreviewUri !== ""
                                source: visible ? cardRoot.livePreviewUri : ""
                                playing: visible
                                fillMode: Image.PreserveAspectCrop
                                asynchronous: true
                                cache: false
                                smooth: true
                                opacity: status === AnimatedImage.Ready ? 1.0 : 0.0
                                Behavior on opacity { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }
                            }

                            // Distance-stepped dark veil on side slices
                            Rectangle {
                                anchors.fill: parent
                                color: "#06080D"
                                opacity: {
                                    if (cardRoot.isCurrent) return 0.0;
                                    if (cardMouse.containsMouse) return 0.14;
                                    return Math.min(0.54, 0.24 + cardRoot.absD * 0.06);
                                }
                            }

                            // Subtle bottom footnote scrim
                            Rectangle {
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.bottom: parent.bottom
                                height: 64
                                opacity: cardRoot.focusFactor
                                gradient: Gradient {
                                    GradientStop { position: 0.0; color: "#00000000" }
                                    GradientStop { position: 1.0; color: "#C8090B10" }
                                }
                            }

                            // Clean small footnote title only
                            Text {
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.bottom: parent.bottom
                                anchors.leftMargin: 16
                                anchors.rightMargin: 16
                                anchors.bottomMargin: 12
                                horizontalAlignment: Text.AlignHCenter
                                elide: Text.ElideRight
                                text: itemData ? itemData.title : ""
                                color: "#E8EDF5"
                                font.pixelSize: 12
                                font.weight: Font.Medium
                                opacity: cardRoot.focusFactor * 0.94
                            }
                        }

                        // Crisp border
                        Rectangle {
                            anchors.fill: parent
                            radius: 16
                            color: "transparent"
                            border.width: cardRoot.isCurrent ? 1.5 : 1
                            border.color: (cardRoot.isCurrent && itemData)
                                ? Qt.rgba(Qt.color(itemData.accent).r, Qt.color(itemData.accent).g, Qt.color(itemData.accent).b, 0.88)
                                : (cardMouse.containsMouse ? "#55FFFFFF" : "#20FFFFFF")
                        }

                        MouseArea {
                            id: cardMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                if (root.settingsOpen) {
                                    root.settingsOpen = false;
                                    return;
                                }
                                if (cardRoot.isCurrent) {
                                    controller.applyByIndex(cardRoot.itemIndex);
                                } else {
                                    carouselBox.stepBy(Math.round(cardRoot.d));
                                }
                            }
                        }
                    }
                }

                // Empty state
                Text {
                    visible: carouselBox.totalCount === 0
                    anchors.centerIn: parent
                    text: "Ningún fondo coincide con este filtro"
                    color: "#B8C0CC"
                    font.pixelSize: 14
                }
            }
        }
    }

    // Floating in-carousel Settings Popover (anchored under top-right of pill)
    Rectangle {
        id: settingsPanel
        visible: opacity > 0.01
        opacity: root.settingsOpen ? 1.0 : 0.0
        scale: root.settingsOpen ? 1.0 : 0.96
        transformOrigin: Item.TopRight
        width: 380
        height: Math.min(settingsCol.implicitHeight + 28, root.height - 120)
        radius: 16
        z: 100
        color: "#DC111319"
        border.color: Qt.rgba(activeAccent.r, activeAccent.g, activeAccent.b, 0.42)
        border.width: 1

        x: {
            var kx = (root.width - keyRoot.width) / 2;
            var px = kx + (keyRoot.width - topPill.width) / 2;
            return Math.min(root.width - width - 16, px + topPill.width - width);
        }
        y: (root.height - keyRoot.height) / 2 + topPill.height + 8

        Behavior on opacity { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
        Behavior on scale { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }

        MouseArea { anchors.fill: parent }

        component SettingToggleRow: RowLayout {
            property string label: ""
            property bool checked: false
            signal toggled(bool value)
            Layout.fillWidth: true
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: label
                color: "#E2E8F2"
                font.pixelSize: 12
            }

            Rectangle {
                width: 36
                height: 20
                radius: 10
                color: checked
                    ? Qt.rgba(root.activeAccent.r, root.activeAccent.g, root.activeAccent.b, 0.78)
                    : "#2A2F3A"
                Behavior on color { ColorAnimation { duration: 140 } }

                Rectangle {
                    width: 14
                    height: 14
                    radius: 7
                    y: 3
                    x: checked ? 19 : 3
                    color: "#FFFFFF"
                    Behavior on x { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: toggled(!checked)
                }
            }
        }

        Flickable {
            id: settingsFlick
            anchors.fill: parent
            anchors.margins: 14
            contentWidth: width
            contentHeight: settingsCol.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: settingsCol
            width: settingsFlick.width
            spacing: 10

            Text {
                text: "Ajustes de Wallpicker"
                color: "#FFFFFF"
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: "#1EFFFFFF" }

            // Folder row
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Text {
                    Layout.fillWidth: true
                    elide: Text.ElideMiddle
                    text: controller.wallpaperDir
                    color: "#9AA4B4"
                    font.pixelSize: 11
                }
                Rectangle {
                    width: browseLbl.implicitWidth + 16
                    height: 24
                    radius: 8
                    color: browseMouse.containsMouse ? "#28FFFFFF" : "#18FFFFFF"
                    border.color: "#24FFFFFF"
                    border.width: 1
                    Text {
                        id: browseLbl
                        anchors.centerIn: parent
                        text: "Examinar"
                        color: "#E8EEF6"
                        font.pixelSize: 11
                    }
                    MouseArea {
                        id: browseMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: controller.chooseFolder()
                    }
                }
            }

            SettingToggleRow {
                label: "Vistas previas animadas"
                checked: controller.animatedPreviewEnabled
                onToggled: function(v) { controller.animatedPreviewEnabled = v; }
            }

            SettingToggleRow {
                label: "Notificaciones de cambio"
                checked: controller.notificationsEnabled
                onToggled: function(v) { controller.notificationsEnabled = v; }
            }

            SettingToggleRow {
                label: "Sincronizar colores con el tema"
                checked: controller.syncColorsEnabled
                onToggled: function(v) { controller.syncColorsEnabled = v; }
            }

            SettingToggleRow {
                label: "Modo claro (paleta)"
                checked: controller.lightMode
                onToggled: function(v) { controller.lightMode = v; }
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: "#1EFFFFFF" }

            Text {
                text: "Transición (awww/swww)"
                color: "#D5DCE6"
                font.pixelSize: 11
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: ["wave", "grow", "wipe", "outer", "fade", "random"]
                    delegate: Rectangle {
                        readonly property bool active: controller.transition === modelData
                        radius: 8
                        height: 24
                        Layout.fillWidth: true
                        color: active ? Qt.rgba(activeAccent.r, activeAccent.g, activeAccent.b, 0.28) : (trMouse.containsMouse ? "#22FFFFFF" : "#14FFFFFF")
                        border.color: active ? Qt.rgba(activeAccent.r, activeAccent.g, activeAccent.b, 0.7) : "#22FFFFFF"
                        border.width: 1
                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            color: active ? "#FFFFFF" : "#B8C2D0"
                            font.pixelSize: 10
                        }
                        MouseArea {
                            id: trMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: controller.transition = modelData
                        }
                    }
                }
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: "#1EFFFFFF" }

            Text {
                text: "Aplicar tema a"
                color: "#D5DCE6"
                font.pixelSize: 11
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 10
                rowSpacing: 6

                SettingToggleRow { label: "Quickshell"; checked: controller.tgQuickshell; onToggled: function(v){ controller.tgQuickshell = v; } }
                SettingToggleRow { label: "Waybar"; checked: controller.tgWaybar; onToggled: function(v){ controller.tgWaybar = v; } }
                SettingToggleRow { label: "Hyprland"; checked: controller.tgHyprland; onToggled: function(v){ controller.tgHyprland = v; } }
                SettingToggleRow { label: "Niri"; checked: controller.tgNiri; onToggled: function(v){ controller.tgNiri = v; } }
                SettingToggleRow { label: "Kitty"; checked: controller.tgKitty; onToggled: function(v){ controller.tgKitty = v; } }
                SettingToggleRow { label: "Foot"; checked: controller.tgFoot; onToggled: function(v){ controller.tgFoot = v; } }
                SettingToggleRow { label: "Ghostty"; checked: controller.tgGhostty; onToggled: function(v){ controller.tgGhostty = v; } }
                SettingToggleRow { label: "Alacritty"; checked: controller.tgAlacritty; onToggled: function(v){ controller.tgAlacritty = v; } }
                SettingToggleRow { label: "Starship"; checked: controller.tgStarship; onToggled: function(v){ controller.tgStarship = v; } }
                SettingToggleRow { label: "GTK 3/4"; checked: controller.tgGtk; onToggled: function(v){ controller.tgGtk = v; } }
                SettingToggleRow { label: "Hyprlock"; checked: controller.tgHyprlock; onToggled: function(v){ controller.tgHyprlock = v; } }
                SettingToggleRow { label: "Dunst/Notif"; checked: controller.tgDunst; onToggled: function(v){ controller.tgDunst = v; } }
                SettingToggleRow { label: "Rofi"; checked: controller.tgRofi; onToggled: function(v){ controller.tgRofi = v; } }
                SettingToggleRow { label: "Btop"; checked: controller.tgBtop; onToggled: function(v){ controller.tgBtop = v; } }
                SettingToggleRow { label: "Cava"; checked: controller.tgCava; onToggled: function(v){ controller.tgCava = v; } }
                SettingToggleRow { label: "Yazi"; checked: controller.tgYazi; onToggled: function(v){ controller.tgYazi = v; } }
                SettingToggleRow { label: "Pywalfox"; checked: controller.tgPywalfox; onToggled: function(v){ controller.tgPywalfox = v; } }
                SettingToggleRow { label: "Neovim"; checked: controller.tgNeovim; onToggled: function(v){ controller.tgNeovim = v; } }
                SettingToggleRow { label: "Vesktop"; checked: controller.tgVesktop; onToggled: function(v){ controller.tgVesktop = v; } }
                SettingToggleRow { label: "AGS"; checked: controller.tgAgs; onToggled: function(v){ controller.tgAgs = v; } }
                SettingToggleRow { label: "Eww"; checked: controller.tgEww; onToggled: function(v){ controller.tgEww = v; } }
                SettingToggleRow { label: "Polybar"; checked: controller.tgPolybar; onToggled: function(v){ controller.tgPolybar = v; } }
                SettingToggleRow { label: "Swaync"; checked: controller.tgSwaync; onToggled: function(v){ controller.tgSwaync = v; } }
                SettingToggleRow { label: "WezTerm"; checked: controller.tgWezterm; onToggled: function(v){ controller.tgWezterm = v; } }
                SettingToggleRow { label: "Discord clients"; checked: controller.tgDiscordClients; onToggled: function(v){ controller.tgDiscordClients = v; } }
                SettingToggleRow { label: "Hook (hook.sh)"; checked: controller.tgHook; onToggled: function(v){ controller.tgHook = v; } }
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: "#1EFFFFFF" }

            // Rebuild preview cache action
            Rectangle {
                Layout.fillWidth: true
                height: 28
                radius: 9
                color: rebuildMouse.containsMouse ? "#24FFFFFF" : "#14FFFFFF"
                border.color: "#22FFFFFF"
                border.width: 1
                Text {
                    anchors.centerIn: parent
                    text: "Actualizar fondos y caché de vistas previas"
                    color: "#D5DCE6"
                    font.pixelSize: 11
                }
                MouseArea {
                    id: rebuildMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        controller.clearPreviewCache();
                        root.settingsOpen = false;
                    }
                }
            }
        }
        }
    }
}
