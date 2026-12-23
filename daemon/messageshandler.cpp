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
#include <seasidecache.h>

MessagesHandler::MessagesHandler(QObject* parent)
    : QObject(parent)
    , m_ofonoManager(new QOfonoManager(this))
    , m_commhistoryEventModel(new CommHistory::EventModel(this))
    , m_groupManager(new CommHistory::GroupManager(this))
    , m_contactResolver(new CommHistory::ContactResolver(this))
    , m_sendingEventId(-1)
{
    if (!m_groupManager->getGroups()) {
        qFatal() << "Can't load CommHistory::GroupManager";
    }
    connect(m_ofonoManager, &QOfonoManager::modemsChanged, this,
        &MessagesHandler::onModemsChanged);
    onModemsChanged(m_ofonoManager->modems());

    // A contact may have been added since the last message from the same number
    m_contactResolver->setForceResolving(true);
    connect(m_contactResolver, &CommHistory::ContactResolver::finished, this, &MessagesHandler::onContactsResolved);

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

QString MessagesHandler::accountOfModem(const QString& modemPath)
{
    return RING_ACCOUNT_PREFIX + modemPath.section('/', -1);
}

QString MessagesHandler::defaultAccount() const
{
    if (m_messageManagers.isEmpty()) {
        return DEFAULT_ACCOUNT;
    }
    return accountOfModem(m_messageManagers.first()->modemPath());
}

int MessagesHandler::getGroupId(const QString& account, const QString& sender)
{
    CommHistory::GroupObject* existing = m_groupManager->findGroup(account, sender);
    if (!existing) {
        // The app may have started the conversation a moment ago
        m_groupManager->getGroups();
        existing = m_groupManager->findGroup(account, sender);
    }
    if (existing) {
        return existing->id();
    }

    CommHistory::Group group;
    group.setLocalUid(account);
    group.setRecipients(CommHistory::Recipient(account, sender));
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
    // The account of the modem that received the message, so that the reply goes out through the same SIM
    QOfonoMessageManager* manager = qobject_cast<QOfonoMessageManager*>(sender());
    receiveMessage(manager ? accountOfModem(manager->modemPath()) : DEFAULT_ACCOUNT, message, info);
}

void MessagesHandler::receiveMessage(const QString& account, const QString& message, const QVariantMap& info)
{
    QString sender = info.value("Sender").toString();

    int groupId = getGroupId(account, sender);
    if (groupId < 0) {
        return;
    }

    CommHistory::Event event;
    event.setType(CommHistory::Event::SMSEvent);
    event.setIsRead(false);
    event.setDirection(CommHistory::Event::Inbound);
    event.setStatus(CommHistory::Event::ReceivedStatus);
    event.setLocalUid(account);
    event.setRecipients(CommHistory::Recipient(account, sender));
    event.setFreeText(message.trimmed());
    event.setStartTime(info.value("SentTime").toDateTime());
    event.setEndTime(QDateTime::currentDateTime());
    event.setGroupId(groupId);

    if (m_commhistoryEventModel->addEvent(event)) {
        m_eventsToNotify.append(event);
        m_contactResolver->add(event.recipients());
    } else {
        qWarning() << "Can`t save event";
    }
}

void MessagesHandler::onContactsResolved()
{
    while (!m_eventsToNotify.isEmpty()) {
        CommHistory::Event event = m_eventsToNotify.takeFirst();
        CommHistory::Recipient sender = event.recipients().value(0);
        QString senderName = sender.contactName();
        if (senderName.isEmpty()) {
            senderName = sender.remoteUid();
        }

        Notification newMessageNotification;
        newMessageNotification.setAppName(tr("Messages"));
        newMessageNotification.setSummary(senderName);
        newMessageNotification.setBody(event.freeText());
        // The banner of glacier-home shows the app icon; the notification list shows the icon, the photo of the
        // contact, and the app icon when the contact has none
        newMessageNotification.setAppIcon("/usr/share/glacier-messages/glacier-messages.png");
        // The resolver loads only the name of the contact: the photo needs the avatar detail
        if (sender.contactId() > 0) {
            QContactFetchHint hint;
            hint.setDetailTypesHint(QList<QContactDetail::DetailType>() << QContactAvatar::Type);
            QContact contact = SeasideCache::manager()->contact(SeasideCache::apiId(sender.contactId()), hint);
            QUrl photo = SeasideCache::filteredAvatarUrl(contact);
            if (photo.isLocalFile()) {
                newMessageNotification.setIcon(photo.toLocalFile());
            }
        }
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
            QVariantList() << event.localUid()
                           << sender.remoteUid()
                           << true));

        newMessageNotification.setRemoteActions(remoteActions);
        publishNotification(&newMessageNotification);
    }
}

void MessagesHandler::publishNotification(Notification* notification)
{
    notification->publish();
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
        if (startSending(event.localUid(), event.recipients().value(0).remoteUid(), event.freeText())) {
            m_sendingEventId = event.id();
        } else {
            qWarning() << "No modem can send the message" << event.id();
            setEventStatus(event.id(), CommHistory::Event::TemporarilyFailedStatus);
        }
    }
}

bool MessagesHandler::startSending(const QString& account, const QString& number, const QString& text)
{
    QOfonoMessageManager* modem = nullptr;
    foreach (QOfonoMessageManager* manager, m_messageManagers) {
        if (!manager->isValid()) {
            continue;
        }
        if (accountOfModem(manager->modemPath()) == account) {
            modem = manager;
            break;
        }
        // A conversation of another modem or of the default account: the first modem sends it
        if (!modem) {
            modem = manager;
        }
    }
    if (!modem) {
        return false;
    }
    modem->sendMessage(number, text);
    return true;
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
