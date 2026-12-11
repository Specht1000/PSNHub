#include "GuideParser.h"
#include <QRegularExpression>
#include <QVariantList>

namespace GuideParser {

QString decodeEntities(const QString &text) {
    static const QRegularExpression numeric(QStringLiteral("&#(x?)([0-9a-fA-F]+);"));
    QString out;
    qsizetype last = 0;
    auto it = numeric.globalMatch(text);
    while (it.hasNext()) {
        const auto m = it.next();
        out += text.mid(last, m.capturedStart() - last);
        bool ok = false;
        const uint code = m.captured(2).toUInt(&ok, m.captured(1).isEmpty() ? 10 : 16);
        if (ok && code > 0 && code < 0x110000) out += QString::fromUcs4(reinterpret_cast<const char32_t *>(&code), 1);
        last = m.capturedEnd();
    }
    out += text.mid(last);
    out.replace("&nbsp;", " ").replace("&quot;", "\"").replace("&lt;", "<").replace("&gt;", ">")
       .replace("&hellip;", "…").replace("&ndash;", "–").replace("&mdash;", "—").replace("&amp;", "&");
    return out;
}

static QString plain(const QString &fragment) {
    static const QRegularExpression tags(QStringLiteral("<[^>]*>"));
    static const QRegularExpression spaces(QStringLiteral("\\s+"));
    QString text = fragment;
    text.replace(QRegularExpression(QStringLiteral("<br\\s*/?>"), QRegularExpression::CaseInsensitiveOption), " ");
    return decodeEntities(text.remove(tags)).replace(spaces, " ").trimmed();
}

QVariantMap parse(const QString &html) {
    const auto dotAll = QRegularExpression::DotMatchesEverythingOption | QRegularExpression::CaseInsensitiveOption;
    QString title;
    const auto heading = QRegularExpression(QStringLiteral("<h1[^>]*entry-title[^>]*>(.*?)</h1>"), dotAll).match(html);
    if (heading.hasMatch()) title = plain(heading.captured(1)).left(200);

    qsizetype start = html.indexOf(QStringLiteral("class=\"entry-content"));
    if (start < 0) return {{"title", title}, {"blocks", QVariantList{}}};
    qsizetype end = html.size();
    for (const auto &marker : {QStringLiteral("id=\"comments\""), QStringLiteral("<h3>Comments"), QStringLiteral("id=\"respond\""),
                               QStringLiteral("class=\"comments")}) {
        const auto at = html.indexOf(marker, start);
        if (at > 0 && at < end) end = at;
    }
    QString body = html.mid(start, end - start);
    body.remove(QRegularExpression(QStringLiteral("<(script|style|noscript)\\b.*?</\\1>"), dotAll));

    static const QRegularExpression block(QStringLiteral("<(h[2-4]|p|li)\\b[^>]*>(.*?)</\\1>"),
                                          QRegularExpression::DotMatchesEverythingOption | QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression trophy(QStringLiteral("title=\"(Platinum|Gold|Silver|Bronze) Trophy\""),
                                           QRegularExpression::CaseInsensitiveOption);
    QVariantList blocks;
    auto it = block.globalMatch(body);
    while (it.hasNext() && blocks.size() < 900) {
        const auto m = it.next();
        const QString text = plain(m.captured(2)).left(2000);
        if (text.isEmpty() || text.startsWith(QStringLiteral("This article"))) continue;
        const QString tag = m.captured(1).toLower();
        QVariantMap entry{{"kind", tag.startsWith('h') ? QStringLiteral("h") : tag}, {"text", text}};
        const auto type = trophy.match(m.captured(2));
        if (type.hasMatch()) entry["trophy"] = type.captured(1).toLower();
        blocks.append(entry);
    }
    return {{"title", title}, {"blocks", blocks}};
}

}  // namespace GuideParser
