import QtQuick
import QtTest
import org.nemomobile.commhistory
import "../../src/qml/components"

// Runs with the stand-in of the commhistory constants in imports
Item {
    id: root
    width: 400
    height: 800

    // Replaces the application window
    Item {
        id: app
        function formatMessageTime(time) { return "12:00" }
    }

    ListModel {
        id: messages
    }

    MessagesView {
        id: view
        anchors.fill: parent
        model: messages
    }

    TestCase {
        name: "MessagesView"
        when: windowShown

        // The text of a message is the only Text item with this text
        function findText(item, text) {
            if (item.text === text) {
                return item
            }
            for (let i = 0; i < item.children.length; i++) {
                const found = findText(item.children[i], text)
                if (found) {
                    return found
                }
            }
            return null
        }

        // The view is turned upside down: the newest message, the first row, is at the bottom
        function test_sides() {
            messages.append({ direction: CommHistory.Outbound, freeText: "sent", endTime: new Date(), status: 0 })
            messages.append({ direction: CommHistory.Inbound, freeText: "received", endTime: new Date(), status: 0 })
            wait(100)
            const sent = findText(view, "sent")
            const received = findText(view, "received")
            verify(sent)
            verify(received)
            const sentCenter = sent.mapToItem(root, sent.width / 2, sent.height / 2)
            const receivedCenter = received.mapToItem(root, received.width / 2, received.height / 2)
            verify(sentCenter.x > root.width / 2, "sent message at x " + sentCenter.x)
            verify(receivedCenter.x < root.width / 2, "received message at x " + receivedCenter.x)
            verify(sentCenter.y > receivedCenter.y, "the newest message is below")
        }

        function findIcon(item) {
            if (item.source !== undefined && String(item.source).startsWith("image://theme/check")) {
                return item
            }
            for (let i = 0; i < item.children.length; i++) {
                const found = findIcon(item.children[i])
                if (found) {
                    return found
                }
            }
            return null
        }

        // The delivered check mark stands next to the time, inside the bubble
        function test_status_icon() {
            messages.clear()
            messages.append({ direction: CommHistory.Outbound, freeText: "Hi", endTime: new Date(),
                              status: CommHistory.DeliveredStatus })
            wait(100)
            const time = findText(view, "12:00")
            const icon = findIcon(view)
            verify(time)
            verify(icon)
            verify(icon.visible)
            const timeBox = time.mapToItem(root, 0, 0, time.paintedWidth, time.paintedHeight)
            const iconBox = icon.mapToItem(root, 0, 0, icon.width, icon.height)
            const bubble = icon.parent
            const bubbleBox = bubble.mapToItem(root, 0, 0, bubble.width, bubble.height)
            const apart = iconBox.x >= timeBox.x + timeBox.width || iconBox.x + iconBox.width <= timeBox.x
                    || iconBox.y >= timeBox.y + timeBox.height || iconBox.y + iconBox.height <= timeBox.y
            verify(apart, "icon " + JSON.stringify(iconBox) + " covers the time " + JSON.stringify(timeBox))
            verify(iconBox.x >= bubbleBox.x && iconBox.x + iconBox.width <= bubbleBox.x + bubbleBox.width,
                   "icon " + JSON.stringify(iconBox) + " outside the bubble " + JSON.stringify(bubbleBox))
        }

        // Words are not broken in the middle
        function test_wrap() {
            messages.clear()
            const text = "That is a long message to test how the bubble wraps its text at word boundaries only"
            messages.append({ direction: CommHistory.Inbound, freeText: text, endTime: new Date(), status: 0 })
            wait(100)
            const item = findText(view, text)
            verify(item)
            compare(item.wrapMode, Text.Wrap)
            verify(item.lineCount > 1)
        }
    }
}
