/* Copyright (C) 2018-2023 Chupligin Sergey <neochapay@gmail.com>
 * Copyright (C) 2012 John Brooks <john.brooks@dereferenced.net>
 * Copyright (C) 2011 Robin Burchell <robin+nemo@viroteck.net>
 *
 * You may use this file under the terms of the BSD license as follows:
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *   * Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 *   * Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in
 *     the documentation and/or other materials provided with the
 *     distribution.
 *   * Neither the name of Nemo Mobile nor the names of its contributors
 *     may be used to endorse or promote products derived from this
 *     software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

import QtQuick
import QtQuick.Controls

import Nemo
import Nemo.Controls

import org.nemomobile.commhistory 1.0
import org.nemomobile.contacts 1.0

import "../components"

/* ConversationPage has two states, depending on if it has an active
 * conversation or not. This is determined by whether the channel property
 * is set. If unset, this is the new conversation page, and some elements
 * are different. */
Page {
    id: conversationPage

    property var group: null
    property Person person: app.personByPhoneNumber(group ? group.remoteUids[0] : targetEditor.text)
    // The account and the number of a new conversation
    property string localUid: app.phoneAccount
    property string remoteUid: ""
    property alias messageText: textArea.text
    // The dialer opens tel: links on its dial pad, where the user confirms the call
    readonly property string callUrl: group ? "tel:" + group.remoteUids[0].replace(/\s/g, "") : ""

    headerTools:  HeaderToolsLayout {
        id: hTools
        title: person ? person.displayLabel : (group ? group.remoteUids[0] : remoteUid)
        // A contact with several numbers: which of them the conversation uses
        subtitle: group && person && person.phoneDetails.length > 1 ? numberLabel(group.remoteUids[0]) : ""
        showBackButton: true;

        tools: [
            ToolButton {
                id: callButton
                iconSource: "image://theme/phone"
                visible: group != null
                onClicked: Qt.openUrlExternally(callUrl)
            }
        ]
    }

    Component.onCompleted: {
        markAsRead()
    }

    Column {
        id: targetArea
        width: parent.width-Theme.itemSpacingLarge*2

        anchors{
            top: parent.top
            topMargin: Theme.itemSpacingLarge
            left: parent.left
            leftMargin: Theme.itemSpacingLarge
        }

        visible: group === null

        TextField {
            id: targetEditor
            width: parent.width
            text: remoteUid
            inputMethodHints: Qt.ImhNoAutoUppercase
            placeholderText: qsTr("Name or phone number")
        }

        // The contact of the number in the To field
        Label {
            id: targetName
            leftPadding: targetEditor.leftPadding
            text: person ? person.displayLabel : ""
            visible: person !== null
        }

        // Contacts whose name or number contains the text of the To field, one row per number
        ListView {
            id: contactSuggestions
            width: parent.width
            height: Math.min(contentHeight, 3 * Theme.itemHeightLarge)
            clip: true
            visible: person === null && targetEditor.activeFocus && targetEditor.text.length > 0

            model: PeopleModel {
                filterType: PeopleModel.FilterNone
                filterPattern: contactSuggestions.visible ? targetEditor.text : ""
                requiredProperty: PeopleModel.PhoneNumberRequired
                searchableProperty: PeopleModel.PhoneNumberSearchable
            }

            delegate: Column {
                id: suggestion
                width: contactSuggestions.width

                property string name: model.displayLabel
                property var phoneDetails: model.person.phoneDetails
                // The rows of the numbers, for the test steps
                property alias numbers: numberRepeater

                Repeater {
                    id: numberRepeater
                    model: suggestion.phoneDetails

                    ListViewItemWithActions {
                        width: suggestion.width
                        height: Theme.itemHeightLarge
                        label: suggestion.name
                        description: numberType(modelData) === "" ? modelData.number
                                                                   : numberType(modelData) + ": " + modelData.number
                        icon: "image://theme/user"
                        showNext: false
                        onClicked: targetEditor.text = modelData.number
                    }
                }
            }
        }
    }

    CommConversationModel {
        id: conversationModel
        useBackgroundThread: true
        groupId: group ? group.id : -1
    }

    MessagesView {
        id: messagesView
        anchors {
            top: targetArea.visible ? targetArea.bottom :  parent.top
            bottom: textArea.top
            left: parent.left;
            right: parent.right
            topMargin: 10;
            bottomMargin: 10
            leftMargin: 5;
            rightMargin: 5
        }

        model: conversationModel
    }

    ChatTextInput {
        id: textArea
        anchors.bottom: parent.bottom
        width: parent.width

        onSendMessage: {
            var number = group ? group.remoteUids[0] : targetEditor.text
            var messageText = text
            if (messageText.length < 1 || number.length < 1) {
                return
            }

            // Group id -1: the manager finds the group of the number or creates it. messagesd sends the saved message.
            groupManager.createOutgoingMessageEvent(group ? group.id : -1, group ? group.localUid : localUid, number,
                                                    messageText, function(eventId) {
                if (eventId < 0) {
                    console.warn("Cannot save the message to " + number)
                    return
                }
                messagesDaemon.sendMessage(eventId, messageText)
            })
            clear()
        }
    }

    Connections {
        target: groupManager

        function onGroupAdded(){ _updateGroup() }
        function onGroupUpdated() { _updateGroup() }
    }

    function _updateGroup() {
        if (group === null)
            group = groupManager.findGroup(localUid, targetEditor.text)
    }

    // Mobile, Home or Work, as the address book has it; empty for a number without a type
    function numberType(phoneDetail) {
        if (phoneDetail.subTypes.indexOf(Person.PhoneSubTypeMobile) >= 0) {
            return qsTr("Mobile")
        }
        if (phoneDetail.label === Person.HomeLabel) {
            return qsTr("Home")
        }
        if (phoneDetail.label === Person.WorkLabel) {
            return qsTr("Work")
        }
        return ""
    }

    // "Home: +46 8 555 012 34": the number of the contact as the address book has it, with its type
    function numberLabel(number) {
        const digits = number.replace(/[^+0-9]/g, "")
        for (let i = 0; i < person.phoneDetails.length; i++) {
            const detail = person.phoneDetails[i]
            if (detail.number.replace(/[^+0-9]/g, "") === digits) {
                return numberType(detail) === "" ? detail.number : numberType(detail) + ": " + detail.number
            }
        }
        return number
    }

    function markAsRead() {
        if (!Qt.application.active) {
            return
        }

        if (group && group.unreadMessages > 0) {
            group.markAsRead()
        }
    }
}

