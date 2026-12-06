// The mini training simulator window: the work cell in Qt Quick 3D, the overhead camera view, and the jog and
// gripper controls. "cellScene" (scene.CellScene) has the meshes, "panel" (app.Panel) the robot state, the blocks
// and the actions.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick3D
import QtQuick3D.Helpers
import MiniTrainingSim

ApplicationWindow {
    id: window
    width: 1280
    height: 800
    visible: true
    title: "Robot Raconteur Mini Training Simulator (UR5e)"

    // The scene, shared by the main view and the camera view
    Node {
        id: sceneRoot

        DirectionalLight {
            eulerRotation: Qt.vector3d(-55, 30, 0)
            brightness: 1.0
            ambientColor: Qt.rgba(0.45, 0.45, 0.48, 1.0)
        }
        DirectionalLight {
            eulerRotation: Qt.vector3d(-35, -150, 0)
            brightness: 0.35
        }

        Node {
            // The work cell: Z up, meters
            eulerRotation.x: -90

            Repeater3D {
                model: cellScene.parts
                delegate: Model {
                    geometry: CellGeometry { mesh: modelData.mesh }
                    position: modelData.position
                    rotation: modelData.rotation
                    scale: modelData.scale
                    materials: PrincipledMaterial {
                        baseColor: modelData.color
                        roughness: 0.85
                        metalness: 0.1
                        cullMode: Material.NoCulling
                    }
                }
            }

            Repeater3D {
                model: panel.blocks
                delegate: Model {
                    source: "#Cube"
                    position: modelData.position
                    rotation: modelData.rotation
                    scale: Qt.vector3d(modelData.size / 100, modelData.size / 100, modelData.size / 100)
                    materials: PrincipledMaterial {
                        baseColor: modelData.color
                        roughness: 0.9
                    }
                }
            }

            // Place target outline: [x, y, length x, length y] bars
            Repeater3D {
                model: panel.placeTargetBars
                delegate: Model {
                    source: "#Cube"
                    position: Qt.vector3d(modelData[0], modelData[1], 0.001)
                    scale: Qt.vector3d(modelData[2] / 100, modelData[3] / 100, 0.00002)
                    materials: PrincipledMaterial { baseColor: "#1f6feb"; lighting: PrincipledMaterial.NoLighting }
                }
            }

            // Floor under the table legs
            Model {
                source: "#Rectangle"
                position: Qt.vector3d(0.35, 0, -0.74)
                scale: Qt.vector3d(0.05, 0.05, 1)
                materials: PrincipledMaterial { baseColor: "#a9b0b9"; roughness: 1.0; cullMode: Material.NoCulling }
            }

            PerspectiveCamera {
                id: captureCamera
                position: panel.cameraPosition
                rotation: panel.cameraRotation
                fieldOfView: panel.cameraFieldOfView
                clipNear: 0.02
                clipFar: 10
            }
        }

        Node {
            id: orbitOrigin
            position: Qt.vector3d(0.35, 0.15, 0.0)
            eulerRotation: Qt.vector3d(-25, 48, 0)
            PerspectiveCamera {
                id: viewCamera
                z: 2.0
                fieldOfView: 45
                clipNear: 0.02
                clipFar: 100
            }
        }
    }

    component JogButton: Button {
        property int joint
        property int dir
        implicitWidth: 36
        text: dir < 0 ? "−" : "+"
        Timer {
            id: repeatTimer
            interval: 150
            repeat: true
            onTriggered: panel.jog(joint, dir)
        }
        onPressed: { panel.jog(joint, dir); repeatTimer.start() }
        onReleased: { repeatTimer.stop(); panel.jogStop() }
        onCanceled: { repeatTimer.stop(); panel.jogStop() }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            View3D {
                id: view
                anchors.fill: parent
                importScene: sceneRoot
                camera: viewCamera
                environment: SceneEnvironment {
                    clearColor: "#e9edf2"
                    backgroundMode: SceneEnvironment.Color
                    antialiasingMode: SceneEnvironment.MSAA
                    antialiasingQuality: SceneEnvironment.High
                }
            }
            OrbitCameraController {
                anchors.fill: parent
                origin: orbitOrigin
                camera: viewCamera
            }

            Column {
                x: 12
                y: 12
                spacing: 4
                Label {
                    text: panel.state.status
                    font.bold: true
                }
                Label { text: "Mode: " + panel.state.mode + (panel.state.enabled ? "" : "  (disabled)") }
                Label { text: "TCP: " + panel.state.tcp }
                Label { text: "Gripper: " + panel.state.gripper }
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: 12
                visible: panel.notice !== ""
                text: panel.notice
                color: "white"
                padding: 8
                background: Rectangle { color: "#c0392b"; radius: 4 }
            }

            // The overhead camera. This view also renders the images the camera service sends.
            Rectangle {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 12
                width: 322
                height: 242 + cameraLabel.height
                color: "white"
                border.color: "#8a8f96"
                Item {
                    x: 1
                    y: 1
                    width: 320
                    height: 240
                    clip: true
                    View3D {
                        id: captureView
                        objectName: "captureView"
                        width: panel.cameraWidth
                        height: panel.cameraHeight
                        scale: 320 / width
                        transformOrigin: Item.TopLeft
                        importScene: sceneRoot
                        camera: captureCamera
                        environment: SceneEnvironment {
                            clearColor: "#8a8f96"
                            backgroundMode: SceneEnvironment.Color
                            antialiasingMode: SceneEnvironment.MSAA
                            antialiasingQuality: SceneEnvironment.High
                        }
                    }
                }
                Label {
                    id: cameraLabel
                    anchors.bottom: parent.bottom
                    x: 6
                    text: "Camera"
                    font.pixelSize: 12
                }
            }
        }

        Pane {
            Layout.preferredWidth: 360
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 10

                GridLayout {
                    columns: 5
                    columnSpacing: 6
                    rowSpacing: 4
                    Repeater {
                        model: 6
                        delegate: Label {
                            required property int index
                            Layout.row: index
                            Layout.column: 0
                            text: ["Base", "Shoulder", "Elbow", "Wrist 1", "Wrist 2", "Wrist 3"][index]
                        }
                    }
                    Repeater {
                        model: 6
                        delegate: JogButton {
                            required property int index
                            Layout.row: index
                            Layout.column: 1
                            joint: index
                            dir: -1
                        }
                    }
                    Repeater {
                        model: 6
                        delegate: Rectangle {
                            required property int index
                            Layout.row: index
                            Layout.column: 2
                            Layout.fillWidth: true
                            implicitHeight: 6
                            radius: 3
                            color: "#d5dae1"
                            Rectangle {
                                width: 4
                                height: 14
                                radius: 2
                                anchors.verticalCenter: parent.verticalCenter
                                x: Math.max(0, Math.min(1, panel.state.fractions[index])) * (parent.width - width)
                                color: "#1f6feb"
                            }
                        }
                    }
                    Repeater {
                        model: 6
                        delegate: JogButton {
                            required property int index
                            Layout.row: index
                            Layout.column: 3
                            joint: index
                            dir: 1
                        }
                    }
                    Repeater {
                        model: 6
                        delegate: Label {
                            required property int index
                            Layout.row: index
                            Layout.column: 4
                            Layout.preferredWidth: 56
                            horizontalAlignment: Text.AlignRight
                            text: panel.state.degrees[index]
                        }
                    }
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: 6
                    Button {
                        text: panel.state.gripperClosed ? "Gripper off" : "Gripper on"
                        onClicked: panel.toggleGripper()
                    }
                    Button {
                        text: "Halt"
                        onClicked: panel.halt()
                    }
                    Button {
                        text: panel.state.enabled ? "Disable" : "Enable"
                        onClicked: panel.toggleEnable()
                    }
                    Button {
                        text: "Reset scene"
                        onClicked: panel.resetScene()
                    }
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    color: "#555"
                    text: "Hold a jog button to move a joint (the robot switches from halt to jog mode). " +
                          "Drag the view to rotate it, scroll to zoom."
                }

                Item { Layout.fillHeight: true }
            }
        }
    }
}
