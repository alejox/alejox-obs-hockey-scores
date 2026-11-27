// Render adapter: Qt only, no OBS. Turns game data into a PanelView. The texts come
// in through PanelLabels so the OBS adapter can localize them.
#pragma once

#include "core/game_details.hpp"
#include "core/rink.hpp"
#include "core/match.hpp"
#include "core/standings.hpp"
#include "render/panel_painter.hpp"

#include <QString>

#include <functional>
#include <optional>

namespace hscore::render {

struct PanelLabels {
	QString no_shots;              // "Aquí aparecerán los tiros del partido"
	QString goal, saved, missed, blocked; // the latest attempt's caption
	QString shots, faceoffs, hits, blocked_shots, power_play, takeaways, giveaways, penalty_minutes; // stat names
	QString table_header[5];       // PJ G P PR PTS
	QString chance_title, lead_title;
	QString goals_leader, assists_leader, points; // leaders categories
	QString total;                 // "T"
	QString round_title;           // "Jornada de hoy"
	bool spanish = true;           // tell the plays in Spanish
	// "2P" for a period number; overtime "PR", the shootout "SO".
	std::function<QString(int period)> period_name;
};

// Decoded images by URL (null while they download).
using ImageLookup = std::function<QImage(const std::string &url)>;

// The two teams for the header: names, crests, colors and score.
void fill_teams(PanelView &view, const Match &match, const ImageLookup &images);

void fill_shot_chart(PanelView &view, const GameDetails &details, const Match &match, const PanelLabels &labels);
// Play-by-play: the latest `rows` lines, newest first, in Spanish when asked.
void fill_feed(PanelView &view, const GameDetails &details, const Match &match, size_t rows, const PanelLabels &labels);
void fill_stats(PanelView &view, const GameDetails &details, const PanelLabels &labels);
void fill_linescore(PanelView &view, const Match &match, const PanelLabels &labels);
void fill_win_probability(PanelView &view, const GameDetails &details, const PanelLabels &labels);
void fill_leaders(PanelView &view, const GameDetails &details, const PanelLabels &labels, const ImageLookup &images);
void fill_table(PanelView &view, const StandingsGroup &group, const Match *match, size_t max_rows,
		const PanelLabels &labels, const ImageLookup &images);
// Today's games of the league: live first, then upcoming, then finished.
void fill_round(PanelView &view, const Scoreboard &round, const Match *match, size_t rows, const QString &league_name,
		const std::function<QString(const Match &)> &status, const std::function<QString(const Match &)> &center,
		const PanelLabels &labels, const ImageLookup &images);


} // namespace hscore::render
