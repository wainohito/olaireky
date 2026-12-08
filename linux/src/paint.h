// The bars and the sparklines, drawn in the list's cells.
#pragma once

#include <QStyledItemDelegate>

// The data a cell is drawn from.
enum Role {
	RxRole = Qt::UserRole + 1, // qint64
	TxRole,                    // qint64
	ScaleRole,                 // qint64: the bar's full width
	PointsRole,                // QVariantList of [t, rx, tx]
	SinceRole,                 // qint64: the sparkline's span and slot
	UntilRole,
	StepRole,
	KeyRole,                   // QString: what a row is (kept open across updates)
};

// Received then sent, end to end, on the scale the rows share.
class BarDelegate : public QStyledItemDelegate {
public:
	using QStyledItemDelegate::QStyledItemDelegate;
	void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};

// The bytes over the span, a column a slot, each row on its own scale.
class SparkDelegate : public QStyledItemDelegate {
public:
	using QStyledItemDelegate::QStyledItemDelegate;
	void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};
