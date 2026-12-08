#include "service.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTimer>

static const char *const SERVICE = "org.whitegate.Daemon1";
static const char *const PATH = "/org/whitegate/Daemon1";
static const char *const IFACE = "org.whitegate.Daemon1";

Service::Service(QObject *parent) : QObject(parent) {}

QString Service::problemOf(const QString &errorName) {
	if (!QFile::exists("/usr/libexec/whitegate/whitegated")) {
		return "missing";
	}
	if (errorName == "org.freedesktop.DBus.Error.ServiceUnknown" || errorName == "org.freedesktop.DBus.Error.NoReply" ||
			errorName == "org.freedesktop.DBus.Error.NameHasNoOwner" || errorName == "org.freedesktop.DBus.Error.Disconnected") {
		return "stopped";
	}
	return "error";
}

void Service::call(const QString &method, const QString &arg, std::function<void(const QJsonObject &)> done, bool optional) {
	QDBusMessage m = QDBusMessage::createMethodCall(SERVICE, PATH, IFACE, method);
	if (!arg.isNull()) {
		m << arg;
	}
	QDBusConnection bus = QDBusConnection::systemBus();
	if (!bus.isConnected()) {
		/* No system bus at all: no call would ever answer. */
		QTimer::singleShot(0, this, [this] {
			m_busy = false;
			emit failed(problemOf("org.freedesktop.DBus.Error.Disconnected"),
				QDBusConnection::systemBus().lastError().message());
		});
		return;
	}
	auto *w = new QDBusPendingCallWatcher(bus.asyncCall(m, 15000), this);
	connect(w, &QDBusPendingCallWatcher::finished, this, [this, done, optional](QDBusPendingCallWatcher *w) {
		w->deleteLater();
		QDBusPendingReply<QString> r = *w;
		if (r.isError()) {
			if (optional) {
				done(QJsonObject());
				return;
			}
			m_busy = false;
			emit failed(problemOf(r.error().name()), r.error().message());
			return;
		}
		done(QJsonDocument::fromJson(r.value().toUtf8()).object());
	});
}

void Service::fetch(const QJsonObject &query, const QJsonObject &series) {
	if (m_busy) {
		return;
	}
	m_busy = true;
	call("GetStatus", QString(), [this, query, series](const QJsonObject &status) {
		if (!status.value("features").toArray().contains("traffic")) {
			m_busy = false;
			emit failed(QFile::exists("/usr/libexec/whitegate/whitegated") ? "old" : "missing",
				status.value("version").toString());
			return;
		}
		const QString q = QString::fromUtf8(QJsonDocument(query).toJson(QJsonDocument::Compact));
		call("GetTraffic", q, [this, status, series](const QJsonObject &totals) {
			const QString s = QString::fromUtf8(QJsonDocument(series).toJson(QJsonDocument::Compact));
			// Without it, the rows still show, without their sparklines.
			call("GetTrafficSeries", s, [this, status, totals](const QJsonObject &lines) {
				m_busy = false;
				emit fetched(status, totals, lines);
			}, true);
		});
	});
}
