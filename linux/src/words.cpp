#include "words.h"

#include <QHash>
#include <QLocale>
#include <QPainter>
#include <QPixmap>
#include <QPolygonF>
#include <algorithm>

bool japanese() {
	static const bool ja = QLocale().name().startsWith("ja");
	return ja;
}

QString T(const char *english, const char *ja) {
	return QString::fromUtf8(japanese() ? ja : english);
}

namespace Words {

QString name(const QJsonObject &o) {
	const QString ja = o.value("name_ja").toString();
	if (japanese() && !ja.isEmpty()) {
		return ja;
	}
	const QString n = o.value("name").toString();
	if (n == "(unknown)") {
		return T("(unknown program)", "（不明なプログラム）");
	}
	if (n == "(system)") {
		return T("(the system)", "（OS）");
	}
	if (n == "(closed)") {
		/* Someone tried a port nothing listens on (WhiteGate's words). */
		return T("Closed port", "閉じたポートへの接続");
	}
	if (n == "DNS lookups") {
		return T("Name lookups (DNS)", "名前の問い合わせ（DNS）");
	}
	return n.isEmpty() ? o.value("app").toString("?") : n;
}

QString place(const QString &where) {
	if (where == "local") {
		return T("This computer", "このコンピュータの中");
	}
	if (where == "lan") {
		return T("Local network", "LAN");
	}
	if (where == "unknown") {
		return T("Not told", "不明");
	}
	return T("Internet", "インターネット");
}

// Where the other end is, drawn (the desktop's icon theme may have none):
// a globe, a house, a screen, a question mark.
QIcon placeIcon(const QString &where) {
	static QHash<QString, QIcon> cache;
	if (cache.contains(where)) {
		return cache[where];
	}
	QPixmap pm(32, 32);
	pm.setDevicePixelRatio(2);
	pm.fill(Qt::transparent);
	QPainter p(&pm);
	p.setRenderHint(QPainter::Antialiasing);
	QPen pen(QColor(0x55, 0x5b, 0x66), 1.3);
	p.setPen(pen);
	p.setBrush(Qt::NoBrush);
	if (where == "local") {
		p.drawRoundedRect(QRectF(2, 3, 12, 8.5), 1, 1);
		p.drawLine(QPointF(8, 11.5), QPointF(8, 13.5));
		p.drawLine(QPointF(5, 13.5), QPointF(11, 13.5));
	} else if (where == "lan") {
		p.drawPolyline(QPolygonF({ QPointF(1.5, 8), QPointF(8, 2.5), QPointF(14.5, 8) }));
		p.drawRect(QRectF(3.5, 7.5, 9, 6.5));
		p.drawRect(QRectF(7, 10, 2, 4));
	} else if (where == "unknown") {
		QFont f;
		f.setPixelSize(13);
		f.setBold(true);
		p.setFont(f);
		p.drawEllipse(QRectF(1.5, 1.5, 13, 13));
		p.drawText(QRectF(1.5, 1.5, 13, 13), Qt::AlignCenter, "?");
	} else {
		p.drawEllipse(QRectF(1.5, 1.5, 13, 13));
		p.drawEllipse(QRectF(5, 1.5, 6, 13));
		p.drawLine(QPointF(1.5, 8), QPointF(14.5, 8));
		p.drawLine(QPointF(8, 1.5), QPointF(8, 14.5));
	}
	p.end();
	return cache[where] = QIcon(pm);
}

QString peer(const QJsonObject &o) {
	const QString remote = o.value("remote").toString();
	return remote.isEmpty() ? T("(not told)", "（相手不明）") : remote;
}

QString portUse(int port, const QString &proto) {
	switch (port) {
	case 443: return proto == "tcp" ? T("Web (encrypted)", "Web（暗号化）") : T("Web (QUIC)", "Web（QUIC）");
	case 80: return "Web";
	case 53: return T("Name lookup", "名前の問い合わせ");
	case 853: return T("Encrypted DNS", "暗号化 DNS");
	case 123: return T("Clock", "時刻合わせ");
	case 22: return "SSH";
	case 25: case 465: case 587: case 993: case 995: case 143: case 110: return T("Mail", "メール");
	case 5353: case 1900: case 3702: return T("Finding devices", "近くの機器を探す");
	case 445: case 139: case 2049: return T("File sharing", "ファイル共有");
	case 5900: case 3389: return T("Screen sharing", "画面共有");
	case 631: return T("Printing", "印刷");
	default: return QString();
	}
}

QString bytes(qint64 n) {
	if (n < 1000) {
		return QString("%1 B").arg(n);
	}
	double v = n;
	static const char *const units[] = { "KB", "MB", "GB", "TB" };
	for (int i = 0; i < 4; i++) {
		v /= 1000;
		if (v < 999.5 || i == 3) {
			return QString("%1 %2").arg(v, 0, 'f', v < 9.95 ? 1 : 0).arg(units[i]);
		}
	}
	return QString("%1 B").arg(n);
}

QString percent(qint64 part, qint64 whole) {
	if (whole <= 0) {
		return QString();
	}
	const qint64 p = part * 100 / whole;
	return p == 0 && part > 0 ? "<1%" : QString("%1%").arg(p);
}

qint64 total(const QJsonObject &o) {
	return o.value("rx").toInteger() + o.value("tx").toInteger();
}

QJsonArray merged(const QJsonArray &parts, bool byApp) {
	QList<QJsonObject> out;
	QHash<QString, int> at;
	for (const QJsonValue &v : parts) {
		const QJsonObject p = v.toObject();
		const QString key = byApp ? p.value("app").toString() + "|" + QString::number(p.value("uid").toInteger(-1))
			: peer(p);
		if (at.contains(key)) {
			QJsonObject &m = out[at[key]];
			m["rx"] = m.value("rx").toInteger() + p.value("rx").toInteger();
			m["tx"] = m.value("tx").toInteger() + p.value("tx").toInteger();
		} else {
			at[key] = out.size();
			out.append(p);
		}
	}
	std::stable_sort(out.begin(), out.end(), [](const QJsonObject &a, const QJsonObject &b) { return total(a) > total(b); });
	QJsonArray a;
	for (const QJsonObject &o : out) {
		a.append(o);
	}
	return a;
}

QIcon programIcon(const QJsonObject &o) {
	const QString icon = o.value("icon").toString();
	if (!icon.isEmpty()) {
		const QIcon i = icon.startsWith('/') ? QIcon(icon) : QIcon::fromTheme(icon);
		if (!i.isNull()) {
			return i;
		}
	}
	const QIcon i = QIcon::fromTheme(o.value("kind").toString() == "system" ? "preferences-system" : "application-x-executable");
	return i.isNull() ? blankIcon() : i;
}

QIcon blankIcon() {
	static QIcon blank;
	if (blank.isNull()) {
		QPixmap p(16, 16);
		p.fill(Qt::transparent);
		blank = QIcon(p);
	}
	return blank;
}

} // namespace Words
