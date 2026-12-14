/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Harris Studio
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

import QtQuick

import Muse.Ui
import Muse.UiComponents
import MuseScore.Preferences

// Harris Studio: the switch for the local remote-control (MCP) server. Off by default.
BaseSection {
    id: root

    title: qsTrc("preferences", "AI assistants and scripts")

    required property GeneralPreferencesModel model

    rowSpacing: 16

    CheckBox {
        id: checkbox

        width: parent.width

        text: qsTrc("preferences", "Allow AI assistants and scripts to control Harris Studio (this computer only)")
        checked: root.model.remoteControlEnabled

        navigation.name: "RemoteControlMcpCheckBox"
        navigation.panel: root.navigation

        onClicked: {
            root.model.remoteControlEnabled = !root.model.remoteControlEnabled
        }
    }

    StyledTextLabel {
        width: parent.width

        text: qsTrc("preferences", "When this is on, Harris Studio runs a remote-control server (MCP) at %1 so AI assistants and your own scripts can open and save scores, enter notes and start playback. It only answers programs on this computer, never the network or the internet. It starts and stops as soon as you change this switch.").arg(root.model.remoteControlUrl)

        horizontalAlignment: Qt.AlignLeft
        wrapMode: Text.WordWrap
    }

    StyledTextLabel {
        width: parent.width

        visible: root.model.remoteControlEnvOverride !== ""
        text: root.model.remoteControlEnvOverride === "1"
              ? qsTrc("preferences", "Right now the server is forced on by HARRIS_STUDIO_REMOTE_CONTROL=1, so this switch has no effect until Harris Studio is started without it.")
              : qsTrc("preferences", "Right now the server is forced off by HARRIS_STUDIO_REMOTE_CONTROL=0, so this switch has no effect until Harris Studio is started without it.")

        horizontalAlignment: Qt.AlignLeft
        wrapMode: Text.WordWrap
    }
}
