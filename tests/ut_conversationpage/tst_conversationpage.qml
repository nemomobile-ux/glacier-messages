// SPDX-FileCopyrightText: 2026 Nemo Mobile contributors
// SPDX-License-Identifier: BSD-3-Clause

import QtQuick
import QtTest

import Nemo

import "../../src/qml/pages"

// Runs with the stand-ins of commhistory and contacts in imports
Item {
    id: root
    width: 400
    height: 800

    // Replaces the application window
    Item {
        id: app
        property string phoneAccount: "/ril_0"
        function personByPhoneNumber(number) { return null }
    }

    ConversationPage {
        id: page
        anchors.fill: parent
    }

    TestCase {
        name: "ConversationPage"
        when: windowShown

        function findImage(item) {
            if (item.source !== undefined && item.source.toString().startsWith("image://theme/times")) {
                return item
            }
            for (let i = 0; i < item.children.length; i++) {
                const found = findImage(item.children[i])
                if (found) {
                    return found
                }
            }
            return null
        }

        // The cross on a recipient chip is a white theme icon: it asks for the text color, so it shows in a light
        // theme too
        function test_chipIconInTextColor() {
            page.recipients = [{name: "Oliver Smith", number: "+4477009304498"}]
            tryVerify(function() { return page.chips.count === 1 })
            const icon = findImage(page.chips.itemAt(0))
            verify(icon)
            compare(icon.source.toString(), "image://theme/times?" + Theme.textColor)
        }
    }
}
