// Render adapter: Qt only, no OBS. The hockey panels: the shot map on the rink, the
// play-by-play, the team stats, the score by period, the goal difference (or win
// probability), the game leaders, the standings and the results of the day.
#pragma once

#include "core/rink.hpp"

#include <QColor>
#include <QImage>
#include <QSize>
#include <QString>

#include <vector>

namespace hscore::render {

enum class PanelContent { ShotChart, Feed, Stats, Linescore, WinProbability, Leaders, Table, Round };

// How the rink is drawn: from above, or tilted like a TV camera in the stands.
enum class CourtView { TopDown, Perspective };

struct PanelTeam {
	QString name;
	QString abbreviation;
	QImage logo;
	QColor color; // always valid: the adapter picks a fallback
	QString score; // empty before tip-off
};

// One shot attempt drawn on the rink.
struct ShotDot {
	RinkPoint at;
	bool home = true; // the shooting team
	PlayKind kind = PlayKind::Shot; // goal, saved shot, miss or block
	int recency = 0; // 0 = the latest shot
};

struct StatRow {
	QString label;
	QString home;
	QString away;
	double home_share = 0.5; // 0..1, the bar split
};

struct TableRow {
	QString rank;
	QString name;
	QImage logo;
	QString played, wins, losses, ot_losses, points;
	bool highlighted = false;
};

struct FeedLine {
	QString clock; // "2P 12:31"
	QString text;
	PlayKind kind = PlayKind::Other;
	int side = 0;  // 1 home, -1 away, 0 neither
	int points = 0;
};

struct LeaderCell {
	QString name;
	QString value;
	QImage photo;
};

struct LeaderRow {
	QString category; // "GOLES"
	LeaderCell home, away;
};

struct RoundRow {
	QString home, away;
	QImage home_logo, away_logo;
	QString center; // "5 - 3" or "19:30"
	QString status; // "2P 12:31", "FINAL", "HOY"
	bool live = false;
	bool highlighted = false;
};

// Everything one frame shows, texts already localized.
struct PanelView {
	PanelContent content = PanelContent::ShotChart;
	bool has_data = false;
	QString message; // shown alone when !has_data

	PanelTeam home, away;
	QString status; // "2P 12:31", "INTERMEDIO", "SÁB 22 NOV 21:00"
	bool live = false;
	// A play on replay from the dock: `status` reads "REPETICIÓN · 2P 12:31" and is drawn
	// in amber; the rink and the win probability show it as a badge of their own.
	bool replay = false;
	double blink = 1.0; // live dot
	double pulse = 0.0; // 0..1, the latest shot's ring

	// For list panels, the rows the source is sized for (0: as many as there are).
	size_t rows = 0;

	// Shot chart.
	CourtView court_view = CourtView::TopDown;
	std::vector<ShotDot> shots;
	QString caption;     // the latest attempt: "Gol · 2P 12:31 · C. McDavid"
	QString latest_team; // its team, over the caption
	double ball_progress = 1.0; // the puck sliding from the latest shot to the net (1: it is there)
	std::vector<StatRow> strip; // 4 key stats under the rink
	QString no_shots;           // shown on the rink while there are none
	QString board_text;         // arena boards in perspective

	// Live play-by-play.
	QString feed_title;
	std::vector<FeedLine> feed;

	// Stats.
	std::vector<StatRow> stats;

	// Score by period.
	std::vector<QString> period_names; // "1", "2", "3", "PR", "SO"
	std::vector<QString> home_periods, away_periods;
	QString total_label;
	QString home_record, away_record;

	// Win probability (or the lead when the feed has no probability).
	QString chance_title;
	std::vector<double> chance;  // home share 0..1 per play
	std::vector<int> lead;       // home lead per scoring play, when `chance` is empty
	QString home_chance, away_chance; // "74%"

	// Leaders.
	std::vector<LeaderRow> leaders;

	// Table.
	QString table_title;
	std::vector<TableRow> table;
	QString table_header[5]; // PJ, G, P, PR, PTS

	// Round.
	QString round_title;
	std::vector<RoundRow> round;
};

QSize panel_natural_size(PanelContent content, size_t rows = 10);

// Paints one frame at `size` (the design is drawn at its natural size and scaled).
// Same threading rules as ScoreboardPainter.
QImage paint_panel(const PanelView &view, QSize size);

} // namespace hscore::render
