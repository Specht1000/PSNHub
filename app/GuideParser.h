#pragma once
#include <QString>
#include <QVariantMap>

// Turns a PowerPyx trophy-guide page into plain reading blocks for the in-app reader
// (the device has no browser). Output: {title, blocks: [{kind: h|p|li, text, trophy}]}.
namespace GuideParser {
QVariantMap parse(const QString &html);
QString decodeEntities(const QString &text);
}
