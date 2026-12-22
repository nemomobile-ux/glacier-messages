/* Copyright (C) 2023 Chupligin Sergey <neochapay@gmail.com>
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

#include <QDBusConnection>
#include <QDebug>

#include "constants.h"
#include "messageshandler.h"
#include <CommHistory/singleeventmodel.h>
#include <notification.h>

MessagesHandler::MessagesHandler(QObject* parent)
    : QObject(parent)
    , m_ofonoManager(new QOfonoManager(this))
    , m_commhistoryEventModel(new CommHistory::EventModel(this))
    , m_groupManager(new CommHistory::GroupManager(this))
    , m_sendingEventId(-1)
{
    if (!m_groupManager->getGroups()) {
        qFatal() << "Can't load CommHistory::GroupManager";
    }
    connect(m_ofonoManager, &QOfonoManager::modemsChanged, this,
        &MessagesHandler::onModemsChanged);
    onModemsChanged(m_ofonoManager->modems());

    // The state of every oFono message: the path tells which message it is
    QDBusConnection::systemBus().connect("org.ofono", QString(), "org.ofono.Message", "PropertyChanged", this,
        SLOT(onMessagePropertyChanged(QString, QDBusVariant, QDBusMessage)));
}

void MessagesHandler::onModemsChanged(const QStringList& modems)
{
    qDeleteAll(m_messageManagers);
    m_messageManagers.clear();

    foreach (QString modem, modems) {
        QOfonoMessageManager* manager = new QOfonoMessageManager(this);
        manager->setModemPath(modem);
        connect(manager, &QOfonoMessageManager::incomingMessage, this,
            &MessagesHandler::onIncomingMessage);
        connect(manager, &QOfonoMessageManager::sendMessageComplete, this,
            &MessagesHandler::onSendMessageComplete);
        m_messageManagers.append(manager);
    }
}

int MessagesHandler::getGroupId(const QString& sender)
{
    CommHistory::GroupObject* existing = m_groupManager->findGroup(LOCAL_UID, sender);
    if (!existing) {
        // The app may have started the conversation a moment ago
        m_groupManager->getGroups();
        existing = m_groupManager->findGroup(LOCAL_UID, sender);
    }
    if (existing) {
        return existing->id();
    }

    CommHistory::Group group;
    group.setLocalUid(LOCAL_UID);
    group.setRecipients(CommHistory::Recipient(LOCAL_UID, sender));
    group.setChatType(CommHistory::Group::ChatTypeP2P);
    group.setChatName(sender);

    if (m_groupManager->addGroup(group)) {
        qDebug() << "New GROUP ID is " << group.id();
        return group.id();
    }

    return -1;
}

void MessagesHandler::onIncomingMessage(const QString& message, const QVariantMap& info)
{
    QString sender = info.value("Sender").toString();

    int groupId = getGroupId(sender);
    if (groupId < 0) {
        return;
    }

    CommHistory::Event event;
    event.setType(CommHistory::Event::SMSEvent);
    event.setIsRead(false);
    event.setDirection(CommHistory::Event::Inbound);
    event.setStatus(CommHistory::Event::ReceivedStatus);
    event.setLocalUid(LOCAL_UID);
    event.setRecipients(CommHistory::Recipient(LOCAL_UID, sender));
    event.setFreeText(message.trimmed());
    event.setStartTime(info.value("SentTime").toDateTime());
    event.setEndTime(QDateTime::currentDateTime());
    event.setGroupId(groupId);

    if (m_commhistoryEventModel->addEvent(event)) {
        Notification newMessageNotification;
        newMessageNotification.setAppName(tr("Messages"));
        newMessageNotification.setSummary(sender);
        newMessageNotification.setBody(message);
        newMessageNotification.setIcon("/usr/share/glacier-messages/glacier-messages.png");
        newMessageNotification.setUrgency(Notification::Urgency::Normal);
        newMessageNotification.setTimestamp(QDateTime::currentDateTimeUtc());
        newMessageNotification.setHintValue("x-nemo-display-on", true);
        newMessageNotification.setHintValue("x-nemo-priority", 120);

        QVariantList remoteActions;
        remoteActions.append(Notification::remoteAction("default",
            QString(),
            MESSAGING_SERVICE_NAME,
            "/",
            MESSAGING_INTERFACE,
            START_CONVERSATION_METHOD,
            QVariantList() << LOCAL_UID
                           << sender
                           << true));

        newMessageNotification.setRemoteActions(remoteActions);
        newMessageNotification.publish();
    } else {
        qWarning() << "Can`t save event";
    }
}

void MessagesHandler::sendMessage(int eventId, const QString& text)
{
    CommHistory::SingleEventModel model;
    if (!model.getEventById(eventId)) {
        qWarning() << "No message with the id" << eventId;
        return;
    }

    CommHistory::Event event = model.event();
    // A new message stays temporarily failed until it is handed to the modem, so that it can be sent again
    if (event.type() != CommHistory::Event::SMSEvent || event.direction() != CommHistory::Event::Outbound
        || event.status() != CommHistory::Event::TemporarilyFailedStatus || event.freeText() != text) {
        qWarning() << "The event" << eventId << "is not an SMS waiting to be sent";
        return;
    }

    setEventStatus(eventId, CommHistory::Event::SendingStatus);
    m_queue.append(event);
    sendNext();
}

void MessagesHandler::sendNext()
{
    while (m_sendingEventId < 0 && !m_queue.isEmpty()) {
        CommHistory::Event event = m_queue.takeFirst();
        if (startSending(event.recipients().value(0).remoteUid(), event.freeText())) {
            m_sendingEventId = event.id();
        } else {
            qWarning() << "No modem can send the message" << event.id();
            setEventStatus(event.id(), CommHistory::Event::TemporarilyFailedStatus);
        }
    }
}

bool MessagesHandler::startSending(const QString& number, const QString& text)
{
    foreach (QOfonoMessageManager* manager, m_messageManagers) {
        if (manager->isValid()) {
            manager->sendMessage(number, text);
            return true;
        }
    }
    return false;
}

void MessagesHandler::onSendMessageComplete(bool success, const QString& path)
{
    int eventId = m_sendingEventId;
    m_sendingEventId = -1;
    if (eventId >= 0) {
        if (success) {
            m_messagePaths.insert(path, eventId);
        } else {
            qWarning() << "The modem did not take the message" << eventId;
            setEventStatus(eventId, CommHistory::Event::TemporarilyFailedStatus);
        }
    }
    sendNext();
}

void MessagesHandler::onMessagePropertyChanged(const QString& name, const QDBusVariant& value,
    const QDBusMessage& message)
{
    if (name == "State") {
        onMessageStateChanged(message.path(), value.variant().toString());
    }
}

void MessagesHandler::onMessageStateChanged(const QString& path, const QString& state)
{
    if (!m_messagePaths.contains(path)) {
        return;
    }

    // oFono reports delivery only to its history plugins, so "sent" is the last state here
    if (state == "sent") {
        setEventStatus(m_messagePaths.take(path), CommHistory::Event::SentStatus);
    } else if (state == "failed") {
        setEventStatus(m_messagePaths.take(path), CommHistory::Event::TemporarilyFailedStatus);
    }
}

void MessagesHandler::setEventStatus(int eventId, CommHistory::Event::EventStatus status)
{
    CommHistory::SingleEventModel model;
    if (!model.getEventById(eventId)) {
        qWarning() << "No message with the id" << eventId;
        return;
    }

    CommHistory::Event event = model.event();
    event.setStatus(status);
    if (!model.modifyEvent(event)) {
        qWarning() << "Cannot set the status of the message" << eventId;
    }
}
