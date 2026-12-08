/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2022 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents
import MuseScore.Playback

StyledDialogView {
    id: root

    title: qsTrc("playback", "Get more sounds")

    contentWidth: 760
    contentHeight: 600

    GetMoreSoundsModel {
        id: model
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        StyledTextLabel {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            text: qsTrc("playback", "Harris Studio comes with GeneralUser GS (the default) and MuseScore General. These free SoundFonts can be downloaded from their official pages. The buttons open the page in your web browser. Harris Studio itself stays offline.")
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 8
            model: model.items

            delegate: Rectangle {
                id: row
                required property var modelData
                width: list.width
                height: rowColumn.implicitHeight + 20
                radius: 6
                color: ui.theme.backgroundSecondaryColor

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 12

                    ColumnLayout {
                        id: rowColumn
                        Layout.fillWidth: true
                        spacing: 3

                        StyledTextLabel {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignLeft
                            font: ui.theme.bodyBoldFont
                            text: row.modelData.name
                        }

                        StyledTextLabel {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignLeft
                            wrapMode: Text.WordWrap
                            text: row.modelData.description
                        }

                        StyledTextLabel {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignLeft
                            wrapMode: Text.WordWrap
                            opacity: 0.75
                            text: qsTrc("playback", "Size: %1. License: %2").arg(row.modelData.size).arg(row.modelData.license)
                        }
                    }

                    FlatButton {
                        Layout.alignment: Qt.AlignVCenter
                        text: qsTrc("playback", "Open download page")
                        onClicked: model.openDownloadPage(row.modelData.index)
                    }
                }
            }
        }

        StyledTextLabel {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            text: qsTrc("playback", "Already have a SoundFont file (.sf2 or .sf3)? Add it here. It is copied into the SoundFonts folder and appears in Mixer > Sound.")
        }

        StyledTextLabel {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            visible: model.statusText !== ""
            font: ui.theme.bodyBoldFont
            text: model.statusText
        }

        RowLayout {
            Layout.fillWidth: true

            FlatButton {
                text: qsTrc("playback", "Add a SoundFont...")
                onClicked: model.addSoundFont()
            }

            Item {
                Layout.fillWidth: true
            }

            FlatButton {
                text: qsTrc("playback", "Close")
                accentButton: true
                onClicked: root.hide()
            }
        }
    }
}
