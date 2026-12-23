/* Copyright (C) 2018 Chupligin Sergey <neochapay@gmail.com>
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
import QtQuick.Window

import Nemo.DBus 2.0

import Nemo
import Nemo.Controls

import org.nemomobile.contacts 1.0
import org.nemomobile.commhistory 1.0

import "components"
import "pages"

ApplicationWindow {
    id: app

    CommGroupModel {
        id: groupModel
        manager: groupManager
    }

    CommGroupManager {
        id: groupManager
        useBackgroundThread: true
    }

    PeopleModel {
        id: peopleModel
        // The contacts cache keeps the numbers of all contacts then, so personByPhoneNumber finds them at once
        requiredProperty: PeopleModel.PhoneNumberRequired
    }

    // The contact of a phone number, or null. libcontacts compares the numbers, so +420 777 123 456 and 777123456
    // find the same contact. A binding that calls it updates when the number of contacts changes.
    function personByPhoneNumber(phoneNumber) {
        if (peopleModel.count === 0 || !phoneNumber) {
            return null
        }
        return peopleModel.personByPhoneNumber(phoneNumber, false)
    }

    CommHistoryService {
        id: commHistory

        inboxObserved: !app.minimized && pageStack.depth === 1
        observedGroups: {
            if (app.minimized)
                return [ ]

            var c = [ ]
            try {
                if (pageStack.currentItem && pageStack.currentItem.group)
                    c.push(pageStack.currentItem.group)
            } catch (e) {
            }

            return c
        }
    }

    // messagesd sends the SMS through oFono and sets the status of the message
    DBusInterface {
        id: messagesDaemon
        service: "org.glacier.messagesd"
        path: "/"
        iface: "org.glacier.messagesd"

        function sendMessage(eventId, text) {
            typedCall("sendMessage", [ { "type": "i", "value": eventId }, { "type": "s", "value": text } ])
        }

        Component.onCompleted: typedCall("defaultAccount", [], function(account) { app.phoneAccount = account })
    }

    // The account of a new conversation, one per modem: libcommhistory compares phone numbers and finds their contacts
    // only for ring/tel accounts. messagesd names the account of its first modem; account0 is the one without a modem.
    property string phoneAccount: "/org/freedesktop/Telepathy/Account/ring/tel/account0"

    // Without a group yet, the page starts a new conversation: the first message creates the group
    function showConversation(localUid, remoteUid, show)
    {
        var group = groupManager.findGroup(localUid, remoteUid)

        if (pageStack.depth > 1) {
            pageStack.clear();
        }

        if (!pageStack.currentItem) {
            pageStack.push(Qt.resolvedUrl("pages/ConversationListPage.qml"))
        }

        pageStack.push(Qt.resolvedUrl("pages/ConversationPage.qml"),
                       { group: group, localUid: localUid, remoteUid: remoteUid })

        app.raise()
    }

    // DBusAdaptor::startSMS and sms: links call it; the text of a link goes into the message field
    function startSMS(phoneNumber, text)
    {
        showConversation(phoneAccount, phoneNumber, true)
        if (text) {
            pageStack.currentItem.messageText = text
        }
    }

    function showGroupsList()
    {
        if (!pageStack.currentItem) {
            pageStack.push(Qt.resolvedUrl("pages/ConversationListPage.qml"))
        } else if (pageStack.depth > 1) {
            pageStack.pop(null, true)
        }
    }

    Component.onCompleted: {
        showGroupsList()
    }


    function formatMessageTime(t) {
        var currentDate = new Date().toJSON().slice(0, 10);
        var messageDate = Qt.formatDateTime(t, "yyyy-MM-dd");
        if (currentDate === messageDate) {
            return Qt.formatDateTime(t, "HH:mm")
        }

        return Qt.formatDateTime(t, "yyyy-MM-dd HH:mm")
    }
}

