// SPDX-License-Identifier: BSD-3-Clause
#include <QTest>
#include <QTranslator>

class UtTranslations : public QObject {
    Q_OBJECT
private slots:
    void czech_data();
    void czech();
};

void UtTranslations::czech_data()
{
    QTest::addColumn<QString>("context");
    QTest::addColumn<QString>("source");
    QTest::addColumn<QString>("translation");

    QTest::newRow("To field") << "ConversationPage" << "Name or phone number"
                              << QString::fromUtf8("Jméno nebo telefonní číslo");
}

void UtTranslations::czech()
{
    QFETCH(QString, context);
    QFETCH(QString, source);
    QFETCH(QString, translation);

    QTranslator translator;
    QVERIFY(translator.load(QStringLiteral(TRANSLATIONS_DIR "/glacier-messages_cs.qm")));
    QCOMPARE(translator.translate(context.toUtf8().constData(), source.toUtf8().constData()), translation);
}

QTEST_GUILESS_MAIN(UtTranslations)

#include "ut_translations.moc"
