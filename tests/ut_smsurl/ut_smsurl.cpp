#include <QTest>

#include "smsurl.h"

class UtSmsUrl : public QObject {
    Q_OBJECT
private slots:
    void parse_data();
    void parse();
};

void UtSmsUrl::parse_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<bool>("valid");
    QTest::addColumn<QString>("number");
    QTest::addColumn<QString>("body");

    QTest::newRow("number") << "sms:+12345" << true << "+12345" << "";
    QTest::newRow("body") << "sms:+12345?body=Hello%20there" << true << "+12345" << "Hello there";
    QTest::newRow("body with a plus and an ampersand") << "sms:+12345?body=1%2B1%20%26%202" << true << "+12345"
                                                        << "1+1 & 2";
    QTest::newRow("other fields") << "sms:+12345?subject=x&body=Hi" << true << "+12345" << "Hi";
    QTest::newRow("visual separators") << "sms:+1-201-555.0123" << true << "+12015550123" << "";
    QTest::newRow("spaces, percent-encoded") << "sms:+420%20777%20123%20456" << true << "+420777123456" << "";
    QTest::newRow("two numbers") << "sms:+12345,+67890?body=Hi" << true << "+12345" << "Hi";
    QTest::newRow("parameters") << "sms:+12345;phone-context=example.com" << true << "+12345" << "";
    QTest::newRow("no number") << "sms:?body=Hi" << true << "" << "Hi";
    QTest::newRow("upper case scheme") << "SMS:112" << true << "112" << "";
    QTest::newRow("other scheme") << "tel:+12345" << false << "" << "";
    QTest::newRow("no scheme") << "+12345" << false << "" << "";
    QTest::newRow("option") << "-p" << false << "" << "";
    QTest::newRow("letters") << "sms:FLOWERS" << false << "" << "";
}

void UtSmsUrl::parse()
{
    QFETCH(QString, url);
    QFETCH(bool, valid);
    QFETCH(QString, number);
    QFETCH(QString, body);

    QString parsedNumber;
    QString parsedBody;
    QCOMPARE(parseSmsUrl(url, &parsedNumber, &parsedBody), valid);
    QCOMPARE(parsedNumber, number);
    QCOMPARE(parsedBody, body);
}

QTEST_APPLESS_MAIN(UtSmsUrl)

#include "ut_smsurl.moc"
