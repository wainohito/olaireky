#include "window.h"

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyle>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>

#include "paint.h"
#include "service.h"
#include "words.h"

enum Column { Name, Bar, Received, Sent, Spark, Parts, Columns };

// How many rows; the rest go into "Other" (two or more: one is shown as itself).
static const int TOP = 20;

static QString arrows(qint64 rx, qint64 tx) {
	return QString("<span style='color:%1'>↓</span>%2&nbsp;&nbsp;<span style='color:%3'>↑</span>%4")
		.arg(Palette::rx.name(), Words::bytes(rx), Palette::tx.name(), Words::bytes(tx));
}

Window::Window() : m_service(new Service(this)) {
	setWindowTitle("Olaireky");
	auto *central = new QWidget(this);
	auto *layout = new QVBoxLayout(central);
	layout->setContentsMargins(8, 6, 8, 4);
	layout->setSpacing(6);

	/* The span, by app or by other end, and the totals. */
	auto *controls = new QHBoxLayout;
	controls->setSpacing(8);
	controls->addWidget(new QLabel(T("Period:", "期間："), central));
	m_span = new QComboBox(central);
	m_span->addItem(T("Last hour", "直近 1 時間"), "1h");
	m_span->addItem(T("Last 24 hours", "直近 24 時間"), "24h");
	m_span->addItem(T("Last 7 days", "直近 7 日"), "7d");
	m_span->addItem(T("Last 30 days", "直近 30 日"), "30d");
	controls->addWidget(m_span);
	controls->addSpacing(10);
	controls->addWidget(new QLabel(T("Show:", "表示："), central));
	m_by = new QComboBox(central);
	m_by->addItem(T("By app", "アプリ別"), "app");
	m_by->addItem(T("By other end", "通信先別"), "remote");
	controls->addWidget(m_by);
	controls->addSpacing(10);
	m_inside = new QCheckBox(T("Inside this computer too", "このコンピュータの中も含める"), central);
	m_inside->setToolTip(T("Connections between programs on this computer, counted for the one that connected.",
		"このコンピュータの中のプログラムどうしの通信です。つないだ側のプログラムの分として数えます。"));
	controls->addWidget(m_inside);
	controls->addStretch();
	m_legend = new QLabel(QString("<span style='color:%1'>■</span> %2&nbsp;&nbsp;<span style='color:%3'>■</span> %4")
		.arg(Palette::rx.name(), T("received", "受信"), Palette::tx.name(), T("sent", "送信")), central);
	controls->addWidget(m_legend);
	controls->addSpacing(10);
	m_total = new QLabel(central);
	QFont bold = m_total->font();
	bold.setBold(true);
	m_total->setFont(bold);
	controls->addWidget(m_total);
	layout->addLayout(controls);

	m_stack = new QStackedWidget(central);
	m_list = new QTreeWidget(m_stack);
	m_list->setColumnCount(Columns);
	m_list->setHeaderLabels({ T("App", "アプリ"), T("Amount", "量"), T("Received", "受信"), T("Sent", "送信"),
		T("Over time", "推移"), T("Mostly with", "おもな通信先") });
	m_list->setUniformRowHeights(true);
	m_list->setAllColumnsShowFocus(true);
	m_list->setAlternatingRowColors(true);
	m_list->setIconSize(QSize(16, 16));
	m_list->setItemDelegateForColumn(Bar, new BarDelegate(m_list));
	m_list->setItemDelegateForColumn(Spark, new SparkDelegate(m_list));
	m_list->header()->setStretchLastSection(true);
	m_list->header()->setSectionsMovable(false);
	const int widths[] = { 230, 170, 84, 84, 96 };
	for (int c = 0; c < Parts; c++) {
		m_list->setColumnWidth(c, widths[c]);
	}
	m_list->headerItem()->setTextAlignment(Received, Qt::AlignRight | Qt::AlignVCenter);
	m_list->headerItem()->setTextAlignment(Sent, Qt::AlignRight | Qt::AlignVCenter);
	m_list->headerItem()->setToolTip(Spark, T("Over the span chosen", "選んだ期間の推移"));
	m_stack->addWidget(m_list);
	connect(m_list, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem *i) { m_open.insert(i->data(Name, KeyRole).toString()); });
	connect(m_list, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem *i) { m_open.remove(i->data(Name, KeyRole).toString()); });
	/* A click on a row opens it (the arrow alone is small). */
	connect(m_list, &QTreeWidget::itemClicked, this, [](QTreeWidgetItem *i) {
		if (!i->parent() && i->childCount()) {
			i->setExpanded(!i->isExpanded());
		}
	});

	m_empty = new QLabel(T("Nothing sent or received in this time.", "この期間の送受信はありません。"), m_stack);
	m_empty->setAlignment(Qt::AlignCenter);
	m_stack->addWidget(m_empty);

	/* Why there is nothing to show, and what to do. */
	auto *problem = new QWidget(m_stack);
	auto *pl = new QVBoxLayout(problem);
	pl->addStretch();
	auto *icon = new QLabel(problem);
	icon->setPixmap(style()->standardIcon(QStyle::SP_MessageBoxWarning).pixmap(32, 32));
	icon->setAlignment(Qt::AlignCenter);
	pl->addWidget(icon);
	m_problemTitle = new QLabel(problem);
	m_problemTitle->setFont(bold);
	m_problemText = new QLabel(problem);
	m_problemDetail = new QLabel(problem);
	QFont small = m_problemDetail->font();
	small.setPointSizeF(small.pointSizeF() * 0.85);
	m_problemDetail->setFont(small);
	for (QLabel *l : { m_problemTitle, m_problemText, m_problemDetail }) {
		l->setAlignment(Qt::AlignCenter);
		l->setWordWrap(true);
		l->setTextInteractionFlags(Qt::TextSelectableByMouse);
		pl->addWidget(l);
	}
	/* ZacOS 9 JA installs WhiteGate itself, from its own release. */
	m_install = new QPushButton(T("Install WhiteGate…", "WhiteGate をインストール…"), problem);
	m_install->setVisible(false);
	connect(m_install, &QPushButton::clicked, this, &Window::installWhiteGate);
	pl->addWidget(m_install, 0, Qt::AlignCenter);
	pl->addStretch();
	m_stack->addWidget(problem);
	auto *loading = new QLabel(T("Reading the record…", "記録を読んでいます…"), m_stack);
	loading->setAlignment(Qt::AlignCenter);
	m_stack->addWidget(loading);
	m_stack->setCurrentWidget(loading);
	layout->addWidget(m_stack, 1);
	setCentralWidget(central);

	/* The service, and its own load (../../olaireky.md §2.5). */
	m_note = new QLabel(this);
	m_service_label = new QLabel(this);
	m_service_label->setToolTip(T("whitegated's own use of this computer, over the last minute",
		"whitegated 自身の、直近 1 分の負荷"));
	statusBar()->addWidget(m_note, 1);
	statusBar()->addPermanentWidget(m_service_label);

	QMenu *file = menuBar()->addMenu(T("File", "ファイル"));
	file->addAction(T("Refresh", "更新"), QKeySequence::Refresh, this, [this] { refresh(true); });
	file->addSeparator();
	file->addAction(T("Quit", "終了"), QKeySequence::Quit, qApp, &QApplication::quit);
	QMenu *view = menuBar()->addMenu(T("View", "表示"));
	for (int i = 0; i < m_span->count(); i++) {
		view->addAction(m_span->itemText(i), QKeySequence(Qt::CTRL | (Qt::Key_1 + i)), this, [this, i] {
			m_span->setCurrentIndex(i);
		});
	}
	view->addSeparator();
	view->addAction(T("By app", "アプリ別"), QKeySequence(Qt::CTRL | Qt::Key_A), this, [this] { m_by->setCurrentIndex(0); });
	view->addAction(T("By other end", "通信先別"), QKeySequence(Qt::CTRL | Qt::Key_R), this, [this] { m_by->setCurrentIndex(1); });
	QMenu *help = menuBar()->addMenu(T("Help", "ヘルプ"));
	help->addAction(T("About Olaireky", "Olaireky について"), this, [this] {
		QMessageBox::about(this, T("About Olaireky", "Olaireky について"),
			QString("<b>Olaireky %1</b><p>%2</p><p>%3</p>").arg(OLAIREKY_VERSION,
				T("Which app sent and received how much, and with whom.", "どのアプリが、どこと、どれだけ通信したか。"),
				T("The record is kept by whitegated, WhiteGate's service, on this computer only. Olaireky only reads it.",
					"記録は WhiteGate のサービス（whitegated）が、このコンピュータの中だけに残します。Olaireky はそれを読むだけです。")));
	});

	QSettings st;
	m_span->setCurrentIndex(std::max(0, m_span->findData(st.value("span", "24h"))));
	m_by->setCurrentIndex(std::max(0, m_by->findData(st.value("by", "app"))));
	m_inside->setChecked(st.value("inside", false).toBool());
	m_list->header()->restoreState(st.value("columns").toByteArray());
	connect(m_span, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
		QSettings().setValue("span", m_span->currentData());
		refresh(true);
	});
	connect(m_by, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
		QSettings().setValue("by", m_by->currentData());
		m_open.clear();
		m_list->headerItem()->setText(Name, byRemote() ? T("Other end", "通信先") : T("App", "アプリ"));
		m_list->headerItem()->setText(Parts, byRemote() ? T("Mostly by", "おもなアプリ") : T("Mostly with", "おもな通信先"));
		refresh(true);
	});
	connect(m_inside, &QCheckBox::toggled, this, [this](bool on) {
		QSettings().setValue("inside", on);
		refresh(true);
	});
	m_list->headerItem()->setText(Name, byRemote() ? T("Other end", "通信先") : T("App", "アプリ"));
	m_list->headerItem()->setText(Parts, byRemote() ? T("Mostly by", "おもなアプリ") : T("Mostly with", "おもな通信先"));

	connect(m_service, &Service::fetched, this, &Window::display);
	connect(m_service, &Service::failed, this, &Window::showProblem);
	m_timer = new QTimer(this);
	m_timer->setInterval(1000);
	connect(m_timer, &QTimer::timeout, this, [this] { refresh(); });
	m_timer->start();
	resize(1000, 600);
	restoreGeometry(st.value("geometry").toByteArray());
	refresh(true);
}

void Window::closeEvent(QCloseEvent *e) {
	QSettings st;
	st.setValue("geometry", saveGeometry());
	st.setValue("columns", m_list->header()->saveState());
	e->accept();
}

bool Window::byRemote() const {
	return m_by->currentData().toString() == "remote";
}

qint64 Window::spanSeconds() const {
	const QString s = m_span->currentData().toString();
	return s == "1h" ? 3600 : s == "7d" ? 7 * 86400 : s == "30d" ? 30 * 86400 : 86400;
}

// The sparklines' slot: about 30 of them.
qint64 Window::spanStep() const {
	const QString s = m_span->currentData().toString();
	return s == "1h" ? 120 : s == "7d" ? 6 * 3600 : s == "30d" ? 86400 : 3600;
}

// How often to fetch again: the short spans change by the second.
int Window::every() const {
	return m_span->currentData().toString() == "1h" ? 5 : 30;
}

void Window::refresh(bool now) {
	const qint64 t = QDateTime::currentSecsSinceEpoch();
	if (m_service->busy() || (!now && t - m_last < every())) {
		if (now) {
			m_last = 0; /* once the answer on its way is in */
		}
		return;
	}
	m_last = t;
	QJsonObject q { { "since", -spanSeconds() }, { "by", m_by->currentData().toString() }, { "top", 8 } };
	if (!m_inside->isChecked()) {
		q["where"] = QJsonArray { "internet", "lan", "vm", "unknown" };
	}
	QJsonObject s = q;
	s.remove("top");
	s["step"] = spanStep();
	m_service->fetch(q, s);
}

QString Window::key(const QJsonObject &o) const {
	return byRemote() ? o.value("remote").toString() + "|" + o.value("where").toString()
		: o.value("app").toString() + "|" + QString::number(o.value("uid").toInteger(-1));
}

void Window::display(const QJsonObject &status, const QJsonObject &totals, const QJsonObject &series) {
	m_loaded = true;
	m_status = status;
	m_rx = totals.value("rx").toInteger();
	m_tx = totals.value("tx").toInteger();
	m_until = totals.value("until").toInteger(QDateTime::currentSecsSinceEpoch());
	m_since = m_until - spanSeconds();
	m_step = series.value("step").toInteger(spanStep());
	m_rows = totals.value("rows").toArray();
	m_lines.clear();
	for (const QJsonValue &v : series.value("series").toArray()) {
		const QJsonObject s = v.toObject();
		m_lines[key(s)] = s.value("points").toArray().toVariantList();
	}
	m_total->setText(T("Total ", "合計 ") + arrows(m_rx, m_tx));
	m_legend->setVisible(true);
	fill();

	QStringList notes;
	if (totals.value("only_yours").toBool()) {
		notes << T("Not an administrator: only the programs you run", "管理者ではないので、あなたが動かしているプログラムの分だけ");
	}
	if (!m_inside->isChecked()) {
		notes << T("Not counting inside this computer", "このコンピュータの中の通信は数えていません");
	}
	m_note->setText(notes.join("  ·  "));
	QString service = "whitegated " + status.value("version").toString();
	const QJsonObject u = status.value("usage").toObject();
	if (u.value("memory").toInteger() > 0) { /* measured once a minute */
		service += "  ·  " + T("load", "負荷") + QString(" CPU %1%").arg(u.value("cpu").toDouble(), 0, 'f', 1) +
			"  ·  " + T("memory ", "メモリ ") + Words::bytes(u.value("memory").toInteger());
	}
	service += "  ·  " + (japanese() ? QString("%1 秒ごとに更新").arg(every()) : QString("updated every %1 s").arg(every()));
	m_service_label->setText(service);
}

void Window::showProblem(const QString &problem, const QString &detail) {
	m_loaded = true;
	m_total->clear();
	m_legend->setVisible(false);
	if (problem == "missing") {
		m_problemTitle->setText(T("The service that records the traffic (whitegated) isn't installed.",
			"通信量を記録するサービス（whitegated）が入っていません。"));
		m_problemText->setText(T("Install WhiteGate 0.3 or later: sudo apt install whitegate",
			"WhiteGate 0.3 以降を入れてください：sudo apt install whitegate"));
	} else if (problem == "old") {
		m_problemTitle->setText(T("The service installed (whitegated) doesn't record the traffic.",
			"入っているサービス（whitegated）は、通信量を記録しない古い版です。"));
		m_problemText->setText(T("Update WhiteGate to 0.3 or later.", "WhiteGate を 0.3 以降に更新してください。"));
	} else if (problem == "error") {
		m_problemTitle->setText(T("The service that records the traffic (whitegated) refused.",
			"通信量を記録するサービス（whitegated）がエラーを返しました。"));
		m_problemText->setText(T("Its version may not suit this Olaireky: update WhiteGate.",
			"この Olaireky と版が合っていないかもしれません。WhiteGate を更新してください。"));
	} else {
		m_problemTitle->setText(T("Cannot reach the service that records the traffic (whitegated).",
			"通信量を記録するサービス（whitegated）とやりとりできません。"));
		m_problemText->setText(T("It may be stopped: sudo systemctl start whitegated",
			"止まっているかもしれません：sudo systemctl start whitegated"));
	}
	m_problemDetail->setText(detail);
	const bool installable = (problem == "missing" || problem == "old") && !installer().isEmpty();
	if (installable) {
		m_problemText->setText(problem == "missing"
			? T("Olaireky shows what WhiteGate records. Install WhiteGate to start recording.",
				"Olaireky は WhiteGate が記録した通信を表示します。WhiteGate をインストールすると記録が始まります。")
			: T("Update WhiteGate to 0.3 or later.", "WhiteGate を 0.3 以降に更新してください。"));
	}
	m_install->setText(problem == "old" ? T("Update WhiteGate…", "WhiteGate を更新…")
		: T("Install WhiteGate…", "WhiteGate をインストール…"));
	m_install->setVisible(installable);
	m_stack->setCurrentIndex(2);
	/* Asked once a run, when the window opens on it: not again after Later. */
	if (installable && !m_offered) {
		m_offered = true;
		QTimer::singleShot(0, this, [this, problem] { offerWhiteGate(problem); });
	}
}

QString Window::installer() {
	return QStandardPaths::findExecutable("zacos9-update");
}

void Window::offerWhiteGate(const QString &problem) {
	QMessageBox box(QMessageBox::Information, QApplication::applicationDisplayName(),
		problem == "missing" ? T("Olaireky needs WhiteGate.", "Olaireky には WhiteGate が必要です。")
			: T("WhiteGate is too old for Olaireky.", "WhiteGate が古く、Olaireky で使えません。"),
		QMessageBox::NoButton, this);
	box.setInformativeText(problem == "missing"
		? T("Olaireky shows the traffic that WhiteGate's service (whitegated) records, so it has "
			"nothing to show yet.\n\nWhiteGate is the firewall of ZacOS 9 JA. Once installed it "
			"protects this computer right away: an app that connects for the first time asks you first.",
			"Olaireky は、WhiteGate のサービス（whitegated）が記録した通信を表示します。"
			"WhiteGate が入っていないので、まだ何も表示できません。\n\n"
			"WhiteGate は ZacOS 9 JA のファイアウォールです。インストールするとすぐにこのコンピュータを守ります。"
			"初めて通信するアプリがあると、先に確認します。")
		: T("Olaireky needs WhiteGate 0.3 or later, which records the traffic.",
			"Olaireky には、通信量を記録する WhiteGate 0.3 以降が必要です。"));
	QPushButton *install = box.addButton(problem == "missing" ? T("Install WhiteGate…", "WhiteGate をインストール…")
		: T("Update WhiteGate…", "WhiteGate を更新…"), QMessageBox::AcceptRole);
	box.addButton(T("Later", "あとで"), QMessageBox::RejectRole);
	box.setDefaultButton(install);
	/* Wide enough that the explanation reads in a few lines. */
	box.setStyleSheet("QLabel#qt_msgbox_informativelabel { min-width: 30em; }");
	box.exec();
	if (box.clickedButton() == install) {
		installWhiteGate();
	}
}

void Window::installWhiteGate() {
	/* Software Update finds WhiteGate in the newest ZacOS 9 JA release,
	 * checks it and installs it; the window keeps asking whitegated, so
	 * the list appears once it runs. */
	QProcess::startDetached(installer(), { "--whitegate" });
}

void Window::fill() {
	if (m_rows.isEmpty()) {
		m_stack->setCurrentWidget(m_empty);
		return;
	}
	m_stack->setCurrentWidget(m_list);
	const int scroll = m_list->verticalScrollBar()->value();
	const QString current = m_list->currentItem() ? m_list->currentItem()->data(Name, KeyRole).toString() : QString();
	m_list->setUpdatesEnabled(false);
	m_list->clear();
	const int shown = m_rows.size() > TOP + 1 ? TOP : m_rows.size();
	for (int i = 0; i < shown; i++) {
		addRow(m_rows[i].toObject(), false);
	}
	if (m_rows.size() > shown) {
		QJsonObject rest { { "count", m_rows.size() - shown } };
		QJsonArray rows;
		qint64 rx = 0, tx = 0;
		for (int i = shown; i < m_rows.size(); i++) {
			const QJsonObject o = m_rows[i].toObject();
			rx += o.value("rx").toInteger();
			tx += o.value("tx").toInteger();
			rows.append(o);
		}
		rest["rx"] = rx;
		rest["tx"] = tx;
		rest["rows"] = rows;
		addRow(rest, true);
	}
	for (int i = 0; i < m_list->topLevelItemCount(); i++) {
		QTreeWidgetItem *it = m_list->topLevelItem(i);
		const QString k = it->data(Name, KeyRole).toString();
		it->setExpanded(m_open.contains(k));
		if (k == current) {
			m_list->setCurrentItem(it);
		}
	}
	m_list->setUpdatesEnabled(true);
	m_list->verticalScrollBar()->setValue(scroll);
}

// Rows a little taller than the style's: easier to follow across.
static const int ROW = 22;

// Secondary text: lighter than the text, still easy to read.
static QColor dimmed(const QPalette &p) {
	QColor c = p.color(QPalette::Text);
	c.setAlphaF(0.62);
	return c;
}

static void amounts(QTreeWidgetItem *it, qint64 rx, qint64 tx, qint64 scale) {
	it->setSizeHint(0, QSize(-1, ROW));
	it->setData(Bar, RxRole, rx);
	it->setData(Bar, TxRole, tx);
	it->setData(Bar, ScaleRole, scale);
	it->setText(Received, "↓ " + Words::bytes(rx));
	it->setText(Sent, "↑ " + Words::bytes(tx));
	it->setForeground(Received, Palette::rx.darker(115));
	it->setForeground(Sent, Palette::tx.darker(125));
	it->setTextAlignment(Received, Qt::AlignRight | Qt::AlignVCenter);
	it->setTextAlignment(Sent, Qt::AlignRight | Qt::AlignVCenter);
}

void Window::addRow(const QJsonObject &o, bool rest) {
	qint64 scale = 1;
	for (const QJsonValue &v : m_rows) {
		scale = std::max(scale, Words::total(v.toObject()));
	}
	auto *it = new QTreeWidgetItem(m_list);
	QVariantList points;
	if (rest) {
		const int count = o.value("count").toInt();
		it->setText(Name, japanese() ? QString("その他（%1 件）").arg(count) : QString("Other (%1)").arg(count));
		it->setIcon(Name, QIcon::fromTheme("view-more", QIcon::fromTheme("folder")));
		it->setData(Name, KeyRole, QString(QChar(0)) + "rest");
		QStringList names;
		QMap<qint64, std::pair<qint64, qint64>> bins;
		for (const QJsonValue &v : o.value("rows").toArray()) {
			const QJsonObject r = v.toObject();
			if (names.size() < 4) {
				names << (byRemote() ? Words::peer(r) : Words::name(r));
			}
			for (const QVariant &p : m_lines.value(key(r))) {
				const QVariantList q = p.toList();
				auto &s = bins[q.value(0).toLongLong()];
				s.first += q.value(1).toLongLong();
				s.second += q.value(2).toLongLong();
			}
		}
		for (auto i = bins.begin(); i != bins.end(); ++i) {
			points << QVariant(QVariantList { i.key(), i.value().first, i.value().second });
		}
		it->setText(Parts, names.join(" · "));
	} else {
		it->setData(Name, KeyRole, key(o));
		if (byRemote()) {
			it->setText(Name, Words::peer(o));
			it->setIcon(Name, Words::placeIcon(o.value("where").toString()));
			QStringList tip { Words::place(o.value("where").toString()) };
			if (o.contains("ip") && o.value("ip").toString() != o.value("remote").toString()) {
				tip << o.value("ip").toString();
			}
			it->setToolTip(Name, tip.join(" · "));
		} else {
			it->setText(Name, Words::name(o));
			it->setIcon(Name, Words::programIcon(o));
			it->setToolTip(Name, o.value("exe").toString(o.value("app").toString()));
		}
		points = m_lines.value(key(o));
		it->setText(Parts, summary(o));
	}
	amounts(it, o.value("rx").toInteger(), o.value("tx").toInteger(), scale);
	it->setData(Spark, PointsRole, points);
	it->setData(Spark, SinceRole, m_since);
	it->setData(Spark, UntilRole, m_until);
	it->setData(Spark, StepRole, m_step);
	it->setForeground(Parts, dimmed(m_list->palette()));
	addParts(it, o, rest);
}

// The main parts, in a line: "cdn… 55% · video… 20% · 3 more".
QString Window::summary(const QJsonObject &o) const {
	const QJsonArray raw = o.value(byRemote() ? "apps" : "remotes").toArray();
	const QJsonArray parts = Words::merged(raw, byRemote());
	const qint64 total = Words::total(o);
	QStringList shown;
	for (int i = 0; i < parts.size() && i < 2; i++) {
		const QJsonObject p = parts[i].toObject();
		shown << (byRemote() ? Words::name(p) : Words::peer(p)) + " " + Words::percent(Words::total(p), total);
	}
	const qint64 count = o.value(byRemote() ? "app_count" : "remote_count").toInteger(raw.size());
	const qint64 more = count - (raw.size() - parts.size()) - shown.size();
	if (more > 0) {
		shown << (japanese() ? QString("他 %1").arg(more) : QString("%1 more").arg(more));
	}
	return shown.join(" · ");
}

// An opened row: its other ends (or programs) with how much each, and its ports.
void Window::addParts(QTreeWidgetItem *row, const QJsonObject &o, bool rest) {
	/* In the other ends of a program; or the programs of an other end (and of "Other", the rows themselves). */
	const bool apps = rest ? !byRemote() : byRemote();
	const QJsonArray raw = o.value(byRemote() ? "apps" : "remotes").toArray();
	const QJsonArray parts = rest ? o.value("rows").toArray() : Words::merged(raw, byRemote());
	const qint64 total = Words::total(o);
	qint64 scale = 1;
	if (rest) {
		for (const QJsonValue &v : m_rows) {
			scale = std::max(scale, Words::total(v.toObject()));
		}
	} else {
		scale = std::max<qint64>(1, total);
	}
	const QColor dim = dimmed(m_list->palette());
	for (int i = 0; i < parts.size() && i < (rest ? 30 : 8); i++) {
		const QJsonObject p = parts[i].toObject();
		auto *it = new QTreeWidgetItem(row);
		const QString where = p.value("where").toString();
		if (apps) {
			it->setText(Name, Words::name(p));
			it->setIcon(Name, Words::programIcon(p));
			it->setToolTip(Name, p.value("exe").toString(p.value("app").toString()));
		} else {
			it->setText(Name, Words::peer(p));
			it->setIcon(Name, Words::placeIcon(where));
			QStringList tip { Words::place(where) };
			if (p.contains("ip") && p.value("ip").toString() != p.value("remote").toString()) {
				tip << p.value("ip").toString();
			}
			it->setToolTip(Name, tip.join(" · "));
		}
		amounts(it, p.value("rx").toInteger(), p.value("tx").toInteger(), scale);
		it->setText(Spark, Words::percent(Words::total(p), total));
		it->setForeground(Spark, dim);
		if (!apps && where != "internet" && where != "unknown") {
			it->setText(Parts, Words::place(where));
			it->setForeground(Parts, dim);
		}
	}
	const qint64 count = o.value(byRemote() ? "app_count" : "remote_count").toInteger(raw.size());
	if (!rest && count > raw.size()) {
		auto *it = new QTreeWidgetItem(row);
		it->setText(Name, japanese() ? QString("…ほか %1 件").arg(count - raw.size())
			: QString("… and %1 more").arg(count - raw.size()));
		it->setForeground(Name, dim);
		it->setFlags(Qt::ItemIsEnabled);
	}
	const QJsonArray ports = o.value("ports").toArray();
	if (!rest && !ports.isEmpty()) {
		QStringList list;
		for (const QJsonValue &v : ports) {
			const QJsonObject p = v.toObject();
			const int port = p.value("port").toInt();
			const QString proto = p.value("proto").toString("?");
			const QString use = Words::portUse(port, proto);
			const QString dir = p.value("dir").toString() == "in" ? T(" (incoming)", "（受け付け）") : QString();
			const QString what = port == 0 ? proto.toUpper() + T(" (no fixed other end)", "（相手を決めない通信）")
				: QString("%1/%2%3%4").arg(port).arg(proto, use.isEmpty() ? QString() : " " + use, dir);
			list << what + " " + Words::percent(Words::total(p), total);
		}
		auto *it = new QTreeWidgetItem(row);
		it->setText(Name, T("By port: ", "ポート別：") + list.join(" · "));
		it->setForeground(Name, dim);
		it->setFlags(Qt::ItemIsEnabled);
		it->setFirstColumnSpanned(true);
	}
}
