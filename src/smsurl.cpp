/*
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

#include "smsurl.h"

#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>

// An sms: link (RFC 5724): "sms:+1-201-555-0123?body=Hello%20there" gives the number "+12015550123" and the body
// "Hello there". Of several numbers ("sms:+123,+456") only the first one counts; the number may be empty
// ("sms:?body=Hello"). Returns false for other links and for numbers with other characters than digits, "*" and "#"
// after an optional "+".
bool parseSmsUrl(const QString& url, QString* number, QString* body)
{
    if (!url.startsWith(QLatin1String("sms:"), Qt::CaseInsensitive)) {
        return false;
    }
    QString recipients = url.mid(4).section(QLatin1Char('?'), 0, 0);
    QString query = url.mid(4).section(QLatin1Char('?'), 1);

    QString first = recipients.section(QLatin1Char(','), 0, 0).section(QLatin1Char(';'), 0, 0);
    first = QUrl::fromPercentEncoding(first.toUtf8());
    // The visual separators of RFC 3966, and spaces
    first.remove(QRegularExpression(QStringLiteral("[\\s().-]")));
    if (!first.isEmpty() && !QRegularExpression(QStringLiteral("^\\+?[0-9*#]+$")).match(first).hasMatch()) {
        return false;
    }

    *number = first;
    *body = QUrlQuery(query).queryItemValue(QStringLiteral("body"), QUrl::FullyDecoded);
    return true;
}
