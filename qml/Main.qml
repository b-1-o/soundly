import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 1080
    height: 790
    minimumWidth: 900
    minimumHeight: 680
    visible: true
    title: "Soundly"
    color: "#0b0b0e"

    property color panel: "#15151b"
    property color panelSoft: "#1b1b23"
    property color accent: "#c5a4e8"
    property color muted: "#92909d"

    background: Rectangle {
        color: window.color
        Rectangle {
            width: 460; height: 460; radius: 230
            color: "#241a31"; opacity: 0.23
            x: parent.width - width * 0.72; y: -height * 0.58
        }
    }

    header: Rectangle {
        height: 76; color: "#101015"; border.color: "#25242c"
        RowLayout {
            anchors.fill: parent; anchors.leftMargin: 30; anchors.rightMargin: 30; spacing: 16
            Rectangle {
                width: 34; height: 34; radius: 11; color: "#30233d"
                Text { anchors.centerIn: parent; text: "S"; color: window.accent; font.pixelSize: 19; font.bold: true }
            }
            ColumnLayout {
                spacing: 0
                Text { text: "SOUNDLY"; color: "#f4f0f8"; font.pixelSize: 18; font.weight: Font.DemiBold; font.letterSpacing: 2.2 }
                Text { text: "SYSTEM AUDIO ENHANCER"; color: window.muted; font.pixelSize: 9; font.letterSpacing: 1.4 }
            }
            Item { Layout.fillWidth: true }
            Rectangle {
                radius: 12; color: soundly.active ? "#16281f" : "#232229"
                border.color: soundly.active ? "#315c43" : "#393740"
                implicitWidth: statusLabel.implicitWidth + 24; implicitHeight: 34
                Row {
                    anchors.centerIn: parent; spacing: 8
                    Rectangle { width: 7; height: 7; radius: 4; anchors.verticalCenter: parent.verticalCenter; color: soundly.active ? "#79d69b" : "#777480" }
                    Text { id: statusLabel; text: soundly.active ? "ENGINE ACTIVE" : "ENGINE IDLE"; color: soundly.active ? "#9ee3b5" : "#aaa7b2"; font.pixelSize: 10; font.weight: Font.DemiBold; font.letterSpacing: 1 }
                }
            }
        }
    }

    ScrollView {
        anchors.fill: parent; clip: true; contentWidth: availableWidth
        ColumnLayout {
            anchors.left: parent.left; anchors.right: parent.right
            anchors.leftMargin: 28; anchors.rightMargin: 28
            spacing: 18

            RowLayout {
                Layout.fillWidth: true; Layout.topMargin: 22
                ColumnLayout {
                    spacing: 4
                    Text { text: "Make every sound"; color: "#f5f1f7"; font.pixelSize: 27; font.weight: Font.DemiBold }
                    Text { text: "Shape your audio, your way."; color: window.muted; font.pixelSize: 13 }
                }
                Item { Layout.fillWidth: true }
                Button {
                    text: soundly.active ? "Turn processing off" : "Enable Soundly"
                    onClicked: soundly.toggle()
                    contentItem: Text {
                        text: parent.text; color: "#17131c"; font.pixelSize: 12; font.weight: Font.DemiBold
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle { radius: 12; color: window.accent; implicitWidth: 164; implicitHeight: 42 }
                }
            }

            Rectangle {
                Layout.fillWidth: true; radius: 18; color: window.panel; border.color: "#292832"; implicitHeight: 104
                RowLayout {
                    anchors.fill: parent; anchors.margins: 20; spacing: 18
                    ColumnLayout {
                        spacing: 5
                        Text { text: "OUTPUT DEVICE"; color: window.muted; font.pixelSize: 9; font.weight: Font.DemiBold; font.letterSpacing: 1.5 }
                        Text { text: soundly.outputDevice; color: "#f0edf4"; font.pixelSize: 14; font.weight: Font.Medium }
                        Text { text: "Native PipeWire virtual sink"; color: window.muted; font.pixelSize: 10 }
                    }
                    Item { Layout.fillWidth: true }
                    Rectangle { width: 1; Layout.fillHeight: true; color: "#302e38" }
                    ColumnLayout {
                        spacing: 5
                        Text { text: "ACTIVE PRESET"; color: window.muted; font.pixelSize: 9; font.weight: Font.DemiBold; font.letterSpacing: 1.5 }
                        ComboBox {
                            id: presetBox
                            model: ["Balanced", "Enhanced", "Music", "Spatial", "Bass", "Gaming", "Cinema"]
                            currentIndex: Math.max(0, model.indexOf(soundly.preset))
                            onActivated: soundly.applyPreset(currentText)
                            implicitWidth: 150; palette.text: "#f0edf4"
                            background: Rectangle { color: window.panelSoft; border.color: "#383541"; radius: 9 }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                radius: 14
                color: window.panel
                border.color: "#292832"
                implicitHeight: 66
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 18
                    anchors.rightMargin: 18
                    spacing: 18
                    ColumnLayout {
                        spacing: 3
                        Text { text: "DSP RATE"; color: window.muted; font.pixelSize: 8; font.weight: Font.DemiBold; font.letterSpacing: 1.2 }
                        Text { text: soundly.active ? soundly.sampleRate + " Hz" : "—"; color: "#eee8f4"; font.pixelSize: 13; font.weight: Font.DemiBold }
                    }
                    Rectangle { width: 1; height: 30; color: "#302e38" }
                    ColumnLayout {
                        spacing: 3
                        Text { text: "OUTPUT RATE"; color: window.muted; font.pixelSize: 8; font.weight: Font.DemiBold; font.letterSpacing: 1.2 }
                        Text { text: soundly.active ? soundly.outputSampleRate + " Hz" : "—"; color: "#eee8f4"; font.pixelSize: 13; font.weight: Font.DemiBold }
                    }
                    Rectangle { width: 1; height: 30; color: "#302e38" }
                    ColumnLayout {
                        spacing: 3
                        Text { text: "UNDERRUN FRAMES"; color: window.muted; font.pixelSize: 8; font.weight: Font.DemiBold; font.letterSpacing: 1.2 }
                        Text { text: soundly.underrunFrames.toString(); color: soundly.underrunFrames > 0 ? "#e5b277" : "#eee8f4"; font.pixelSize: 13; font.weight: Font.DemiBold }
                    }
                    Rectangle { width: 1; height: 30; color: "#302e38" }
                    ColumnLayout {
                        spacing: 3
                        Text { text: "OVERRUN FRAMES"; color: window.muted; font.pixelSize: 8; font.weight: Font.DemiBold; font.letterSpacing: 1.2 }
                        Text { text: soundly.overrunFrames.toString(); color: soundly.overrunFrames > 0 ? "#e5b277" : "#eee8f4"; font.pixelSize: 13; font.weight: Font.DemiBold }
                    }
                    Rectangle { width: 1; height: 30; color: "#302e38" }
                    ColumnLayout {
                        spacing: 3
                        Text { text: "BUFFER STARVATIONS"; color: window.muted; font.pixelSize: 8; font.weight: Font.DemiBold; font.letterSpacing: 1.2 }
                        Text { text: soundly.bufferStarvationEvents.toString(); color: soundly.bufferStarvationEvents > 0 ? "#e5b277" : "#eee8f4"; font.pixelSize: 13; font.weight: Font.DemiBold }
                    }
                    Item { Layout.fillWidth: true }
                }
            }

            RowLayout {
                Layout.fillWidth: true; spacing: 18
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredWidth: 1; Layout.preferredHeight: 330
                    radius: 18; color: window.panel; border.color: "#292832"
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 20; spacing: 12
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "10-BAND EQUALIZER"; color: "#f3eff7"; font.pixelSize: 12; font.weight: Font.DemiBold; font.letterSpacing: 1.1 }
                            Item { Layout.fillWidth: true }
                            Text { text: "±12 dB"; color: window.muted; font.pixelSize: 10 }
                        }
                        RowLayout {
                            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 10
                            Repeater {
                                model: 10
                                delegate: ColumnLayout {
                                    required property int index
                                    Layout.fillWidth: true; Layout.fillHeight: true; spacing: 7
                                    Text { text: soundly.eqBands[index].toFixed(1); color: "#bba2d3"; font.pixelSize: 9; Layout.alignment: Qt.AlignHCenter }
                                    Slider {
                                        id: eqSlider
                                        Layout.fillHeight: true; Layout.alignment: Qt.AlignHCenter
                                        orientation: Qt.Vertical; from: -12; to: 12
                                        value: soundly.eqBands[index]
                                        onMoved: soundly.setEqBand(index, value)
                                        implicitWidth: 24
                                    }
                                    Binding { target: eqSlider; property: "value"; value: soundly.eqBands[index]; when: !eqSlider.pressed }
                                    Text {
                                        text: ["62", "116", "214", "397", "735", "1.3k", "2.5k", "4.7k", "8.6k", "16k"][index]
                                        color: window.muted; font.pixelSize: 8; Layout.alignment: Qt.AlignHCenter
                                    }
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 292; Layout.preferredHeight: 330
                    radius: 18; color: window.panel; border.color: "#292832"
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 20; spacing: 16
                        Text { text: "MASTER OUTPUT"; color: "#f3eff7"; font.pixelSize: 12; font.weight: Font.DemiBold; font.letterSpacing: 1.1 }
                        Text { text: soundly.masterGain.toFixed(1) + " dB"; color: window.accent; font.pixelSize: 27; font.weight: Font.DemiBold }
                        Slider {
                            id: masterSlider
                            Layout.fillWidth: true; from: -18; to: 6
                            value: soundly.masterGain
                            onMoved: soundly.masterGain = value
                        }
                        Binding { target: masterSlider; property: "value"; value: soundly.masterGain; when: !masterSlider.pressed }
                        Text { text: "Output headroom"; color: window.muted; font.pixelSize: 10 }
                        Rectangle { Layout.fillWidth: true; height: 1; color: "#302e38" }
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "Peak limiter"; color: "#e8e3ed"; font.pixelSize: 12 }
                            Item { Layout.fillWidth: true }
                            Rectangle {
                                radius: 8; color: "#1c3025"; implicitWidth: 58; implicitHeight: 24
                                Text { anchors.centerIn: parent; text: "ACTIVE"; color: "#9ee3b5"; font.pixelSize: 9; font.weight: Font.Bold }
                            }
                        }
                        Text {
                            Layout.fillWidth: true
                            text: "A final peak-control stage keeps the output below clipping."
                            color: window.muted; font.pixelSize: 10; wrapMode: Text.WordWrap
                        }
                        Item { Layout.fillHeight: true }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true; radius: 18; color: window.panel; border.color: "#292832"; implicitHeight: 280
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 20; spacing: 16
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "SOUND ENHANCEMENT"; color: "#f3eff7"; font.pixelSize: 12; font.weight: Font.DemiBold; font.letterSpacing: 1.1 }
                        Item { Layout.fillWidth: true }
                        Text { text: "Adjust in real time"; color: window.muted; font.pixelSize: 10 }
                    }
                    GridLayout {
                        Layout.fillWidth: true; columns: 3; columnSpacing: 24; rowSpacing: 12
                        ColumnLayout {
                            Layout.fillWidth: true
                            Text { text: "BASS BOOST"; color: "#e9e4ee"; font.pixelSize: 10; font.weight: Font.DemiBold }
                            Text { text: soundly.bass.toFixed(1); color: window.accent; font.pixelSize: 19 }
                            Slider { id: bassSlider; Layout.fillWidth: true; from: 0; to: 10; value: soundly.bass; onMoved: soundly.bass = value }
                            Binding { target: bassSlider; property: "value"; value: soundly.bass; when: !bassSlider.pressed }
                            Text { text: "90 Hz emphasis"; color: window.muted; font.pixelSize: 9 }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            Text { text: "CLARITY"; color: "#e9e4ee"; font.pixelSize: 10; font.weight: Font.DemiBold }
                            Text { text: soundly.clarity.toFixed(1); color: window.accent; font.pixelSize: 19 }
                            Slider { id: claritySlider; Layout.fillWidth: true; from: 0; to: 10; value: soundly.clarity; onMoved: soundly.clarity = value }
                            Binding { target: claritySlider; property: "value"; value: soundly.clarity; when: !claritySlider.pressed }
                            Text { text: "Harmonic detail"; color: window.muted; font.pixelSize: 9 }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            Text { text: "AMBIENCE"; color: "#e9e4ee"; font.pixelSize: 10; font.weight: Font.DemiBold }
                            Text { text: soundly.ambience.toFixed(1); color: window.accent; font.pixelSize: 19 }
                            Slider { id: ambienceSlider; Layout.fillWidth: true; from: 0; to: 10; value: soundly.ambience; onMoved: soundly.ambience = value }
                            Binding { target: ambienceSlider; property: "value"; value: soundly.ambience; when: !ambienceSlider.pressed }
                            Text { text: "Stereo room effect"; color: window.muted; font.pixelSize: 9 }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            Text { text: "STEREO WIDTH"; color: "#e9e4ee"; font.pixelSize: 10; font.weight: Font.DemiBold }
                            Text { text: soundly.width.toFixed(1); color: window.accent; font.pixelSize: 19 }
                            Slider { id: widthSlider; Layout.fillWidth: true; from: 0; to: 10; value: soundly.width; onMoved: soundly.width = value }
                            Binding { target: widthSlider; property: "value"; value: soundly.width; when: !widthSlider.pressed }
                            Text { text: "Mid / Side widening"; color: window.muted; font.pixelSize: 9 }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            Text { text: "VOLUME LEVELING"; color: "#e9e4ee"; font.pixelSize: 10; font.weight: Font.DemiBold }
                            Text { text: soundly.leveling.toFixed(1); color: window.accent; font.pixelSize: 19 }
                            Slider { id: levelingSlider; Layout.fillWidth: true; from: 0; to: 10; value: soundly.leveling; onMoved: soundly.leveling = value }
                            Binding { target: levelingSlider; property: "value"; value: soundly.leveling; when: !levelingSlider.pressed }
                            Text { text: "Adaptive loudness"; color: window.muted; font.pixelSize: 9 }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            Text { text: "DYNAMIC BOOST"; color: "#e9e4ee"; font.pixelSize: 10; font.weight: Font.DemiBold }
                            Text { text: soundly.dynamicBoost.toFixed(1); color: window.accent; font.pixelSize: 19 }
                            Slider { id: dynamicSlider; Layout.fillWidth: true; from: 0; to: 10; value: soundly.dynamicBoost; onMoved: soundly.dynamicBoost = value }
                            Binding { target: dynamicSlider; property: "value"; value: soundly.dynamicBoost; when: !dynamicSlider.pressed }
                            Text { text: "Level boost + peak control"; color: window.muted; font.pixelSize: 9 }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true; radius: 12; color: "#17141c"; border.color: "#332a3c"; implicitHeight: 54
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 16; anchors.rightMargin: 16; spacing: 10
                    Rectangle { width: 7; height: 7; radius: 4; color: soundly.active ? "#7bd49b" : "#8b8793" }
                    Text { Layout.fillWidth: true; text: soundly.status; color: "#c4bdcd"; font.pixelSize: 10; elide: Text.ElideRight }
                }
            }

            Text {
                Layout.fillWidth: true; Layout.bottomMargin: 24
                text: "SOUNDLY 0.2.0  ·  BUILT FOR LINUX BY B1O"
                color: "#65616c"; font.pixelSize: 9; horizontalAlignment: Text.AlignHCenter; font.letterSpacing: 1.2
            }
        }
    }
}
