import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 476
    height: 660
    minimumWidth: 420
    minimumHeight: 560
    visible: true
    title: "Soundly"
    color: "#0d0a10"
    palette.highlight: "#c6a0e8"
    palette.buttonText: "#f4eff8"
    palette.text: "#f4eff8"

    property color accent: "#c6a0e8"
    property color mainText: "#f5f0f7"
    property color mutedText: "#a39aaa"
    property color fineBorder: "#4b4052"

    background: Rectangle {
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#17101d" }
            GradientStop { position: 0.48; color: "#100e15" }
            GradientStop { position: 1.0; color: "#0a0b10" }
        }

        Rectangle {
            width: 360
            height: 360
            radius: 180
            x: parent.width - width * 0.64
            y: -height * 0.56
            opacity: 0.20
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#704d89" }
                GradientStop { position: 1.0; color: "#17101d" }
            }
        }

        Rectangle {
            width: 280
            height: 280
            radius: 140
            x: -width * 0.62
            y: parent.height * 0.56
            opacity: 0.12
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#685078" }
                GradientStop { position: 1.0; color: "#100e15" }
            }
        }
    }

    component GlassCard: Rectangle {
        radius: 17
        color: "#b51f1927"
        border.color: "#42eee0f5"
        border.width: 1

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 1
            radius: 1
            color: "#36ffffff"
        }
    }

    component GlassSlider: Slider {
        id: control
        implicitHeight: 24

        background: Rectangle {
            x: control.leftPadding
            y: control.topPadding + (control.availableHeight - height) / 2
            width: control.availableWidth
            height: 4
            radius: 3
            color: "#403847"

            Rectangle {
                width: control.visualPosition * parent.width
                height: parent.height
                radius: 3
                color: "#b891d4"
            }
        }

        handle: Rectangle {
            x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
            y: control.topPadding + (control.availableHeight - height) / 2
            width: 13
            height: 13
            radius: 7
            color: "#f2e8fa"
            border.color: "#bd94d8"
            border.width: 1
        }
    }

    component GlassVerticalSlider: Slider {
        id: control
        implicitWidth: 22
        implicitHeight: 124

        background: Rectangle {
            x: control.leftPadding + (control.availableWidth - width) / 2
            y: control.topPadding
            width: 4
            height: control.availableHeight
            radius: 3
            color: "#403847"

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: (1.0 - control.visualPosition) * parent.height
                radius: 3
                color: "#b891d4"
            }
        }

        handle: Rectangle {
            x: control.leftPadding + (control.availableWidth - width) / 2
            y: control.topPadding + control.visualPosition * (control.availableHeight - height)
            width: 15
            height: 8
            radius: 4
            color: "#f2e8fa"
            border.color: "#bd94d8"
            border.width: 1
        }
    }

    header: Rectangle {
        implicitHeight: 68
        color: "#7417111d"
        border.color: "#2d2634"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 17
            anchors.rightMargin: 15
            spacing: 11

            Rectangle {
                width: 36
                height: 36
                radius: 12
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#493457" }
                    GradientStop { position: 1.0; color: "#251a30" }
                }
                border.color: "#756084"

                Text {
                    anchors.centerIn: parent
                    text: "S"
                    color: "#f0e4fa"
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                }
            }

            ColumnLayout {
                spacing: 1
                Text {
                    text: "SOUNDLY"
                    color: window.mainText
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                    font.letterSpacing: 2.1
                }
                Text {
                    text: "AUDIO CONTROL"
                    color: window.mutedText
                    font.pixelSize: 8
                    font.letterSpacing: 1.55
                }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                radius: 9
                color: soundly.active ? "#352842" : "#25212a"
                border.color: soundly.active ? "#806398" : "#47404c"
                implicitWidth: activeLabel.implicitWidth + 18
                implicitHeight: 28

                Row {
                    anchors.centerIn: parent
                    spacing: 7

                    Rectangle {
                        width: 6
                        height: 6
                        radius: 3
                        anchors.verticalCenter: parent.verticalCenter
                        color: soundly.active ? "#c6a0e8" : "#77717e"
                    }

                    Text {
                        id: activeLabel
                        text: soundly.active ? "ACTIVE" : "IDLE"
                        color: soundly.active ? "#e3cef2" : "#aaa3b0"
                        font.pixelSize: 8
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.1
                    }
                }
            }

            Button {
                implicitWidth: 80
                implicitHeight: 32
                text: soundly.active ? "Disable" : "Enable"
                onClicked: soundly.toggle()

                contentItem: Text {
                    text: parent.text
                    color: "#1b1421"
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    radius: 10
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: "#e3c5f5" }
                        GradientStop { position: 1.0; color: "#b38bcf" }
                    }
                }
            }
        }
    }

    onClosing: function(close) {
        if (systemTrayAvailable) {
            close.accepted = false
            window.hide()
        }
    }

    ScrollView {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        ColumnLayout {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 13
            anchors.rightMargin: 13
            anchors.topMargin: 12
            anchors.bottomMargin: 12
            spacing: 10

            GlassCard {
                Layout.fillWidth: true
                implicitHeight: 78

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 13
                    anchors.rightMargin: 13
                    spacing: 11

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        Text {
                            text: "OUTPUT DEVICE"
                            color: window.mutedText
                            font.pixelSize: 8
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1.15
                        }

                        Text {
                            Layout.fillWidth: true
                            text: soundly.outputDevice
                            color: window.mainText
                            font.pixelSize: 11
                            font.weight: Font.Medium
                            elide: Text.ElideRight
                        }

                        Text {
                            text: "Native PipeWire engine"
                            color: window.mutedText
                            font.pixelSize: 8
                        }
                    }

                    Rectangle {
                        width: 1
                        height: 43
                        color: "#493e50"
                    }

                    ColumnLayout {
                        Layout.preferredWidth: 170
                        spacing: 4

                        Text {
                            text: "PROFILE"
                            color: window.mutedText
                            font.pixelSize: 8
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1.15
                        }

                        ComboBox {
                            id: presetBox
                            Layout.fillWidth: true
                            model: [
                                "General", "Music", "Movies", "Gaming",
                                "Bass Boost", "Deep Bass", "Podcast",
                                "Vocal Boost", "Treble Boost", "Night Mode",
                                "Spatial", "Enhanced", "Flat"
                            ]
                            currentIndex: Math.max(0, model.indexOf(soundly.preset))
                            onActivated: soundly.applyPreset(currentText)
                            implicitHeight: 33
                            palette.text: window.mainText

                            background: Rectangle {
                                color: "#76352a40"
                                border.color: "#65546e"
                                radius: 9
                            }

                            contentItem: Text {
                                leftPadding: 9
                                rightPadding: 25
                                text: presetBox.displayText
                                color: window.mainText
                                font.pixelSize: 10
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                            }

                            indicator: Text {
                                text: "⌄"
                                color: window.mutedText
                                font.pixelSize: 14
                                anchors.right: parent.right
                                anchors.rightMargin: 9
                                anchors.verticalCenter: parent.verticalCenter
                            }
                        }
                    }
                }
            }

            GlassCard {
                Layout.fillWidth: true
                implicitHeight: 196

                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 13
                    anchors.rightMargin: 13
                    anchors.topMargin: 11
                    anchors.bottomMargin: 10
                    spacing: 5

                    RowLayout {
                        Layout.fillWidth: true

                        Text {
                            text: "10-BAND EQUALIZER"
                            color: window.mainText
                            font.pixelSize: 9
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1.05
                        }

                        Item { Layout.fillWidth: true }

                        Text {
                            text: "±12 dB"
                            color: window.mutedText
                            font.pixelSize: 8
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 3

                        Repeater {
                            model: 10

                            delegate: ColumnLayout {
                                required property int index
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                spacing: 3

                                Text {
                                    text: soundly.eqBands[index].toFixed(1)
                                    color: "#d9c2ec"
                                    font.pixelSize: 7
                                    Layout.alignment: Qt.AlignHCenter
                                }

                                GlassVerticalSlider {
                                    id: eqSlider
                                    Layout.fillHeight: true
                                    Layout.alignment: Qt.AlignHCenter
                                    from: -12
                                    to: 12
                                    stepSize: 0.5
                                    value: soundly.eqBands[index]
                                    onMoved: soundly.setEqBand(index, value)
                                }

                                Binding {
                                    target: eqSlider
                                    property: "value"
                                    value: soundly.eqBands[index]
                                    when: !eqSlider.pressed
                                }

                                Text {
                                    text: ["62", "116", "214", "397", "735", "1.3k", "2.5k", "4.7k", "8.6k", "16k"][index]
                                    color: window.mutedText
                                    font.pixelSize: 6
                                    Layout.alignment: Qt.AlignHCenter
                                }
                            }
                        }
                    }
                }
            }

            GlassCard {
                Layout.fillWidth: true
                implicitHeight: 220

                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 13
                    anchors.rightMargin: 13
                    anchors.topMargin: 12
                    anchors.bottomMargin: 10
                    spacing: 7

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "SOUND ENHANCEMENT"
                            color: window.mainText
                            font.pixelSize: 9
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1.05
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: "Live controls"
                            color: window.mutedText
                            font.pixelSize: 8
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 15
                        rowSpacing: 4

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Bass"; color: "#e9deef"; font.pixelSize: 9 }
                                Item { Layout.fillWidth: true }
                                Text { text: soundly.bass.toFixed(1); color: "#d4b5ec"; font.pixelSize: 9 }
                            }
                            GlassSlider {
                                id: bassSlider
                                Layout.fillWidth: true
                                from: 0; to: 10
                                value: soundly.bass
                                onMoved: soundly.bass = value
                            }
                            Binding { target: bassSlider; property: "value"; value: soundly.bass; when: !bassSlider.pressed }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Clarity"; color: "#e9deef"; font.pixelSize: 9 }
                                Item { Layout.fillWidth: true }
                                Text { text: soundly.clarity.toFixed(1); color: "#d4b5ec"; font.pixelSize: 9 }
                            }
                            GlassSlider {
                                id: claritySlider
                                Layout.fillWidth: true
                                from: 0; to: 10
                                value: soundly.clarity
                                onMoved: soundly.clarity = value
                            }
                            Binding { target: claritySlider; property: "value"; value: soundly.clarity; when: !claritySlider.pressed }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Stereo width"; color: "#e9deef"; font.pixelSize: 9 }
                                Item { Layout.fillWidth: true }
                                Text { text: soundly.width.toFixed(1); color: "#d4b5ec"; font.pixelSize: 9 }
                            }
                            GlassSlider {
                                id: widthSlider
                                Layout.fillWidth: true
                                from: 0; to: 10
                                value: soundly.width
                                onMoved: soundly.width = value
                            }
                            Binding { target: widthSlider; property: "value"; value: soundly.width; when: !widthSlider.pressed }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Ambience"; color: "#e9deef"; font.pixelSize: 9 }
                                Item { Layout.fillWidth: true }
                                Text { text: soundly.ambience.toFixed(1); color: "#d4b5ec"; font.pixelSize: 9 }
                            }
                            GlassSlider {
                                id: ambienceSlider
                                Layout.fillWidth: true
                                from: 0; to: 10
                                value: soundly.ambience
                                onMoved: soundly.ambience = value
                            }
                            Binding { target: ambienceSlider; property: "value"; value: soundly.ambience; when: !ambienceSlider.pressed }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Leveling"; color: "#e9deef"; font.pixelSize: 9 }
                                Item { Layout.fillWidth: true }
                                Text { text: soundly.leveling.toFixed(1); color: "#d4b5ec"; font.pixelSize: 9 }
                            }
                            GlassSlider {
                                id: levelingSlider
                                Layout.fillWidth: true
                                from: 0; to: 10
                                value: soundly.leveling
                                onMoved: soundly.leveling = value
                            }
                            Binding { target: levelingSlider; property: "value"; value: soundly.leveling; when: !levelingSlider.pressed }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Dynamic boost"; color: "#e9deef"; font.pixelSize: 9 }
                                Item { Layout.fillWidth: true }
                                Text { text: soundly.dynamicBoost.toFixed(1); color: "#d4b5ec"; font.pixelSize: 9 }
                            }
                            GlassSlider {
                                id: dynamicSlider
                                Layout.fillWidth: true
                                from: 0; to: 10
                                value: soundly.dynamicBoost
                                onMoved: soundly.dynamicBoost = value
                            }
                            Binding { target: dynamicSlider; property: "value"; value: soundly.dynamicBoost; when: !dynamicSlider.pressed }
                        }
                    }
                }
            }

            GlassCard {
                Layout.fillWidth: true
                implicitHeight: 78

                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 13
                    anchors.rightMargin: 13
                    anchors.topMargin: 10
                    anchors.bottomMargin: 8
                    spacing: 3

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "MASTER OUTPUT"
                            color: window.mainText
                            font.pixelSize: 9
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1.05
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: soundly.masterGain.toFixed(1) + " dB"
                            color: "#d9bced"
                            font.pixelSize: 10
                            font.weight: Font.DemiBold
                        }
                    }

                    GlassSlider {
                        id: masterSlider
                        Layout.fillWidth: true
                        from: -18
                        to: 6
                        value: soundly.masterGain
                        onMoved: soundly.masterGain = value
                    }
                    Binding {
                        target: masterSlider
                        property: "value"
                        value: soundly.masterGain
                        when: !masterSlider.pressed
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.bottomMargin: 2

                Text {
                    Layout.fillWidth: true
                    text: systemTrayAvailable
                        ? (soundly.active ? "Processing active · Close to keep running in tray" : "Close to tray · Audio engine is idle")
                        : "System tray unavailable · Closing exits Soundly"
                    color: window.mutedText
                    font.pixelSize: 8
                    elide: Text.ElideRight
                }

                Text {
                    text: soundly.active
                        ? soundly.sampleRate + " Hz"
                        : ""
                    color: "#c9b0d8"
                    font.pixelSize: 8
                }
            }
        }
    }
}
