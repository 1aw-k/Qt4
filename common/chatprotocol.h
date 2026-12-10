#ifndef CHATPROTOCOL_H
#define CHATPROTOCOL_H

#include <QByteArray>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QTime>

namespace ChatProtocol {

const int MaxMessageBytes = 64 * 1024;

inline QByteArray encode(const QJsonObject &message)
{
    return QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n';
}

inline QList<QJsonObject> takeMessages(QByteArray &buffer,
                                       const QByteArray &chunk = QByteArray(),
                                       QString *error = nullptr)
{
    buffer.append(chunk);
    QList<QJsonObject> messages;

    int newlineIndex = -1;
    while ((newlineIndex = buffer.indexOf('\n')) >= 0) {
        QByteArray line = buffer.left(newlineIndex).trimmed();
        buffer.remove(0, newlineIndex + 1);

        if (line.isEmpty())
            continue;

        if (line.size() > MaxMessageBytes) {
            if (error)
                *error = QStringLiteral("单条消息超过 64 KB，已丢弃");
            continue;
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            if (error) {
                *error = QStringLiteral("JSON 解析失败：第 %1 字节，%2")
                             .arg(parseError.offset)
                             .arg(parseError.errorString());
            }
            continue;
        }

        messages.append(document.object());
    }

    if (buffer.size() > MaxMessageBytes) {
        if (error)
            *error = QStringLiteral("接收缓冲区超过 64 KB，已清空");
        buffer.clear();
    }

    return messages;
}

inline QString currentTime()
{
    return QTime::currentTime().toString(QStringLiteral("HH:mm:ss"));
}

inline QString currentDateTime()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}

} // namespace ChatProtocol

#endif // CHATPROTOCOL_H
