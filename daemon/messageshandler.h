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

#ifndef MESSAGESHANDLER_H
#define MESSAGESHANDLER_H

#include <QDBusMessage>
#include <QDBusVariant>
#include <QHash>
#include <QObject>
#include <qofono-qt6/qofonomanager.h>
#include <qofono-qt6/qofonomessagemanager.h>

#include <CommHistory/contactresolver.h>
#include <CommHistory/event.h>
#include <CommHistory/eventmodel.h>
#include <CommHistory/groupmanager.h>

class Notification;

// Receives SMS from oFono into the message history, and sends the SMS that glacier-messages wrote into it.
// D-Bus: org.glacier.messagesd on the session bus, object /, method sendMessage(eventId, text).
class MessagesHandler : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.glacier.messagesd")
public:
    explicit MessagesHandler(QObject* parent = nullptr);

    // The account of the messages of the oFono modem modemPath
    static QString accountOfModem(const QString& modemPath);

public slots:
    // Sends the outbound SMS event eventId of the history. The text must be the text of the event: the app may use
    // another history database (its UI test does), and then the event id means another message here.
    Q_SCRIPTABLE void sendMessage(int eventId, const QString& text);
    // The account of a new conversation: the account of the first modem
    Q_SCRIPTABLE QString defaultAccount() const;

    // Saves an SMS that the modem of account received and shows a notification
    void receiveMessage(const QString& account, const QString& message, const QVariantMap& info);
    void onIncomingMessage(const QString& message, const QVariantMap& info);
    void onSendMessageComplete(bool success, const QString& path);
    void onMessageStateChanged(const QString& path, const QString& state);

protected:
    // Hands the SMS to the modem of account, or to another modem when that one is missing; false without a modem.
    // The unit test replaces it.
    virtual bool startSending(const QString& account, const QString& number, const QString& text);
    // Shows the notification of a received SMS. The unit test replaces it.
    virtual void publishNotification(Notification* notification);

private slots:
    void onModemsChanged(const QStringList& modems);
    void onMessagePropertyChanged(const QString& name, const QDBusVariant& value, const QDBusMessage& message);
    void onContactsResolved();

private:
    int getGroupId(const QString& account, const QString& sender);
    void setEventStatus(int eventId, CommHistory::Event::EventStatus status);
    void sendNext();

    QOfonoManager* m_ofonoManager;
    QList<QOfonoMessageManager*> m_messageManagers;
    CommHistory::EventModel* m_commhistoryEventModel;
    CommHistory::GroupManager* m_groupManager;
    // Received events wait here until the contact of the sender is known, so that the notification shows the name
    CommHistory::ContactResolver* m_contactResolver;
    QList<CommHistory::Event> m_eventsToNotify;

    // Events waiting for the modem. oFono answers SendMessage with the path of the message, but QOfono does not say
    // which call the answer belongs to, so one message is sent at a time.
    QList<CommHistory::Event> m_queue;
    int m_sendingEventId;
    // The oFono message path of each sent event, until oFono says it is sent or failed
    QHash<QString, int> m_messagePaths;
};

#endif // MESSAGESHANDLER_H
