#include "paint.h"

#include <QPainter>
#include <QPainterPath>

#include "words.h"

void BarDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const {
	QStyledItemDelegate::paint(p, option, index); // the row's background (selected or not)
	const qint64 scale = index.data(ScaleRole).toLongLong();
	if (scale <= 0) {
		return;
	}
	const qint64 rx = index.data(RxRole).toLongLong(), tx = index.data(TxRole).toLongLong();
	const bool child = index.parent().isValid();
	const int h = child ? 6 : 9;
	const QRectF track(option.rect.left() + 4, option.rect.center().y() - h / 2.0 + 1, option.rect.width() - 10, h);
	p->save();
	p->setRenderHint(QPainter::Antialiasing);
	QPainterPath round;
	round.addRoundedRect(track, h / 2.0, h / 2.0);
	const bool selected = option.state & QStyle::State_Selected;
	/* On the selection's colour, a light track and an outline keep it seen. */
	p->fillPath(round, selected ? QColor(255, 255, 255, 200) : QColor(0, 0, 0, 28));
	p->setClipPath(round);
	const double r = rx > 0 ? std::max(1.0, track.width() * rx / scale) : 0;
	const double t = tx > 0 ? std::max(1.0, track.width() * tx / scale) : 0;
	p->fillRect(QRectF(track.left(), track.top(), r, h), Palette::rx);
	p->fillRect(QRectF(track.left() + r, track.top(), t, h), Palette::tx);
	p->restore();
}

void SparkDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const {
	QStyledItemDelegate::paint(p, option, index);
	const QVariantList points = index.data(PointsRole).toList();
	const qint64 since = index.data(SinceRole).toLongLong(), until = index.data(UntilRole).toLongLong();
	const qint64 step = index.data(StepRole).toLongLong();
	if (until <= since || step <= 0) {
		return;
	}
	const QRectF box(option.rect.left() + 4, option.rect.top() + 3, option.rect.width() - 10, option.rect.height() - 6);
	const qint64 bins = std::max<qint64>(1, (until - since + step - 1) / step);
	const double w = box.width() / bins;
	qint64 top = 1;
	for (const QVariant &v : points) {
		const QVariantList q = v.toList();
		top = std::max(top, q.value(1).toLongLong() + q.value(2).toLongLong());
	}
	p->save();
	const QColor line = option.palette.color(QPalette::Mid);
	p->fillRect(QRectF(box.left(), box.bottom() - 0.5, box.width(), 1), line);
	QColor fill = Palette::rx;
	fill.setAlpha(200);
	for (const QVariant &v : points) {
		const QVariantList q = v.toList();
		const qint64 i = (q.value(0).toLongLong() - since) / step;
		if (i < 0 || i >= bins) {
			continue;
		}
		const double h = std::max(1.0, box.height() * (q.value(1).toLongLong() + q.value(2).toLongLong()) / top);
		p->fillRect(QRectF(box.left() + i * w, box.bottom() - h, std::max(1.0, w - 0.5), h), fill);
	}
	p->restore();
}
