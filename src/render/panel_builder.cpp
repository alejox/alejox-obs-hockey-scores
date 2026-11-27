#include "render/panel_builder.hpp"

#include "core/rink.hpp"
#include "core/narration.hpp"

#include <QLocale>

#include <algorithm>
#include <cmath>

namespace hscore::render {
namespace {

QColor color_of(const Team &team, QColor fallback)
{
	if (!team.color)
		return fallback;
	const uint32_t rgb = *team.color;
	return QColor((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

int color_distance(const QColor &a, const QColor &b)
{
	const int dr = a.red() - b.red(), dg = a.green() - b.green(), db = a.blue() - b.blue();
	return static_cast<int>(std::sqrt(static_cast<double>(dr * dr + dg * dg + db * db)));
}

// Two teams in similar colors would be unreadable on the pitch: the away side then
// wears its alternate color, or a light neutral when that clashes too.
QColor distinct_away(const QColor &home, const QColor &away, const std::optional<uint32_t> &alternate)
{
	constexpr int kMinDistance = 120;
	if (color_distance(home, away) >= kMinDistance)
		return away;
	if (alternate) {
		const QColor alt((*alternate >> 16) & 0xFF, (*alternate >> 8) & 0xFF, *alternate & 0xFF);
		if (color_distance(home, alt) >= kMinDistance)
			return alt;
	}
	return color_distance(home, QColor(236, 240, 245)) >= kMinDistance ? QColor(236, 240, 245) : QColor(17, 24, 39);
}

QString stat_text(const std::map<std::string, std::string> &stats, const char *name)
{
	const auto it = stats.find(name);
	return it == stats.end() ? QString() : QString::fromStdString(it->second);
}

double stat_number(const std::map<std::string, std::string> &stats, const char *name)
{
	const QString value = stat_text(stats, name);
	return value.isEmpty() ? 0 : value.section(QLatin1Char('-'), 0, 0).toDouble();
}


StatRow make_row(const QString &label, const QString &home, const QString &away, double hv, double av)
{
	StatRow row;
	row.label = label;
	row.home = home;
	row.away = away;
	row.home_share = hv + av > 0 ? hv / (hv + av) : 0.5;
	return row;
}

// "L. James" from "LeBron James".
QString short_name(const std::string &name)
{
	const QString full = QString::fromStdString(name).trimmed();
	const qsizetype space = full.indexOf(QLatin1Char(' '));
	if (space <= 0)
		return full;
	return full.left(1) + QStringLiteral(". ") + full.mid(space + 1);
}

// The shooter: the words before the goal, the block or the kind of shot.
std::string shooter(const std::string &text)
{
	static const char *marks[] = {" Goal", " shot blocked", " Wrist Shot", " Snap Shot", " Slap Shot", " Tip-In",
				      " Backhand", " Deflected", " Batted", " Poke", " Wrap-around", " Cradle"};
	size_t cut = std::string::npos;
	for (const char *mark : marks) {
		const size_t at = text.find(mark);
		if (at != std::string::npos && at > 0 && (cut == std::string::npos || at < cut))
			cut = at;
	}
	return cut == std::string::npos ? std::string() : text.substr(0, cut);
}

QString clock_of(const Play &play, const PanelLabels &l)
{
	const QString period = l.period_name ? l.period_name(play.period) : QString::number(play.period);
	return play.clock.empty() ? period : period + QStringLiteral(" ") + QString::fromStdString(play.clock);
}

} // namespace


void fill_teams(PanelView &view, const Match &match, const ImageLookup &images)
{
	view.home.name = QString::fromStdString(match.home.short_name.empty() ? match.home.name : match.home.short_name);
	view.away.name = QString::fromStdString(match.away.short_name.empty() ? match.away.name : match.away.short_name);
	view.home.abbreviation = QString::fromStdString(match.home.abbreviation);
	view.away.abbreviation = QString::fromStdString(match.away.abbreviation);
	view.home.logo = images(match.home.logo_url);
	view.away.logo = images(match.away.logo_url);
	view.home.color = color_of(match.home, QColor(37, 99, 235));
	view.away.color = distinct_away(view.home.color, color_of(match.away, QColor(220, 38, 38)), match.away.alternate_color);
	if (match.started()) {
		view.home.score = QString::number(match.home.score.value_or(0));
		view.away.score = QString::number(match.away.score.value_or(0));
	}
}

void fill_shot_chart(PanelView &view, const GameDetails &details, const Match &match, const PanelLabels &labels)
{
	(void)match;
	view.shots.clear();
	view.caption.clear();
	view.latest_team.clear();
	const auto marks = shot_marks(details.plays);
	for (const ShotMark &m : marks) {
		ShotDot dot;
		dot.at = m.at;
		dot.home = !m.play->side || *m.play->side == TeamSide::Home;
		dot.kind = m.play->kind;
		dot.recency = m.recency;
		view.shots.push_back(dot);
	}
	if (!marks.empty()) {
		const Play &latest = *marks.front().play;
		const QString what = latest.kind == PlayKind::Goal     ? labels.goal
				     : latest.kind == PlayKind::Shot     ? labels.saved
				     : latest.kind == PlayKind::Missed   ? labels.missed
									 : labels.blocked;
		// "Gol · 2P 12:31 · C. McDavid"
		view.caption = what + QStringLiteral(" · ") + clock_of(latest, labels);
		const std::string who = shooter(latest.text);
		if (!who.empty())
			view.caption += QStringLiteral(" · ") + short_name(who);
		const bool home = !latest.side || *latest.side == TeamSide::Home;
		view.latest_team = home ? view.home.name : view.away.name;
	}
	view.no_shots = labels.no_shots;
	view.strip.clear();
	const auto &h = details.home_stats, &a = details.away_stats;
	if (!h.empty() && !a.empty()) {
		view.strip.push_back(make_row(labels.shots, stat_text(h, "shotsTotal"), stat_text(a, "shotsTotal"), 0, 0));
		view.strip.push_back(make_row(labels.faceoffs, stat_text(h, "faceoffPercent") + QStringLiteral("%"),
					      stat_text(a, "faceoffPercent") + QStringLiteral("%"), 0, 0));
		view.strip.push_back(make_row(labels.hits, stat_text(h, "hits"), stat_text(a, "hits"), 0, 0));
		view.strip.push_back(make_row(labels.power_play,
					      stat_text(h, "powerPlayGoals") + QStringLiteral("/") + stat_text(h, "powerPlayOpportunities"),
					      stat_text(a, "powerPlayGoals") + QStringLiteral("/") + stat_text(a, "powerPlayOpportunities"),
					      0, 0));
	}
}

void fill_feed(PanelView &view, const GameDetails &details, const Match &match, size_t rows, const PanelLabels &labels)
{
	(void)match;
	view.feed.clear();
	for (auto it = details.plays.rbegin(); it != details.plays.rend() && view.feed.size() < rows; ++it) {
		const Play &play = *it;
		if (play.text.empty())
			continue;
		FeedLine line;
		line.clock = clock_of(play, labels);
		const std::optional<std::string> spanish = labels.spanish ? narrate_es(play.text) : std::nullopt;
		line.text = QString::fromStdString(spanish.value_or(play.text)).simplified();
		line.kind = play.kind;
		line.side = !play.side ? 0 : *play.side == TeamSide::Home ? 1 : -1;
		line.points = play.kind == PlayKind::Goal ? 1 : 0;
		view.feed.push_back(line);
	}
	view.rows = rows;
}

void fill_stats(PanelView &view, const GameDetails &details, const PanelLabels &labels)
{
	view.stats.clear();
	const auto &h = details.home_stats, &a = details.away_stats;
	if (h.empty() || a.empty())
		return;
	auto plain = [&](const QString &label, const char *name, bool fewer_is_better = false, const QString &suffix = {}) {
		if (stat_text(h, name).isEmpty())
			return;
		const double hv = stat_number(h, name), av = stat_number(a, name);
		view.stats.push_back(make_row(label, stat_text(h, name) + suffix, stat_text(a, name) + suffix,
					      fewer_is_better ? av : hv, fewer_is_better ? hv : av));
	};
	plain(labels.shots, "shotsTotal");
	plain(labels.faceoffs, "faceoffPercent", false, QStringLiteral("%"));
	plain(labels.hits, "hits");
	plain(labels.blocked_shots, "blockedShots");
	if (!stat_text(h, "powerPlayGoals").isEmpty()) {
		view.stats.push_back(make_row(labels.power_play,
					      stat_text(h, "powerPlayGoals") + QStringLiteral("/") + stat_text(h, "powerPlayOpportunities"),
					      stat_text(a, "powerPlayGoals") + QStringLiteral("/") + stat_text(a, "powerPlayOpportunities"),
					      stat_number(h, "powerPlayGoals"), stat_number(a, "powerPlayGoals")));
	}
	plain(labels.takeaways, "takeaways");
	plain(labels.giveaways, "giveaways", true);
	plain(labels.penalty_minutes, "penaltyMinutes", true);
	view.stats.resize(std::min<size_t>(view.stats.size(), 8));
}

void fill_linescore(PanelView &view, const Match &match, const PanelLabels &labels)
{
	const size_t periods = std::max({match.home.linescores.size(), match.away.linescores.size(), size_t(3)});
	view.period_names.clear();
	view.home_periods.clear();
	view.away_periods.clear();
	for (size_t i = 0; i < periods; ++i) {
		view.period_names.push_back(labels.period_name ? labels.period_name(int(i + 1)) : QString::number(i + 1));
		if (i < match.home.linescores.size())
			view.home_periods.push_back(QString::number(match.home.linescores[i]));
		if (i < match.away.linescores.size())
			view.away_periods.push_back(QString::number(match.away.linescores[i]));
	}
	view.total_label = labels.total;
	view.home_record = QString::fromStdString(match.home.record);
	view.away_record = QString::fromStdString(match.away.record);
}

void fill_win_probability(PanelView &view, const GameDetails &details, const PanelLabels &labels)
{
	view.chance = details.win_probability;
	view.lead.clear();
	if (!view.chance.empty()) {
		view.chance_title = labels.chance_title;
		const double now = view.chance.back();
		view.home_chance = QString::number(std::lround(now * 100)) + QStringLiteral("%");
		view.away_chance = QString::number(100 - std::lround(now * 100)) + QStringLiteral("%");
	} else {
		view.chance_title = labels.lead_title;
		view.lead = lead_series(details.plays);
		view.home_chance = view.home.score;
		view.away_chance = view.away.score;
	}
}

void fill_leaders(PanelView &view, const GameDetails &details, const PanelLabels &labels, const ImageLookup &images)
{
	view.leaders.clear();
	const std::pair<const char *, QString> categories[] = {
		{"goals", labels.goals_leader}, {"assists", labels.assists_leader}, {"points", labels.points}};
	for (const auto &[name, label] : categories) {
		LeaderRow row;
		row.category = label;
		bool any = false;
		for (const GameLeader &leader : details.leaders) {
			if (leader.category != name)
				continue;
			LeaderCell cell{QString::fromStdString(leader.short_name.empty() ? leader.name : leader.short_name),
					QString::fromStdString(leader.value), images(leader.headshot)};
			if (leader.team_id == details.home_id)
				row.home = cell;
			else if (leader.team_id == details.away_id)
				row.away = cell;
			any = true;
		}
		if (any)
			view.leaders.push_back(row);
	}
}

void fill_table(PanelView &view, const StandingsGroup &group, const Match *match, size_t max_rows,
		const PanelLabels &labels, const ImageLookup &images)
{
	const std::string home_id = match ? match->home.id : std::string();
	const std::string away_id = match ? match->away.id : std::string();
	view.table.clear();
	view.table_title = QString::fromStdString(group.name);
	if (labels.spanish) {
		view.table_title.replace(QStringLiteral("Eastern Conference"), QStringLiteral("Conferencia Este"));
		view.table_title.replace(QStringLiteral("Western Conference"), QStringLiteral("Conferencia Oeste"));
		view.table_title.replace(QStringLiteral(" Conference"), QString());
	}
	for (int i = 0; i < 5; ++i)
		view.table_header[i] = labels.table_header[i];
	for (const StandingRow &row : visible_rows(group, max_rows, home_id, away_id)) {
		TableRow out;
		out.rank = QString::number(row.rank);
		out.name = QString::fromStdString(row.short_name);
		out.logo = images(row.logo_url);
		out.played = QString::number(row.played);
		out.wins = QString::number(row.wins);
		out.losses = QString::number(row.losses);
		out.ot_losses = QString::number(row.ot_losses);
		out.points = QString::number(row.points);
		out.highlighted = !row.team_id.empty() && (row.team_id == home_id || row.team_id == away_id);
		view.table.push_back(out);
	}
}

void fill_round(PanelView &view, const Scoreboard &round, const Match *match, size_t rows, const QString &league_name,
		const std::function<QString(const Match &)> &status, const std::function<QString(const Match &)> &center,
		const PanelLabels &labels, const ImageLookup &images)
{
	std::vector<const Match *> order;
	for (const Match &m : round.matches)
		order.push_back(&m);
	auto rank = [](const Match &m) { return m.in_progress() ? 0 : m.state == MatchState::Scheduled ? 1 : 2; };
	std::stable_sort(order.begin(), order.end(), [&](const Match *a, const Match *b) {
		if (rank(*a) != rank(*b))
			return rank(*a) < rank(*b);
		return a->start_utc < b->start_utc;
	});
	view.round.clear();
	view.round_title = labels.round_title + QStringLiteral(" · ") + league_name;
	for (const Match *m : order) {
		if (view.round.size() >= rows)
			break;
		RoundRow row;
		row.home = QString::fromStdString(m->home.short_name.empty() ? m->home.name : m->home.short_name);
		row.away = QString::fromStdString(m->away.short_name.empty() ? m->away.name : m->away.short_name);
		row.home_logo = images(m->home.logo_url);
		row.away_logo = images(m->away.logo_url);
		row.center = center(*m);
		row.status = status(*m);
		row.live = m->in_progress();
		row.highlighted = match && m->id == match->id;
		view.round.push_back(row);
	}
	view.rows = rows;
}

} // namespace hscore::render
