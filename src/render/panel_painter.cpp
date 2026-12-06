#include "render/panel_painter.hpp"

#include <QFont>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QTransform>

#include <algorithm>
#include <cmath>

namespace hscore::render {
namespace {

constexpr qreal kW = 1000;
const QColor kInk(12, 14, 20);
const QColor kPanel(18, 20, 28, 235);
const QColor kLiveRed(225, 29, 46);
const QColor kReplayAmber(245, 165, 36);
const QColor kReplayInk(27, 29, 36);

QFont font(qreal px, int weight, qreal spacing = 0)
{
	QFont f;
	f.setFamilies({QStringLiteral("Inter Display"), QStringLiteral("Inter"), QStringLiteral("Segoe UI"),
		       QStringLiteral("Helvetica Neue"), QStringLiteral("Arial")});
	f.setPixelSize(std::max(1, static_cast<int>(px)));
	f.setWeight(QFont::Weight(weight));
	f.setStyleStrategy(QFont::PreferAntialias);
	if (spacing != 0)
		f.setLetterSpacing(QFont::AbsoluteSpacing, spacing);
	return f;
}

QFont fit(const QString &text, qreal width, qreal max_px, int weight, qreal spacing = 0)
{
	QFont f = font(max_px, weight, spacing);
	const qreal advance = QFontMetricsF(f).horizontalAdvance(text);
	if (width > 0 && advance > width)
		f = font(std::max(max_px * 0.5, max_px * width / advance * 0.97), weight);
	return f;
}

QColor alpha(QColor c, int a)
{
	c.setAlpha(std::clamp(a, 0, 255));
	return c;
}

// Readable as a fill under white text, and distinct from the grass.
QColor team_tone(QColor c)
{
	for (int i = 0; i < 8 && c.lightnessF() > 0.55; ++i)
		c = c.darker(115);
	return c;
}

void text(QPainter &p, const QRectF &r, const QString &s, int align, const QColor &c, bool shadow = true)
{
	if (r.width() <= 0)
		return;
	const QString shown = QFontMetricsF(p.font()).elidedText(s, Qt::ElideRight, r.width());
	if (shadow) {
		p.setPen(QColor(0, 0, 0, 120 * c.alpha() / 255));
		p.drawText(r.translated(0, 1.5), align, shown);
	}
	p.setPen(c);
	p.drawText(r, align, shown);
}

void contained(QPainter &p, const QImage &image, const QRectF &r, qreal opacity = 1)
{
	if (image.isNull() || r.isEmpty())
		return;
	const QSizeF s = QSizeF(image.size()).scaled(r.size(), Qt::KeepAspectRatio);
	p.save();
	p.setOpacity(p.opacity() * opacity);
	p.drawImage(QRectF(r.center().x() - s.width() / 2, r.center().y() - s.height() / 2, s.width(), s.height()), image);
	p.restore();
}

QPainterPath rounded(const QRectF &r, qreal radius)
{
	QPainterPath path;
	path.addRoundedRect(r, radius, radius);
	return path;
}

void live_pill(QPainter &p, QPointF center, qreal h, const PanelView &v)
{
	p.setFont(font(h * 0.55, QFont::Bold, 0.5));
	const qreal tw = QFontMetricsF(p.font()).horizontalAdvance(v.status);
	const bool dotted = v.live && !v.replay;
	const qreal dot = dotted ? h * 0.3 : 0;
	const qreal gap = dotted ? dot * 0.8 : 0;
	const qreal w = tw + dot + gap + h * 0.9;
	const QRectF pill(center.x() - w / 2, center.y() - h / 2, w, h);
	p.fillPath(rounded(pill, h / 2), v.replay ? kReplayAmber : v.live ? kLiveRed : QColor(48, 52, 66));
	const qreal x = pill.center().x() - (tw + dot + gap) / 2;
	if (dotted) {
		p.save();
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(255, 255, 255, static_cast<int>(255 * v.blink)));
		p.drawEllipse(QRectF(x, pill.center().y() - dot / 2, dot, dot));
		p.restore();
	}
	text(p, QRectF(x + dot + gap, pill.top(), tw + 2, h), v.status, Qt::AlignVCenter | Qt::AlignLeft,
	     v.replay ? kReplayInk : Qt::white, false);
}

// Crests, names and score across the top of a panel.
void header(QPainter &p, const QRectF &r, const PanelView &v)
{
	p.fillPath(rounded(r, 14), kPanel);
	const qreal crest = r.height() * 0.72;
	const qreal pad = r.height() * 0.18;
	contained(p, v.home.logo, QRectF(r.left() + pad, r.center().y() - crest / 2, crest, crest));
	contained(p, v.away.logo, QRectF(r.right() - pad - crest, r.center().y() - crest / 2, crest, crest));
	// Team color ticks along the bottom edge.
	p.save();
	p.setClipPath(rounded(r, 14));
	p.fillRect(QRectF(r.left(), r.bottom() - 4, r.width() / 2, 4), v.home.color);
	p.fillRect(QRectF(r.center().x(), r.bottom() - 4, r.width() / 2, 4), v.away.color);
	p.restore();

	const qreal score_w = 170;
	const QRectF score(r.center().x() - score_w / 2, r.top() + 4, score_w, r.height() * 0.6);
	const bool scored = !v.home.score.isEmpty();
	p.setFont(font(r.height() * 0.44, QFont::Black));
	text(p, score, scored ? v.home.score + QStringLiteral(" - ") + v.away.score : QStringLiteral("vs"), Qt::AlignCenter,
	     Qt::white);
	live_pill(p, QPointF(r.center().x(), r.bottom() - r.height() * 0.22), r.height() * 0.26, v);

	const qreal name_left = r.left() + pad + crest + 14;
	const QRectF home_name(name_left, r.top(), score.left() - 10 - name_left, r.height());
	const QRectF away_name(score.right() + 10, r.top(), r.right() - pad - crest - 14 - score.right() - 10, r.height());
	p.setFont(fit(v.home.name.toUpper(), home_name.width(), r.height() * 0.3, QFont::Black, 0.5));
	text(p, home_name, v.home.name.toUpper(), Qt::AlignVCenter | Qt::AlignLeft, Qt::white);
	p.setFont(fit(v.away.name.toUpper(), away_name.width(), r.height() * 0.3, QFont::Black, 0.5));
	text(p, away_name, v.away.name.toUpper(), Qt::AlignVCenter | Qt::AlignRight, Qt::white);
}

void stat_strip(QPainter &p, const QRectF &r, const std::vector<StatRow> &rows)
{
	if (rows.empty())
		return;
	p.fillPath(rounded(r, 12), kPanel);
	const qreal cell = r.width() / rows.size();
	for (size_t i = 0; i < rows.size(); ++i) {
		const QRectF c(r.left() + cell * i, r.top(), cell, r.height());
		if (i > 0) {
			p.fillRect(QRectF(c.left(), c.top() + 10, 1, c.height() - 20), QColor(255, 255, 255, 40));
		}
		p.setFont(font(r.height() * 0.24, QFont::DemiBold, 1.5));
		text(p, QRectF(c.left(), c.top() + 4, c.width(), c.height() * 0.4), rows[i].label.toUpper(), Qt::AlignCenter,
		     QColor(255, 255, 255, 170), false);
		p.setFont(font(r.height() * 0.36, QFont::Black));
		text(p, QRectF(c.left(), c.top() + c.height() * 0.4, c.width(), c.height() * 0.55),
		     rows[i].home + QStringLiteral("  –  ") + rows[i].away, Qt::AlignCenter, Qt::white);
	}
}

// The stands, the advertising boards and the floodlit sky around a perspective court.
void draw_stadium(QPainter &p, const QRectF &area, const QPolygonF &field_quad, const QString &board_text)
{
	QLinearGradient sky(area.topLeft(), area.bottomLeft());
	sky.setColorAt(0, QColor(10, 12, 20));
	sky.setColorAt(1, QColor(26, 30, 42));
	p.fillPath(rounded(area, 16), sky);
	p.save();
	p.setClipPath(rounded(area, 16));
	// Rows of seats: thin bands above the far sideline.
	const qreal far_y = field_quad[0].y();
	for (int i = 0; i < 14; ++i) {
		const qreal y = area.top() + (far_y - 30 - area.top()) * i / 14.0;
		p.fillRect(QRectF(area.left(), y, area.width(), 3), QColor(255, 255, 255, 10 + i));
	}
	// Floodlight glow.
	for (const qreal x : {area.left() + area.width() * 0.12, area.right() - area.width() * 0.12}) {
		QRadialGradient glow(QPointF(x, area.top() + 10), area.width() * 0.25);
		glow.setColorAt(0, QColor(255, 255, 230, 60));
		glow.setColorAt(1, QColor(255, 255, 230, 0));
		p.fillRect(area, glow);
	}
	// The crowd: small dots in muted colors over the stands, placed the same way on
	// every frame so they do not flicker.
	uint32_t seed = 20261122;
	auto next = [&seed] {
		seed = seed * 1664525u + 1013904223u;
		return (seed >> 8) / 16777216.0;
	};
	const QColor crowd[] = {QColor(200, 205, 215), QColor(150, 155, 170), QColor(210, 60, 60), QColor(60, 110, 200),
				QColor(230, 200, 90), QColor(90, 95, 110)};
	p.setPen(Qt::NoPen);
	const qreal stand_bottom = far_y - 30;
	for (int i = 0; i < 1600; ++i) {
		const qreal t = next();
		const qreal y = area.top() + 8 + t * (stand_bottom - area.top() - 8);
		const qreal x = area.left() + next() * area.width();
		const qreal r = 1.2 + 1.6 * t;
		QColor c = crowd[static_cast<int>(next() * 6) % 6];
		c.setAlpha(static_cast<int>(70 + 90 * t));
		p.setBrush(c);
		p.drawEllipse(QPointF(x, y), r, r);
	}
	// Side stands, darker, running down towards the near corners.
	for (const bool left : {true, false}) {
		QPolygonF side;
		const QPointF far_corner = left ? field_quad[0] : field_quad[1];
		const QPointF near_corner = left ? field_quad[3] : field_quad[2];
		const qreal edge = left ? area.left() : area.right();
		side << QPointF(edge, far_y - 30) << QPointF(far_corner.x() + (left ? -34 : 34), far_y - 8)
		     << QPointF(near_corner.x() + (left ? -12 : 12), near_corner.y()) << QPointF(edge, near_corner.y());
		QLinearGradient shade(QPointF(edge, 0), QPointF(far_corner.x(), 0));
		shade.setColorAt(0, QColor(8, 10, 16, 235));
		shade.setColorAt(1, QColor(18, 22, 32, 200));
		p.setBrush(shade);
		p.drawPolygon(side);
	}
	// Advertising boards along the far sideline.
	const QRectF boards(field_quad[0].x() - 30, far_y - 26, field_quad[1].x() - field_quad[0].x() + 60, 18);
	p.fillRect(boards, QColor(16, 18, 26));
	p.setFont(font(11, QFont::Black, 2));
	const qreal step = QFontMetricsF(p.font()).horizontalAdvance(board_text) + 40;
	for (qreal x = boards.left() + 10; x < boards.right(); x += step)
		text(p, QRectF(x, boards.top(), step, boards.height()), board_text, Qt::AlignVCenter | Qt::AlignLeft,
		     QColor(255, 255, 255, 150), false);
	p.fillRect(QRectF(boards.left(), boards.bottom(), boards.width(), 2), QColor(255, 255, 255, 40));
	p.restore();
}

// --- the rink ---------------------------------------------------------------

constexpr qreal kFlatScale = 5; // flat rink pixels per foot
const QColor kIce(236, 243, 250);
const QColor kRed(206, 32, 41);
const QColor kBlue(29, 78, 216);

// Where the rink sits on screen. From above it is a rectangle; in perspective the flat
// rink is projected onto a trapezoid, the far boards shorter than the near ones.
struct Court {
	QRectF floor; // the flat rink, before projection
	bool perspective = false;
	QTransform project;

	QPointF flat(const RinkPoint &pt) const
	{
		return QPointF(floor.left() + pt.x * floor.width(), floor.top() + pt.y * floor.height());
	}
	QPointF map(const RinkPoint &pt) const { return perspective ? project.map(flat(pt)) : flat(pt); }
	qreal scale(const RinkPoint &pt) const { return perspective ? 0.72 + 0.34 * pt.y : 1.0; }
};

// The net a team shoots at: the home team the left one, the away team the right one.
RinkPoint net(bool home)
{
	const qreal from_end = (kRinkLength / 2 - kGoalLine) / kRinkLength;
	return home ? RinkPoint{from_end, 0.5} : RinkPoint{1.0 - from_end, 0.5};
}

QPainterPath rink_shape(const QRectF &f)
{
	const qreal r = 28 * f.width() / kRinkLength;
	QPainterPath path;
	path.addRoundedRect(f, r, r);
	return path;
}

// Ice, lines, circles, creases and nets, drawn on the flat rink.
void draw_ice(QPainter &p, const QRectF &f, const PanelView &v, qreal pen)
{
	const qreal s = f.width() / kRinkLength;
	auto at = [&](qreal x, qreal y) { return QPointF(f.left() + x * s, f.top() + y * s); };
	const QPainterPath shape = rink_shape(f);
	QLinearGradient ice(f.topLeft(), f.bottomLeft());
	ice.setColorAt(0, kIce.lighter(103));
	ice.setColorAt(1, kIce.darker(104));
	p.fillPath(shape, ice);
	p.save();
	p.setClipPath(shape);
	// A faint sheen and the home crest at center ice.
	QRadialGradient sheen(f.center(), f.width() * 0.5);
	sheen.setColorAt(0, QColor(255, 255, 255, 80));
	sheen.setColorAt(1, QColor(255, 255, 255, 0));
	p.fillRect(f, sheen);
	contained(p, v.home.logo, QRectF(f.center().x() - 14 * s, f.center().y() - 14 * s, 28 * s, 28 * s), 0.3);
	// Goal lines, blue lines and the red center line.
	const qreal goal = kRinkLength / 2 - kGoalLine;
	p.setPen(QPen(kRed, pen));
	p.drawLine(at(goal, 0), at(goal, kRinkWidth));
	p.drawLine(at(kRinkLength - goal, 0), at(kRinkLength - goal, kRinkWidth));
	p.setPen(QPen(kBlue, pen * 4));
	p.drawLine(at(75, 0), at(75, kRinkWidth));
	p.drawLine(at(125, 0), at(125, kRinkWidth));
	p.setPen(QPen(kRed, pen * 4));
	p.drawLine(at(100, 0), at(100, kRinkWidth));
	// Center circle and faceoff circles with their dots.
	p.setBrush(Qt::NoBrush);
	p.setPen(QPen(kBlue, pen));
	p.drawEllipse(at(100, kRinkWidth / 2), 15 * s, 15 * s);
	p.setPen(QPen(kRed, pen));
	for (const qreal x : {31.0, kRinkLength - 31}) {
		for (const qreal y : {20.5, kRinkWidth - 20.5}) {
			p.setBrush(Qt::NoBrush);
			p.drawEllipse(at(x, y), 15 * s, 15 * s);
			p.setBrush(kRed);
			p.drawEllipse(at(x, y), 1 * s, 1 * s);
		}
	}
	p.setBrush(kRed);
	for (const qreal x : {80.0, 120.0}) {
		for (const qreal y : {20.5, kRinkWidth - 20.5})
			p.drawEllipse(at(x, y), 1 * s, 1 * s);
	}
	p.setBrush(kBlue);
	p.drawEllipse(at(100, kRinkWidth / 2), 0.8 * s, 0.8 * s);
	// Creases and nets: the home team attacks the left one.
	for (const int side : {-1, 1}) {
		const qreal gx = side < 0 ? goal : kRinkLength - goal;
		QPainterPath crease;
		crease.moveTo(at(gx, kRinkWidth / 2 - 4));
		crease.arcTo(QRectF(at(gx - 6, kRinkWidth / 2 - 6), at(gx + 6, kRinkWidth / 2 + 6)), side < 0 ? 90 : 90,
			     side < 0 ? -180 : 180);
		crease.closeSubpath();
		p.setPen(QPen(kRed, pen * 0.8));
		p.setBrush(QColor(120, 170, 235, 150));
		p.drawPath(crease);
		const QRectF mesh = side < 0 ? QRectF(at(gx - 3.5, kRinkWidth / 2 - 3), at(gx, kRinkWidth / 2 + 3))
					     : QRectF(at(gx, kRinkWidth / 2 - 3), at(gx + 3.5, kRinkWidth / 2 + 3));
		p.setPen(QPen(kRed, pen * 1.2));
		p.setBrush(QColor(255, 255, 255, 200));
		p.drawRect(mesh);
	}
	p.restore();
	// The boards.
	p.setPen(QPen(QColor(30, 34, 44), pen * 3));
	p.setBrush(Qt::NoBrush);
	p.drawPath(shape);
}

Court draw_court(QPainter &p, const QRectF &area, const PanelView &v)
{
	Court court;
	if (v.court_view == CourtView::TopDown) {
		p.save();
		p.setClipPath(rounded(area, 16));
		p.fillRect(area, QColor(20, 24, 34));
		const qreal margin = area.height() * 0.07;
		const QRectF room = area.adjusted(margin, margin, -margin, -margin);
		qreal w = room.width(), h = w * kRinkWidth / kRinkLength;
		if (h > room.height()) {
			h = room.height();
			w = h * kRinkLength / kRinkWidth;
		}
		court.floor = QRectF(room.center().x() - w / 2, room.center().y() - h / 2, w, h);
		draw_ice(p, court.floor, v, 2.0);
		p.restore();
		return court;
	}
	court.perspective = true;
	court.floor = QRectF(0, 0, kRinkLength * kFlatScale, kRinkWidth * kFlatScale);
	const qreal near_inset = area.width() * 0.04, far_inset = area.width() * 0.16;
	const QPolygonF quad = {QPointF(area.left() + far_inset, area.top() + area.height() * 0.3),
				QPointF(area.right() - far_inset, area.top() + area.height() * 0.3),
				QPointF(area.right() - near_inset, area.bottom() - area.height() * 0.06),
				QPointF(area.left() + near_inset, area.bottom() - area.height() * 0.06)};
	QPolygonF flat;
	flat << court.floor.topLeft() << court.floor.topRight() << court.floor.bottomRight() << court.floor.bottomLeft();
	QTransform::quadToQuad(flat, quad, court.project);
	draw_stadium(p, area, quad, v.board_text);
	p.save();
	p.setClipPath(rounded(area, 16));
	p.setTransform(court.project, true);
	draw_ice(p, court.floor, v, 2.6);
	p.restore();
	return court;
}

void draw_puck(QPainter &p, const QPointF &c, qreal r)
{
	p.save();
	p.setPen(QPen(QColor(90, 90, 100), 1));
	p.setBrush(QColor(15, 15, 18));
	p.drawEllipse(c, r, r * 0.55);
	p.restore();
}

void draw_shot(QPainter &p, const Court &court, const ShotDot &d, const QColor &team)
{
	const QPointF at = court.map(d.at);
	const qreal s = court.scale(d.at);
	const qreal squash = court.perspective ? 0.8 : 1.0;
	p.save();
	p.setOpacity(d.recency < 12 ? 1.0 : 0.75);
	switch (d.kind) {
	case PlayKind::Goal:
		p.setPen(QPen(Qt::white, 2.4));
		p.setBrush(team.lighter(110));
		p.drawEllipse(at, 12 * s, 12 * s * squash);
		p.setPen(Qt::NoPen);
		p.setBrush(Qt::white);
		p.drawEllipse(at, 4 * s, 4 * s * squash);
		break;
	case PlayKind::Shot:
		p.setPen(QPen(Qt::white, 1.6));
		p.setBrush(team.lighter(118));
		p.drawEllipse(at, 7.5 * s, 7.5 * s * squash);
		break;
	case PlayKind::Missed:
		p.setPen(QPen(team, 2.6 * s));
		p.setBrush(QColor(255, 255, 255, 120));
		p.drawEllipse(at, 6.5 * s, 6.5 * s * squash);
		break;
	default: {
		const qreal r = 5.5 * s;
		p.setPen(QPen(team, 2.6 * s, Qt::SolidLine, Qt::RoundCap));
		p.drawLine(at + QPointF(-r, -r), at + QPointF(r, r));
		p.drawLine(at + QPointF(-r, r), at + QPointF(r, -r));
		break;
	}
	}
	p.restore();
}

// The latest shot: a pulsing ring and its tag (team on its color, then what happened).
void draw_latest(QPainter &p, const Court &court, const ShotDot &d, const PanelView &v, const QColor &team,
		 const QRectF &area)
{
	const QPointF at = court.map(d.at);
	const qreal s = court.scale(d.at);
	p.save();
	const qreal grow = (16 + 30 * v.pulse) * s;
	p.setPen(QPen(alpha(Qt::white, static_cast<int>(230 * (1 - v.pulse))), 3));
	p.setBrush(Qt::NoBrush);
	p.drawEllipse(at, grow, grow * (court.perspective ? 0.7 : 1.0));
	p.restore();
	if (v.caption.isEmpty())
		return;
	const QString top = v.latest_team.toUpper();
	const QFont top_font = font(19, QFont::Black, 0.5), bottom_font = font(16, QFont::Bold);
	const qreal w = std::min<qreal>(std::max(QFontMetricsF(top_font).horizontalAdvance(top),
						 QFontMetricsF(bottom_font).horizontalAdvance(v.caption)) + 30,
					400);
	const qreal h_top = 32, h_bottom = 28;
	const QRectF candidates[] = {QRectF(at.x() - w - 20, at.y() - h_top - h_bottom / 2, w, h_top + h_bottom),
				     QRectF(at.x() + 20, at.y() - h_top - h_bottom / 2, w, h_top + h_bottom),
				     QRectF(at.x() - w / 2, at.y() - 34 - h_top - h_bottom, w, h_top + h_bottom),
				     QRectF(at.x() - w / 2, at.y() + 34, w, h_top + h_bottom)};
	const QRectF bounds = area.adjusted(10, 10, -10, -10);
	// Prefer the side towards the middle of the court.
	const bool towards_left = at.x() > area.center().x();
	QRectF tag = candidates[towards_left ? 0 : 1];
	for (const int i : {towards_left ? 0 : 1, towards_left ? 1 : 0, 2, 3}) {
		if (bounds.contains(candidates[i])) {
			tag = candidates[i];
			break;
		}
	}
	tag.moveLeft(std::clamp(tag.left(), bounds.left(), bounds.right() - tag.width()));
	tag.moveTop(std::clamp(tag.top(), bounds.top(), bounds.bottom() - tag.height()));
	const QRectF top_rect(tag.left(), tag.top(), tag.width(), h_top);
	const QRectF bottom_rect(tag.left(), tag.top() + h_top, tag.width(), h_bottom);
	p.save();
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(0, 0, 0, 90));
	p.drawRoundedRect(tag.translated(0, 4), 8, 8);
	p.setBrush(team);
	p.drawRoundedRect(top_rect, 8, 8);
	p.drawRect(top_rect.adjusted(0, h_top / 2, 0, 0));
	p.setBrush(QColor(14, 16, 22, 240));
	p.drawRoundedRect(bottom_rect, 8, 8);
	p.drawRect(bottom_rect.adjusted(0, 0, 0, -h_bottom / 2));
	p.restore();
	p.setFont(top_font);
	text(p, top_rect.adjusted(14, 0, -14, 0), top, Qt::AlignVCenter | Qt::AlignLeft, Qt::white);
	p.setFont(bottom_font);
	text(p, bottom_rect.adjusted(14, 0, -14, 0), v.caption, Qt::AlignVCenter | Qt::AlignLeft, QColor(255, 255, 255, 230),
	     false);
}

void paint_shot_chart(QPainter &p, const PanelView &v)
{
	const QRectF area(0, 0, kW, 600);
	const Court court = draw_court(p, area, v);
	std::vector<const ShotDot *> order;
	for (const ShotDot &d : v.shots)
		order.push_back(&d);
	std::stable_sort(order.begin(), order.end(), [](auto *a, auto *b) { return a->recency > b->recency; });
	const ShotDot *latest = nullptr;
	for (const ShotDot *d : order) {
		draw_shot(p, court, *d, team_tone(d->home ? v.home.color : v.away.color));
		if (d->recency == 0)
			latest = d;
	}
	if (latest) {
		const QColor team = team_tone(latest->home ? v.home.color : v.away.color);
		if (v.ball_progress < 1.0) {
			// The puck slides from the shot to the net.
			const double t = v.ball_progress * v.ball_progress * (3 - 2 * v.ball_progress);
			const RinkPoint to = net(latest->home);
			const RinkPoint now{latest->at.x + (to.x - latest->at.x) * t, latest->at.y + (to.y - latest->at.y) * t};
			const QPointF from = court.map(latest->at);
			p.save();
			p.setPen(QPen(QColor(20, 20, 30, 120), 2, Qt::DashLine));
			p.drawLine(from, court.map(now));
			p.restore();
			draw_puck(p, court.map(now), 7 * court.scale(now));
		} else {
			draw_latest(p, court, *latest, v, team, area);
		}
	} else if (!v.no_shots.isEmpty()) {
		const QRectF r(area.center().x() - 260, area.center().y() - 28, 520, 56);
		p.fillPath(rounded(r, 28), QColor(0, 0, 0, 150));
		p.setFont(font(20, QFont::DemiBold));
		text(p, r, v.no_shots, Qt::AlignCenter, Qt::white);
	}
	stat_strip(p, QRectF(0, 612, kW, 70), v.strip);
	if (v.replay)
		live_pill(p, QPointF(kW / 2.0, 30), 34, v);
}

// --- the other panels ---------------------------------------------------------

void kind_icon(QPainter &p, const FeedLine &line, const QPointF &c, qreal r, const QColor &team)
{
	p.save();
	auto badge = [&](const QColor &fill, const QString &label, const QColor &ink) {
		p.setPen(Qt::NoPen);
		p.setBrush(fill);
		p.drawEllipse(c, r * 1.15, r * 1.15);
		p.setFont(font(r * 0.95, QFont::Black));
		p.setPen(ink);
		p.drawText(QRectF(c.x() - r * 1.3, c.y() - r * 1.2, r * 2.6, r * 2.4), Qt::AlignCenter, label);
	};
	switch (line.kind) {
	case PlayKind::Goal:
		badge(team.lighter(115), QStringLiteral("G"), Qt::white);
		break;
	case PlayKind::Shot:
		p.setPen(QPen(Qt::white, 1.6));
		p.setBrush(team.lighter(118));
		p.drawEllipse(c, r * 0.75, r * 0.75);
		break;
	case PlayKind::Missed:
	case PlayKind::Blocked:
		p.setPen(QPen(team.lighter(150), 2.4));
		p.setBrush(Qt::NoBrush);
		p.drawEllipse(c, r * 0.8, r * 0.8);
		break;
	case PlayKind::Penalty:
		badge(QColor(250, 204, 21), QStringLiteral("P"), kInk);
		break;
	case PlayKind::Hit:
		badge(QColor(100, 110, 130), QStringLiteral("!"), Qt::white);
		break;
	case PlayKind::Faceoff:
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(15, 15, 18));
		p.drawEllipse(c, r * 0.8, r * 0.45);
		break;
	case PlayKind::PeriodStart:
	case PlayKind::PeriodEnd:
	case PlayKind::Stoppage:
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(255, 255, 255, 200));
		p.drawRect(QRectF(c.x() - r * 0.55, c.y() - r * 0.7, r * 0.38, r * 1.4));
		p.drawRect(QRectF(c.x() + r * 0.17, c.y() - r * 0.7, r * 0.38, r * 1.4));
		break;
	default:
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(255, 255, 255, 120));
		p.drawEllipse(c, r * 0.3, r * 0.3);
		break;
	}
	p.restore();
}

void paint_feed(QPainter &p, const PanelView &v)
{
	const QSize size = panel_natural_size(PanelContent::Feed, v.rows ? v.rows : v.feed.size());
	const QRectF body(0, 0, size.width(), size.height());
	p.fillPath(rounded(body, 16), kPanel);
	contained(p, v.home.logo, QRectF(18, 12, 34, 34));
	contained(p, v.away.logo, QRectF(body.right() - 52, 12, 34, 34));
	p.setFont(font(20, QFont::Black, 1));
	const QString title = v.home.score.isEmpty() ? v.feed_title
						     : v.home.abbreviation + QStringLiteral("  ") + v.home.score +
							       QStringLiteral(" - ") + v.away.score + QStringLiteral("  ") +
							       v.away.abbreviation;
	text(p, QRectF(60, 8, body.width() - 120, 42), title, Qt::AlignCenter, Qt::white);
	live_pill(p, QPointF(body.center().x(), 58), 18, v);
	const qreal top = 74, row_h = 78;
	for (size_t i = 0; i < v.feed.size(); ++i) {
		const FeedLine &line = v.feed[i];
		const QRectF row(12, top + row_h * i, body.width() - 24, row_h - 6);
		const QColor team = line.side > 0 ? team_tone(v.home.color) : line.side < 0 ? team_tone(v.away.color)
											      : QColor(90, 96, 112);
		p.save();
		p.setOpacity(i == 0 ? 1.0 : std::max(0.45, 0.92 - 0.09 * i));
		p.fillPath(rounded(row, 10), i == 0 ? QColor(255, 255, 255, 26) : QColor(255, 255, 255, 10));
		p.fillRect(QRectF(row.left(), row.top() + 8, 4, row.height() - 16), team);
		kind_icon(p, line, QPointF(row.left() + 40, row.top() + 24), 11, team);
		p.setFont(fit(line.clock, 66, 14, QFont::Black));
		text(p, QRectF(row.left() + 7, row.top() + 40, 66, 22), line.clock, Qt::AlignCenter, QColor(255, 255, 255, 200),
		     false);
		QFont body_font = font(i == 0 ? 17 : 15, i == 0 ? QFont::DemiBold : QFont::Medium);
		p.setFont(body_font);
		const QRectF text_rect(row.left() + 82, row.top() + 4, row.width() - 92, row.height() - 8);
		p.setPen(Qt::white);
		p.drawText(text_rect, Qt::AlignVCenter | Qt::AlignLeft | Qt::TextWordWrap,
			   QFontMetricsF(body_font).elidedText(line.text, Qt::ElideRight, text_rect.width() * 2.6));
		p.restore();
	}
}

void paint_stats(QPainter &p, const PanelView &v)
{
	header(p, QRectF(0, 0, kW, 84), v);
	const QRectF body(0, 96, kW, 64.0 * std::max<size_t>(v.stats.size(), 1) + 24);
	p.fillPath(rounded(body, 16), kPanel);
	const qreal row_h = 64;
	for (size_t i = 0; i < v.stats.size(); ++i) {
		const StatRow &s = v.stats[i];
		const QRectF row(40, body.top() + 12 + row_h * i, kW - 80, row_h);
		// "41%  (39/79)": the share big, the made/attempted after it smaller.
		auto value = [&](const QString &v, bool right) {
			const QRectF r = right ? QRectF(row.right() - 280, row.top(), 280, 34) : QRectF(row.left(), row.top(), 280, 34);
			const qsizetype cut = v.indexOf(QStringLiteral("  ("));
			const QString big = cut < 0 ? v : v.left(cut), small = cut < 0 ? QString() : v.mid(cut + 2);
			const QFont big_font = font(26, QFont::Black), small_font = font(17, QFont::DemiBold);
			const qreal bw = QFontMetricsF(big_font).horizontalAdvance(big) + 8;
			const qreal sw = QFontMetricsF(small_font).horizontalAdvance(small);
			const qreal x = right ? r.right() - bw - sw : r.left();
			p.setFont(big_font);
			text(p, QRectF(x, r.top(), bw, r.height()), big, Qt::AlignLeft | Qt::AlignVCenter, Qt::white);
			p.setFont(small_font);
			text(p, QRectF(x + bw, r.top() + 2, sw + 2, r.height()), small, Qt::AlignLeft | Qt::AlignVCenter,
			     QColor(255, 255, 255, 160), false);
		};
		value(s.home, false);
		value(s.away, true);
		p.setFont(font(17, QFont::DemiBold, 1.5));
		text(p, QRectF(row.left() + 280, row.top(), row.width() - 560, 34), s.label.toUpper(), Qt::AlignCenter,
		     QColor(255, 255, 255, 190), false);
		const QRectF bar(row.left(), row.top() + 40, row.width(), 10);
		p.fillPath(rounded(bar, 5), QColor(255, 255, 255, 30));
		const qreal gap = 6;
		const qreal hw = (bar.width() - gap) * std::clamp(s.home_share, 0.0, 1.0);
		const qreal aw = bar.width() - gap - hw;
		const bool home_leads = s.home_share > 0.5, away_leads = s.home_share < 0.5;
		p.fillPath(rounded(QRectF(bar.left(), bar.top(), hw, bar.height()), 5),
			   home_leads ? team_tone(v.home.color).lighter(115) : alpha(team_tone(v.home.color), 150));
		p.fillPath(rounded(QRectF(bar.right() - aw, bar.top(), aw, bar.height()), 5),
			   away_leads ? team_tone(v.away.color).lighter(115) : alpha(team_tone(v.away.color), 150));
	}
}

// Score by period: a row per team, a column per period (overtime and shootout too) and the total.
void paint_linescore(QPainter &p, const PanelView &v)
{
	const QRectF body(0, 0, kW, 214);
	p.fillPath(rounded(body, 16), kPanel);
	const size_t n = std::max<size_t>(v.period_names.size(), 3);
	const qreal name_w = 360, total_w = 120;
	const qreal col_w = (body.width() - name_w - total_w - 30) / n;
	const qreal head_h = 50, row_h = 76;
	p.setFont(font(16, QFont::Bold, 1.5));
	for (size_t i = 0; i < n; ++i) {
		const QString label = i < v.period_names.size() ? v.period_names[i] : QString::number(i + 1);
		text(p, QRectF(name_w + col_w * i, 6, col_w, head_h - 6), label, Qt::AlignCenter, QColor(255, 255, 255, 150),
		     false);
	}
	text(p, QRectF(body.right() - total_w - 20, 6, total_w, head_h - 6), v.total_label, Qt::AlignCenter,
	     QColor(255, 255, 255, 190), false);
	for (int side = 0; side < 2; ++side) {
		const bool home = side == 1; // away on top, as on the scoreboard of the arena
		const PanelTeam &team = home ? v.home : v.away;
		const auto &periods = home ? v.home_periods : v.away_periods;
		const QRectF row(10, head_h + row_h * side, body.width() - 20, row_h - 6);
		p.fillPath(rounded(row, 10), QColor(255, 255, 255, side ? 18 : 10));
		p.fillRect(QRectF(row.left(), row.top() + 10, 5, row.height() - 20), team_tone(team.color));
		contained(p, team.logo, QRectF(row.left() + 20, row.top() + 8, row.height() - 16, row.height() - 16));
		const qreal tx = row.left() + 20 + row.height();
		p.setFont(fit(team.name.toUpper(), name_w - tx - 10, 22, QFont::Black, 0.5));
		text(p, QRectF(tx, row.top() + 4, name_w - tx - 10, row.height() * 0.6), team.name.toUpper(),
		     Qt::AlignLeft | Qt::AlignVCenter, Qt::white);
		p.setFont(font(14, QFont::DemiBold));
		text(p, QRectF(tx, row.top() + row.height() * 0.56, name_w - tx - 10, row.height() * 0.38),
		     home ? v.home_record : v.away_record, Qt::AlignLeft | Qt::AlignVCenter, QColor(255, 255, 255, 150), false);
		p.setFont(font(26, QFont::Bold));
		for (size_t i = 0; i < periods.size() && i < n; ++i)
			text(p, QRectF(name_w + col_w * i, row.top(), col_w, row.height()), periods[i], Qt::AlignCenter,
			     QColor(255, 255, 255, 220), false);
		const QRectF total(body.right() - total_w - 20, row.top() + 8, total_w, row.height() - 16);
		p.fillPath(rounded(total, 10), team_tone(team.color));
		p.setFont(font(32, QFont::Black));
		text(p, total, team.score.isEmpty() ? QStringLiteral("-") : team.score, Qt::AlignCenter, Qt::white);
	}
}

// The home team's chance to win through the game, or the lead when there is no chance.
void paint_win_probability(QPainter &p, const PanelView &v)
{
	const QRectF body(0, 0, kW, 200);
	p.fillPath(rounded(body, 16), kPanel);
	p.setFont(font(15, QFont::Black, 2));
	text(p, QRectF(24, 8, 600, 30), v.chance_title.toUpper(), Qt::AlignLeft | Qt::AlignVCenter, QColor(255, 255, 255, 190),
	     false);
	if (v.replay) {
		p.setFont(font(22 * 0.55, QFont::Bold, 0.5));
		const qreal w = QFontMetricsF(p.font()).horizontalAdvance(v.status) + 22 * 0.9;
		live_pill(p, QPointF(body.right() - 24 - w / 2, 23), 22, v);
	}
	const QRectF plot(120, 46, body.width() - 150, body.height() - 62);
	const qreal mid = plot.center().y();
	const QColor home = team_tone(v.home.color).lighter(120), away = team_tone(v.away.color).lighter(120);
	contained(p, v.home.logo, QRectF(20, plot.top(), 40, plot.height() / 2 - 4));
	contained(p, v.away.logo, QRectF(20, mid + 4, 40, plot.height() / 2 - 4));
	p.setFont(font(18, QFont::Black));
	text(p, QRectF(62, plot.top(), 56, plot.height() / 2 - 4), v.home_chance, Qt::AlignCenter, Qt::white, false);
	text(p, QRectF(62, mid + 4, 56, plot.height() / 2 - 4), v.away_chance, Qt::AlignCenter, Qt::white, false);
	p.save();
	p.setPen(QPen(QColor(255, 255, 255, 50), 1, Qt::DashLine));
	p.drawLine(QPointF(plot.left(), mid), QPointF(plot.right(), mid));
	p.restore();
	if (!v.chance.empty()) {
		const size_t n = v.chance.size();
		auto point = [&](size_t i) {
			const qreal x = plot.left() + plot.width() * (n > 1 ? qreal(i) / (n - 1) : 0);
			return QPointF(x, plot.bottom() - plot.height() * std::clamp(v.chance[i], 0.0, 1.0));
		};
		// Fill above the middle in the home color, below it in the away one.
		for (int side = 0; side < 2; ++side) {
			QPainterPath area;
			area.moveTo(plot.left(), mid);
			for (size_t i = 0; i < n; ++i) {
				QPointF pt = point(i);
				pt.setY(side == 0 ? std::min(pt.y(), mid) : std::max(pt.y(), mid));
				area.lineTo(pt);
			}
			area.lineTo(point(n - 1).x(), mid);
			area.closeSubpath();
			p.fillPath(area, alpha(side == 0 ? home : away, 120));
		}
		QPainterPath line;
		line.moveTo(point(0));
		for (size_t i = 1; i < n; ++i)
			line.lineTo(point(i));
		p.save();
		p.setPen(QPen(Qt::white, 2.4));
		p.setBrush(Qt::NoBrush);
		p.drawPath(line);
		p.setPen(Qt::NoPen);
		p.setBrush(Qt::white);
		p.drawEllipse(point(n - 1), 5, 5);
		p.restore();
	} else if (v.lead.size() > 1) {
		int most = 1;
		for (int lead : v.lead)
			most = std::max(most, std::abs(lead));
		const size_t n = v.lead.size();
		const qreal step = plot.width() / n;
		for (size_t i = 0; i < n; ++i) {
			const int lead = v.lead[i];
			if (lead == 0)
				continue;
			const qreal h = plot.height() / 2 * std::abs(lead) / most;
			p.fillRect(QRectF(plot.left() + step * i, lead > 0 ? mid - h : mid, std::max<qreal>(step * 0.8, 1), h),
				   lead > 0 ? home : away);
		}
	}
}

void leader_cell(QPainter &p, const QRectF &r, const LeaderCell &cell, const QColor &team, bool right)
{
	const qreal d = r.height() - 12;
	const QRectF photo(right ? r.right() - d - 6 : r.left() + 6, r.top() + 6, d, d);
	p.save();
	p.setPen(Qt::NoPen);
	p.setBrush(team);
	p.drawEllipse(photo);
	if (!cell.photo.isNull()) {
		QPainterPath clip;
		clip.addEllipse(photo);
		p.setClipPath(clip);
		const QSizeF s = QSizeF(cell.photo.size()).scaled(photo.size(), Qt::KeepAspectRatioByExpanding);
		p.drawImage(QRectF(photo.center().x() - s.width() / 2, photo.bottom() - s.height(), s.width(), s.height()),
			    cell.photo);
	}
	p.restore();
	const QRectF words = right ? QRectF(r.left(), r.top(), photo.left() - 14 - r.left(), r.height())
				   : QRectF(photo.right() + 14, r.top(), r.right() - photo.right() - 14, r.height());
	p.setFont(font(40, QFont::Black));
	text(p, QRectF(words.left(), words.top() + 4, words.width(), words.height() * 0.58), cell.value,
	     (right ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, Qt::white);
	p.setFont(fit(cell.name, words.width(), 18, QFont::DemiBold));
	text(p, QRectF(words.left(), words.top() + words.height() * 0.58, words.width(), words.height() * 0.34), cell.name,
	     (right ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, QColor(255, 255, 255, 210), false);
}

void paint_leaders(QPainter &p, const PanelView &v)
{
	header(p, QRectF(0, 0, kW, 84), v);
	const qreal row_h = 112;
	const QRectF body(0, 96, kW, row_h * std::max<size_t>(v.leaders.size(), 1) + 12);
	p.fillPath(rounded(body, 16), kPanel);
	for (size_t i = 0; i < v.leaders.size(); ++i) {
		const LeaderRow &row = v.leaders[i];
		const QRectF r(14, body.top() + 6 + row_h * i, kW - 28, row_h - 6);
		if (i % 2)
			p.fillPath(rounded(r, 10), QColor(255, 255, 255, 8));
		const qreal mid_w = 200;
		leader_cell(p, QRectF(r.left(), r.top(), (r.width() - mid_w) / 2, r.height()), row.home, team_tone(v.home.color),
			    false);
		leader_cell(p, QRectF(r.right() - (r.width() - mid_w) / 2, r.top(), (r.width() - mid_w) / 2, r.height()),
			    row.away, team_tone(v.away.color), true);
		p.setFont(font(16, QFont::Black, 2));
		text(p, QRectF(r.center().x() - mid_w / 2, r.top(), mid_w, r.height()), row.category.toUpper(), Qt::AlignCenter,
		     QColor(255, 255, 255, 170), false);
	}
}

void paint_table(QPainter &p, const PanelView &v)
{
	const qreal row_h = 46, top = 64;
	const QRectF body(0, 0, kW * 0.62, top + row_h * v.table.size() + 14);
	p.fillPath(rounded(body, 16), kPanel);
	p.setFont(fit(v.table_title.toUpper(), body.width() * 0.5, 22, QFont::Black, 1.5));
	text(p, QRectF(24, 8, body.width() * 0.5, 48), v.table_title.toUpper(), Qt::AlignLeft | Qt::AlignVCenter, Qt::white);
	const qreal cols[5] = {0.6, 0.68, 0.77, 0.86, 0.95};
	p.setFont(font(15, QFont::Bold, 1));
	for (int c = 0; c < 5; ++c)
		text(p, QRectF(body.width() * cols[c] - 34, 8, 68, 48), v.table_header[c], Qt::AlignCenter,
		     QColor(255, 255, 255, 150), false);
	for (size_t i = 0; i < v.table.size(); ++i) {
		const TableRow &r = v.table[i];
		const QRectF row(10, top + row_h * i, body.width() - 20, row_h);
		if (r.highlighted)
			p.fillPath(rounded(row.adjusted(0, 2, 0, -2), 8), QColor(255, 255, 255, 34));
		else if (i % 2)
			p.fillRect(row.adjusted(0, 2, 0, -2), QColor(255, 255, 255, 8));
		p.setFont(font(18, QFont::Bold));
		text(p, QRectF(row.left() + 10, row.top(), 34, row.height()), r.rank, Qt::AlignCenter, Qt::white, false);
		contained(p, r.logo, QRectF(row.left() + 50, row.top() + 7, row.height() - 14, row.height() - 14));
		p.setFont(font(19, r.highlighted ? QFont::Black : QFont::DemiBold));
		text(p, QRectF(row.left() + 50 + row.height(), row.top(), body.width() * cols[0] - 110 - row.height(), row.height()),
		     r.name, Qt::AlignVCenter | Qt::AlignLeft, Qt::white, false);
		const QString values[5] = {r.played, r.wins, r.losses, r.ot_losses, r.points};
		for (int c = 0; c < 5; ++c) {
			p.setFont(font(c == 4 ? 20 : 18, c == 4 ? QFont::Black : QFont::Medium));
			text(p, QRectF(body.width() * cols[c] - 34, row.top(), 68, row.height()), values[c], Qt::AlignCenter,
			     c == 4 ? QColor(Qt::white) : QColor(255, 255, 255, 210), false);
		}
	}
}

void paint_round(QPainter &p, const PanelView &v)
{
	const QSize size = panel_natural_size(PanelContent::Round, v.rows ? v.rows : v.round.size());
	const QRectF body(0, 0, size.width(), size.height());
	p.fillPath(rounded(body, 16), kPanel);
	p.setFont(fit(v.round_title.toUpper(), body.width() - 48, 22, QFont::Black, 1.5));
	text(p, QRectF(24, 8, body.width() - 48, 48), v.round_title.toUpper(), Qt::AlignLeft | Qt::AlignVCenter, Qt::white);
	const qreal row_h = 60, top = 64;
	for (size_t i = 0; i < v.round.size(); ++i) {
		const RoundRow &r = v.round[i];
		const QRectF row(10, top + row_h * i, body.width() - 20, row_h - 6);
		p.fillPath(rounded(row, 10), r.highlighted ? QColor(255, 255, 255, 34) : QColor(255, 255, 255, 10));
		const qreal cx = row.center().x();
		const QRectF score(cx - 52, row.top() + 6, 104, row.height() * 0.6);
		p.fillPath(rounded(score, 8), r.live ? QColor(225, 29, 46, 220) : QColor(40, 44, 58));
		p.setFont(font(20, QFont::Black));
		text(p, score, r.center, Qt::AlignCenter, Qt::white, false);
		p.setFont(font(12, QFont::Bold, 0.5));
		text(p, QRectF(score.left() - 10, score.bottom(), score.width() + 20, row.bottom() - score.bottom()), r.status,
		     Qt::AlignCenter, r.live ? QColor(252, 165, 165) : QColor(255, 255, 255, 160), false);
		contained(p, r.home_logo, QRectF(score.left() - 46, row.top() + 10, 34, row.height() - 20));
		contained(p, r.away_logo, QRectF(score.right() + 12, row.top() + 10, 34, row.height() - 20));
		p.setFont(fit(r.home, score.left() - 60 - row.left() - 10, 18, QFont::DemiBold));
		text(p, QRectF(row.left() + 10, row.top(), score.left() - 60 - row.left() - 10, row.height()), r.home,
		     Qt::AlignVCenter | Qt::AlignRight, Qt::white, false);
		p.setFont(fit(r.away, row.right() - 10 - (score.right() + 58), 18, QFont::DemiBold));
		text(p, QRectF(score.right() + 58, row.top(), row.right() - 10 - (score.right() + 58), row.height()), r.away,
		     Qt::AlignVCenter | Qt::AlignLeft, Qt::white, false);
	}
}

} // namespace

QSize panel_natural_size(PanelContent content, size_t rows)
{
	rows = std::max<size_t>(rows, 1);
	switch (content) {
	case PanelContent::ShotChart:
		return {1000, 682};
	case PanelContent::Feed:
		return {560, static_cast<int>(74 + 78 * rows + 8)};
	case PanelContent::Stats:
		return {1000, 96 + 64 * 8 + 24};
	case PanelContent::Linescore:
		return {1000, 214};
	case PanelContent::WinProbability:
		return {1000, 200};
	case PanelContent::Leaders:
		return {1000, 96 + 112 * 3 + 12};
	case PanelContent::Table:
		return {620, static_cast<int>(64 + 46 * rows + 14)};
	case PanelContent::Round:
		return {620, static_cast<int>(64 + 60 * rows + 8)};
	}
	return {1000, 682};
}

QImage paint_panel(const PanelView &view, QSize size)
{
	QImage image(size, QImage::Format_ARGB32_Premultiplied);
	image.fill(Qt::transparent);
	if (size.isEmpty())
		return image;
	size_t rows = view.table.size();
	if (view.content == PanelContent::Feed)
		rows = view.feed.size();
	else if (view.content == PanelContent::Round)
		rows = view.round.size();
	if (view.rows > 0)
		rows = view.rows;
	const QSize natural = panel_natural_size(view.content, rows);
	QPainter p(&image);
	p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
	p.scale(qreal(size.width()) / natural.width(), qreal(size.height()) / natural.height());

	if (!view.has_data) {
		const QRectF r(natural.width() / 2.0 - 280, natural.height() / 2.0 - 36, 560, 72);
		p.fillPath(rounded(r, 36), kPanel);
		p.setFont(font(24, QFont::DemiBold));
		text(p, r, view.message, Qt::AlignCenter, Qt::white);
		return image;
	}
	switch (view.content) {
	case PanelContent::ShotChart:
		paint_shot_chart(p, view);
		break;
	case PanelContent::Feed:
		paint_feed(p, view);
		break;
	case PanelContent::Stats:
		paint_stats(p, view);
		break;
	case PanelContent::Linescore:
		paint_linescore(p, view);
		break;
	case PanelContent::WinProbability:
		paint_win_probability(p, view);
		break;
	case PanelContent::Leaders:
		paint_leaders(p, view);
		break;
	case PanelContent::Table:
		paint_table(p, view);
		break;
	case PanelContent::Round:
		paint_round(p, view);
		break;
	}
	return image;
}

} // namespace hscore::render
