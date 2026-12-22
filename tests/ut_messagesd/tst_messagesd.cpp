#include <QDir>
#include <QStandardPaths>
#include <QtTest>

#include <CommHistory/conversationmodel.h>
#include <CommHistory/groupmanager.h>
#include <CommHistory/singleeventmodel.h>

#include "constants.h"
#include "messageshandler.h"

// messagesd with a modem that the test controls: startSending records the message and returns hasModem
class TestHandler : public MessagesHandler {
public:
    bool hasModem = true;
    QStringList sentNumbers;
    QStringList sentTexts;

protected:
    bool startSending(const QString& number, const QString& text) override
    {
        if (!hasModem) {
            return false;
        }
        sentNumbers.append(number);
        sentTexts.append(text);
        return true;
    }
};

class TestMessagesd : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void incomingMessageGoesToConversationOfNumber();
    void incomingMessageFromNewNumber();
    void sentMessageGetsStatusFromModem();
    void failedMessage();
    void noModem();
    void oneMessageAtATime();
    void otherEventIsNotSent();

private:
    int addGroup(const QString& number);
    int addOutgoingMessage(int groupId, const QString& number, const QString& text);
    int eventStatus(int eventId);
    QList<CommHistory::Event> conversation(int groupId);
};

void TestMessagesd::initTestCase()
{
    // ctest sets XDG_DATA_HOME to the build folder; every run starts with an empty history
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    QVERIFY(dataDir.contains("ut_messagesd"));
    QDir(dataDir + "/commhistory").removeRecursively();
}

// Writes a conversation as glacier-messages does when the user starts one
int TestMessagesd::addGroup(const QString& number)
{
    CommHistory::GroupManager manager;
    CommHistory::Group group;
    group.setLocalUid(LOCAL_UID);
    group.setRecipients(CommHistory::Recipient(LOCAL_UID, number));
    group.setChatType(CommHistory::Group::ChatTypeP2P);
    if (!manager.addGroup(group)) {
        return -1;
    }
    return group.id();
}

// The event of DeclarativeGroupManager::createOutgoingMessageEvent
int TestMessagesd::addOutgoingMessage(int groupId, const QString& number, const QString& text)
{
    CommHistory::Event event;
    event.setType(CommHistory::Event::SMSEvent);
    event.setDirection(CommHistory::Event::Outbound);
    event.setIsRead(true);
    event.setGroupId(groupId);
    event.setLocalUid(LOCAL_UID);
    event.setRecipients(CommHistory::Recipient(LOCAL_UID, number));
    event.setFreeText(text);
    event.setStartTime(QDateTime::currentDateTime());
    event.setEndTime(event.startTime());
    event.setStatus(CommHistory::Event::TemporarilyFailedStatus);

    CommHistory::EventModel model;
    if (!model.addEvent(event)) {
        return -1;
    }
    return event.id();
}

int TestMessagesd::eventStatus(int eventId)
{
    CommHistory::SingleEventModel model;
    if (!model.getEventById(eventId)) {
        return -100;
    }
    return model.event().status();
}

QList<CommHistory::Event> TestMessagesd::conversation(int groupId)
{
    QList<CommHistory::Event> events;
    CommHistory::ConversationModel model;
    model.setQueryMode(CommHistory::EventModel::SyncQuery);
    if (model.getEvents(groupId)) {
        for (int i = 0; i < model.rowCount(); i++) {
            events.append(model.event(model.index(i, 0)));
        }
    }
    return events;
}

// A reply from +420777123456 lands in the conversation the user started with 777 123 456
void TestMessagesd::incomingMessageGoesToConversationOfNumber()
{
    TestHandler handler;
    // The app starts the conversation after messagesd loaded the groups
    int groupId = addGroup("777 123 456");
    QVERIFY(groupId >= 0);

    QVariantMap info;
    info.insert("Sender", "+420777123456");
    info.insert("SentTime", QDateTime::currentDateTime());
    handler.onIncomingMessage("Hello back", info);

    QList<CommHistory::Event> events = conversation(groupId);
    QCOMPARE(events.size(), 1);
    QCOMPARE(events.at(0).freeText(), QString("Hello back"));
    QCOMPARE(events.at(0).direction(), CommHistory::Event::Inbound);
    QCOMPARE(events.at(0).localUid(), LOCAL_UID);

    CommHistory::GroupManager groups;
    QVERIFY(groups.getGroups());
    CommHistory::GroupObject* group = groups.findGroup(LOCAL_UID, "+420777123456");
    QVERIFY(group);
    QCOMPARE(group->id(), groupId);
}

void TestMessagesd::incomingMessageFromNewNumber()
{
    TestHandler handler;
    QVariantMap info;
    info.insert("Sender", "+38591203849");
    info.insert("SentTime", QDateTime::currentDateTime());
    handler.onIncomingMessage("First message", info);

    CommHistory::GroupManager groups;
    QVERIFY(groups.getGroups());
    CommHistory::GroupObject* group = groups.findGroup(LOCAL_UID, "+38591203849");
    QVERIFY(group);
    QCOMPARE(conversation(group->id()).size(), 1);
}

void TestMessagesd::sentMessageGetsStatusFromModem()
{
    TestHandler handler;
    int groupId = addGroup("+4477009304498");
    int eventId = addOutgoingMessage(groupId, "+4477009304498", "See you");
    QVERIFY(eventId >= 0);

    handler.sendMessage(eventId, "See you");
    QCOMPARE(handler.sentNumbers, QStringList() << "+4477009304498");
    QCOMPARE(handler.sentTexts, QStringList() << "See you");
    QCOMPARE(eventStatus(eventId), int(CommHistory::Event::SendingStatus));

    handler.onSendMessageComplete(true, "/phonesim/message_1");
    QCOMPARE(eventStatus(eventId), int(CommHistory::Event::SendingStatus));
    // The state of another message changes nothing
    handler.onMessageStateChanged("/phonesim/message_9", "sent");
    QCOMPARE(eventStatus(eventId), int(CommHistory::Event::SendingStatus));
    handler.onMessageStateChanged("/phonesim/message_1", "pending");
    QCOMPARE(eventStatus(eventId), int(CommHistory::Event::SendingStatus));
    handler.onMessageStateChanged("/phonesim/message_1", "sent");
    QCOMPARE(eventStatus(eventId), int(CommHistory::Event::SentStatus));
}

void TestMessagesd::failedMessage()
{
    TestHandler handler;
    int groupId = addGroup("+4477009304498");
    int refused = addOutgoingMessage(groupId, "+4477009304498", "Refused");
    int failed = addOutgoingMessage(groupId, "+4477009304498", "Failed");

    // oFono refuses the SendMessage call
    handler.sendMessage(refused, "Refused");
    handler.onSendMessageComplete(false, QString());
    QCOMPARE(eventStatus(refused), int(CommHistory::Event::TemporarilyFailedStatus));

    // oFono takes it, then the network refuses it
    handler.sendMessage(failed, "Failed");
    handler.onSendMessageComplete(true, "/phonesim/message_2");
    handler.onMessageStateChanged("/phonesim/message_2", "failed");
    QCOMPARE(eventStatus(failed), int(CommHistory::Event::TemporarilyFailedStatus));
}

void TestMessagesd::noModem()
{
    TestHandler handler;
    handler.hasModem = false;
    int groupId = addGroup("+353877179542");
    int eventId = addOutgoingMessage(groupId, "+353877179542", "No network");

    handler.sendMessage(eventId, "No network");
    QCOMPARE(eventStatus(eventId), int(CommHistory::Event::TemporarilyFailedStatus));
}

// QOfono does not say which SendMessage call an answer belongs to: the second message waits for the first answer
void TestMessagesd::oneMessageAtATime()
{
    TestHandler handler;
    int groupId = addGroup("+2547129913596");
    int first = addOutgoingMessage(groupId, "+2547129913596", "One");
    int second = addOutgoingMessage(groupId, "+2547129913596", "Two");

    handler.sendMessage(first, "One");
    handler.sendMessage(second, "Two");
    QCOMPARE(handler.sentTexts, QStringList() << "One");
    QCOMPARE(eventStatus(second), int(CommHistory::Event::SendingStatus));

    handler.onSendMessageComplete(true, "/phonesim/message_3");
    QCOMPARE(handler.sentTexts, QStringList() << "One" << "Two");
    handler.onSendMessageComplete(true, "/phonesim/message_4");
    handler.onMessageStateChanged("/phonesim/message_4", "sent");
    handler.onMessageStateChanged("/phonesim/message_3", "sent");
    QCOMPARE(eventStatus(first), int(CommHistory::Event::SentStatus));
    QCOMPARE(eventStatus(second), int(CommHistory::Event::SentStatus));
}

// An id from another history (the UI test of the app has its own) must not send a message of this one
void TestMessagesd::otherEventIsNotSent()
{
    TestHandler handler;
    int groupId = addGroup("+420987654321");
    int eventId = addOutgoingMessage(groupId, "+420987654321", "Mine");

    handler.sendMessage(eventId, "Another text");
    handler.sendMessage(eventId + 1000, "Mine");
    QVERIFY(handler.sentTexts.isEmpty());
    QCOMPARE(eventStatus(eventId), int(CommHistory::Event::TemporarilyFailedStatus));

    // A message that was sent already is not sent again
    handler.sendMessage(eventId, "Mine");
    handler.onSendMessageComplete(true, "/phonesim/message_5");
    handler.onMessageStateChanged("/phonesim/message_5", "sent");
    handler.sendMessage(eventId, "Mine");
    QCOMPARE(handler.sentTexts, QStringList() << "Mine");
}

QTEST_GUILESS_MAIN(TestMessagesd)
#include "tst_messagesd.moc"
