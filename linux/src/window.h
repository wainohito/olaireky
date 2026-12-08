// Olaireky's window: which app sent and received how much, and with whom,
// over the last hour to month (../../olaireky.md §6).
#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QMainWindow>
#include <QSet>

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;
class Service;

class Window : public QMainWindow {
	Q_OBJECT
public:
	Window();

protected:
	void closeEvent(QCloseEvent *e) override;

private:
	void refresh(bool now = false);
	void display(const QJsonObject &status, const QJsonObject &totals, const QJsonObject &series);
	void showProblem(const QString &problem, const QString &detail);
	static QString installer();
	void offerWhiteGate(const QString &problem);
	void installWhiteGate();
	void fill();
	void addRow(const QJsonObject &o, bool rest);
	void addParts(QTreeWidgetItem *row, const QJsonObject &o, bool rest);
	QString summary(const QJsonObject &o) const;
	QString key(const QJsonObject &o) const;
	bool byRemote() const;
	qint64 spanSeconds() const;
	qint64 spanStep() const;
	int every() const;

	Service *m_service;
	QComboBox *m_span, *m_by;
	QCheckBox *m_inside;
	QLabel *m_total, *m_legend;
	QStackedWidget *m_stack;
	QTreeWidget *m_list;
	QLabel *m_empty, *m_problemTitle, *m_problemText, *m_problemDetail;
	QLabel *m_note, *m_service_label;
	QPushButton *m_install;
	bool m_offered = false;
	QTimer *m_timer;
	qint64 m_last = 0;
	bool m_loaded = false;

	// The last answer.
	QJsonObject m_status;
	QJsonArray m_rows;
	QHash<QString, QVariantList> m_lines;
	qint64 m_rx = 0, m_tx = 0, m_since = 0, m_until = 0, m_step = 60;
	QSet<QString> m_open; // the rows opened, kept across updates
};
