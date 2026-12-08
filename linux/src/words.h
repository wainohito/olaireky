// What Olaireky says, in the person's language (Japanese or English), as
// the macOS version (../../macos/Sources/Olaireky/Words.swift) says it.
#pragma once

#include <QColor>
#include <QIcon>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>

bool japanese();
QString T(const char *english, const char *japanese);

namespace Words {
// The program's own name, in the person's language where it has one.
QString name(const QJsonObject &o);
// Where the other end is (whitegated's "where").
QString place(const QString &where);
QIcon placeIcon(const QString &where);
// The other end as people read it: its name, else its address.
QString peer(const QJsonObject &o);
// What a port is commonly for.
QString portUse(int port, const QString &proto);
// "938 B", "12 KB", "1.2 GB" (decimal, the same in both languages).
QString bytes(qint64 n);
// "55%"; "<1%" for a little.
QString percent(qint64 part, qint64 whole);
// The parts named alike as one, the largest first.
QJsonArray merged(const QJsonArray &parts, bool byApp);
QIcon programIcon(const QJsonObject &o);
// An empty icon, so that names without one line up with the rest.
QIcon blankIcon();
qint64 total(const QJsonObject &o);
}

// The bars' colours: those of the icon (received blue, sent orange).
namespace Palette {
const QColor rx(0x2a, 0x7a, 0xf0);
const QColor tx(0xf5, 0x92, 0x2a);
}
