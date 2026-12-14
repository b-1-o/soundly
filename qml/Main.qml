import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 520
    height: 700
    minimumWidth: 440
    minimumHeight: 570
    visible: true
    title: "Soundly"
    color: "#0b0a0f"

    property color panel: "#15131b"
    property color panelRaised: "#1c1924"
    property color borderColor: "#2d2936"
    property color accent: "#c6a0e8"
    property color textMain: "#f4eff8"
    property color textMuted: "#96909f"

    header: Rectangle {
        implicitHeight: 68
        color: "#100e15"
        border.color: window.borderColor

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            spacing: 12

            Rectangle {
                width: 34
                height: 34
                radius: 11
                color: "#30223d"
                Text {
                    anchors.centerIn: parent
                    text: "S"
                    color: window.accent
                    font.pixelSize: 19
                    font.weight: Font.Bold
                }
            }

            ColumnLayout {
                spacing: 1
                Text {
                    text: "SOUNDLY"
                    color: window.textMain
                    font.pixelSize: 16
                    font.weight: Font.DemiBold
                    font.letterSpacing: 2
                }
                Text {
                    text: "SYSTEM AUDIO"
                    color: window.textMuted
                    font.pixelSize: 9
                    font.letterSpacing: 1.4
                }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                radius: 9
                color: soundly.active ? "#211a2b" : "#211f25"
                border.color: soundly.active ? "#664b80" : "#393540"
                implicitWidth: stateLabel.implicitWidth + 20
                implicitHeight: 30

                Row {
                    anchors.centerIn: parent
                    spacing: 7
                    Rectangle {
                        width: 7
                        height: 7
                        radius: 4
                        anchors.verticalCenter: parent.verticalCenter
                        color: soundly.active ? "#c6a0e8" : "#77717e"
                    }
                    Text {
                        id: stateLabel
                        text: soundly.active ? "ACTIVE" : "OFF"
                        color: soundly.active ? "#ddc6f1" : "#aaa4b0"
                        font.pixelSize: 9
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1
                    }
                }
            }

            Button {
                implicitWidth: 92
                implicitHeight: 34
                text: soundly.active ? "Disable" : "Enable"
                onClicked: soundly.toggle()

                contentItem: Text {
                    text: parent.text
                    color: "#17111f"
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    radius: 10
                    color: window.accent
                }
            }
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
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            anchors.topMargin: 14
            anchors.bottomMargin: 14
            spacing: 12

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 76
                radius: 14
                color: window.panel
                border.color: window.borderColor

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 15
                    anchors.rightMargin: 15
                    spacing: 12

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        Text {
                            text: "OUTPUT DEVICE"
                            color: window.textMuted
                            font.pixelSize: 9
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1.2
                        }
                        Text {
                            Layout.fillWidth: true
                            text: soundly.outputDevice
                            color: window.textMain
                            font.pixelSize: 12
                            font.weight: Font.Medium
                            elide: Text.ElideRight
                        }
                        Text {
                            text: "Native PipeWire processing"
                            color: window.textMuted
                            font.pixelSize: 9
                        }
                    }

                    Rectangle {
                        width: 1
                        height: 40
                        color: window.borderColor
                    }

                    ColumnLayout {
                        Layout.preferredWidth: 174
                        spacing: 4
                        Text {
                            text: "SOUND PROFILE"
                            color: window.textMuted
                            font.pixelSize: 9
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1.2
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
                            implicitHeight: 34
                            palette.text: window.textMain
                            background: Rectangle {
                                color: window.panelRaised
                                border.color: "#403849"
                                radius: 9
                            }
                            contentItem: Text {
                                leftPadding: 10
                                rightPadding: 26
                                text: presetBox.displayText
                                color: window.textMain
                                font.pixelSize: 11
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                            }
                            indicator: Text {
                                text: "⌄"
                                color: window.textMuted
                                font.pixelSize: 15
                                anchors.right: parent.right
                                anchors.rightMargin: 10
                                anchors.verticalCenter: parent.verticalCenter
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 214
                radius: 14
                color: window.panel
                border.color: window.borderColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "10-BAND EQUALIZER"
                            color: window.textMain
                            font.pixelSize: 10
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: "±12 dB"
                            color: window.textMuted
                            font.pixelSize: 9
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 4

                        Repeater {
                            model: 10
                            delegate: ColumnLayout {
                                required property int index
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                spacing: 3

                                Text {
                                    text: soundly.eqBands[index].toFixed(1)
                                    color: window.accent
                                    font.pixelSize: 8
                                    Layout.alignment: Qt.AlignHCenter
                                }

                                Slider {
                                    id: eqSlider
                                    Layout.fillHeight: true
                                    Layout.alignment: Qt.AlignHCenter
                                    orientation: Qt.Vertical
                                    from: -12
                                    to: 12
                                    stepSize: 0.5
                                    value: soundly.eqBands[index]
                                    implicitWidth: 22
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
                                    color: window.textMuted
                                    font.pixelSize: 7
                                    Layout.alignment: Qt.AlignHCenter
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 250
                radius: 14
                color: window.panel
                border.color: window.borderColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "SOUND ENHANCEMENT"
                            color: window.textMain
                            font.pixelSize: 10
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: "Live controls"
                            color: window.textMuted
                            font.pixelSize: 9
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 18
                        rowSpacing: 8

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Bass"; color: "#e7dced"; font.pixelSize: 10 }
                                Item { Layout.fillWidth: true }
                                Text { text: soundly.bass.toFixed(1); color: window.accent; font.pixelSize: 10 }
                            }
                            Slider {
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
                            spacing: 1
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Clarity"; color: "#e7dced"; font.pixelSize: 10 }
                                Item { Layout.fillWidth: true }
                                Text { text: soundly.clarity.toFixed(1); color: window.accent; font.pixelSize: 10 }
                            }
                            Slider {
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
                            spacing: 1
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Stereo width"; color: "#e7dced"; font.pixelSize: 10 }
                                Item { Layout.fillWidth: true }
                                Text { text: soundly.width.toFixed(1); color: window.accent; font.pixelSize: 10 }
                            }
                            Slider {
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
                            spacing: 1
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Ambience"; color: "#e7dced"; font.pixelSize: 10 }
                                Item { Layout.fillWidth: true }
                                Text { text: soundly.ambience.toFixed(1); color: window.accent; font.pixelSize: 10 }
                            }
                            Slider {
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
                            spacing: 1
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Leveling"; color: "#e7dced"; font.pixelSize: 10 }
                                Item { Layout.fillWidth: true }
                                Text { text: soundly.leveling.toFixed(1); color: window.accent; font.pixelSize: 10 }
                            }
                            Slider {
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
                            spacing: 1
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Dynamic boost"; color: "#e7dced"; font.pixelSize: 10 }
                                Item { Layout.fillWidth: true }
                                Text { text: soundly.dynamicBoost.toFixed(1); color: window.accent; font.pixelSize: 10 }
                            }
                            Slider {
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

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 92
                radius: 14
                color: window.panel
                border.color: window.borderColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 5

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "MASTER OUTPUT"
                            color: window.textMain
                            font.pixelSize: 10
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: soundly.masterGain.toFixed(1) + " dB"
                            color: window.accent
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                        }
                    }

                    Slider {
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
                    text: soundly.active
                        ? soundly.sampleRate + " Hz · output " + soundly.outputSampleRate + " Hz · " +
                          soundly.underrunFrames + " underruns"
                        : soundly.status
                    color: window.textMuted
                    font.pixelSize: 9
                    elide: Text.ElideRight
                }
                Text {
                    text: soundly.active && soundly.bufferStarvationEvents > 0
                        ? soundly.bufferStarvationEvents + " buffer events"
                        : ""
                    color: soundly.bufferStarvationEvents > 0 ? "#d5a26c" : window.textMuted
                    font.pixelSize: 9
                }
            }
        }
    }
}
