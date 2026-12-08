// whitegated, WhiteGate's service, which keeps the record (D-Bus,
// org.whitegate.Daemon1 on the system bus). Asked without waiting: the
// window never stops while it answers.
#pragma once

#include <QJsonObject>
#include <QObject>
#include <functional>

class Service : public QObject {
	Q_OBJECT
public:
	explicit Service(QObject *parent = nullptr);

	// GetStatus, then GetTraffic(query), then GetTrafficSeries(series): one
	// answer (fetched) or one problem (failed).
	void fetch(const QJsonObject &query, const QJsonObject &series);
	bool busy() const { return m_busy; }

	// Why nothing can be shown: "missing" (whitegate isn't installed),
	// "stopped", "old" (it keeps no traffic), "error".
	static QString problemOf(const QString &errorName);

signals:
	void fetched(const QJsonObject &status, const QJsonObject &totals, const QJsonObject &series);
	void failed(const QString &problem, const QString &detail);

private:
	void call(const QString &method, const QString &arg, std::function<void(const QJsonObject &)> done,
		bool optional = false);
	bool m_busy = false;
};
