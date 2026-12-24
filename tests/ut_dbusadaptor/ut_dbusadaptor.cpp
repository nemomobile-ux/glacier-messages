// SPDX-License-Identifier: BSD-3-Clause
#include <QQuickWindow>
#include <QTest>

#include "dbusadaptor.h"

// The window of the app: records the conversation that the adaptor opens
class Window : public QQuickWindow {
    Q_OBJECT
public:
    QString remoteUid;

    Q_INVOKABLE void showConversation(const QVariant& localUid, const QVariant& remoteUid, const QVariant& show)
    {
        Q_UNUSED(localUid);
        Q_UNUSED(show);
        this->remoteUid = remoteUid.toString();
    }
};

class UtDBusAdaptor : public QObject {
    Q_OBJECT
private slots:
    void startConversation_data();
    void startConversation();
};

void UtDBusAdaptor::startConversation_data()
{
    QTest::addColumn<bool>("show");

    QTest::newRow("messagesd") << true;
    QTest::newRow("commhistoryd") << false;
}

// A prestarted window is hidden; the notification tap must show it with the conversation
void UtDBusAdaptor::startConversation()
{
    QFETCH(bool, show);
    Window window;
    DBusAdaptor adaptor(&window);

    adaptor.startConversation("/org/freedesktop/Telepathy/Account/ring/tel/account0", "+447700900318", show);

    QCOMPARE(window.remoteUid, QString("+447700900318"));
    QVERIFY(window.isVisible());
}

QTEST_MAIN(UtDBusAdaptor)
#include "ut_dbusadaptor.moc"
