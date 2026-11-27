#include "core/game_details.hpp"

#include "core/espn.hpp"

#include <json.hpp>

#include <cstdlib>

namespace hscore {
namespace {

using nlohmann::json;

const json &child(const json &object, const char *key)
{
	static const json empty;
	if (!object.is_object())
		return empty;
	const auto it = object.find(key);
	return it == object.end() ? empty : *it;
}

std::string str(const json &object, const char *key)
{
	const json &value = child(object, key);
	if (value.is_string())
		return value.get<std::string>();
	if (value.is_number_integer())
		return std::to_string(value.get<long long>());
	return {};
}

int integer(const json &object, const char *key)
{
	const json &value = child(object, key);
	if (value.is_number())
		return static_cast<int>(value.get<double>());
	if (value.is_string())
		return std::atoi(value.get<std::string>().c_str());
	return 0;
}

PlayKind play_kind(const std::string &type, const std::string &text)
{
	if (type == "Goal")
		return PlayKind::Goal;
	if (type == "Shot")
		return PlayKind::Shot;
	if (type == "Missed")
		return PlayKind::Missed;
	if (type == "Blocked")
		return PlayKind::Blocked;
	if (type == "Hit")
		return PlayKind::Hit;
	if (type == "Face Off")
		return PlayKind::Faceoff;
	if (type == "Giveaway")
		return PlayKind::Giveaway;
	if (type == "Takeaway")
		return PlayKind::Takeaway;
	if (type == "Stoppage")
		return PlayKind::Stoppage;
	if (type == "Period Start")
		return PlayKind::PeriodStart;
	if (type == "Period End" || type == "End of Game" || type == "Shootout End" || text.rfind("End of", 0) == 0)
		return PlayKind::PeriodEnd;
	// Every other type is an infraction: "Hooking", "Tripping", "Delay Game"...
	if (!type.empty())
		return PlayKind::Penalty;
	return PlayKind::Other;
}

} // namespace

bool is_attempt(PlayKind kind)
{
	return kind == PlayKind::Goal || kind == PlayKind::Shot || kind == PlayKind::Missed || kind == PlayKind::Blocked;
}

std::optional<GameDetails> parse_summary(const std::string &body)
{
	const json root = json::parse(body, nullptr, false);
	if (root.is_discarded() || !root.is_object())
		return std::nullopt;
	const json &competitions = child(child(root, "header"), "competitions");
	if (!competitions.is_array() || competitions.empty())
		return std::nullopt;
	GameDetails details;
	const json &competitors = child(competitions.front(), "competitors");
	if (competitors.is_array()) {
		for (const json &competitor : competitors) {
			const json &team = child(competitor, "team");
			const bool home = str(competitor, "homeAway") == "home";
			(home ? details.home_id : details.away_id) = str(team, "id");
			(home ? details.home_name : details.away_name) = str(team, "displayName");
		}
	}
	const json &box_teams = child(child(root, "boxscore"), "teams");
	if (box_teams.is_array()) {
		for (const json &entry : box_teams) {
			const std::string id = str(child(entry, "team"), "id");
			auto &out = id == details.home_id ? details.home_stats : details.away_stats;
			if (id != details.home_id && id != details.away_id)
				continue;
			const json &stats = child(entry, "statistics");
			if (!stats.is_array())
				continue;
			for (const json &stat : stats) {
				const std::string name = str(stat, "name");
				if (!name.empty())
					out[name] = str(stat, "displayValue");
			}
		}
	}
	const json &plays = child(root, "plays");
	if (plays.is_array()) {
		for (const json &entry : plays) {
			Play play;
			play.sequence = integer(entry, "sequenceNumber");
			play.text = str(entry, "text");
			play.type = str(child(entry, "type"), "text");
			play.kind = play_kind(play.type, play.text);
			play.period = integer(child(entry, "period"), "number");
			play.clock = str(child(entry, "clock"), "displayValue");
			const std::string team = str(child(entry, "team"), "id");
			if (!team.empty() && team == details.home_id)
				play.side = TeamSide::Home;
			else if (!team.empty() && team == details.away_id)
				play.side = TeamSide::Away;
			// A blocked shot is filed under the team that blocked it: it belongs to the shooters.
			if (play.kind == PlayKind::Blocked && play.side)
				play.side = *play.side == TeamSide::Home ? TeamSide::Away : TeamSide::Home;
			const json &at = child(entry, "coordinate");
			const json &x = child(at, "x"), &y = child(at, "y");
			if (x.is_number() && y.is_number() && std::abs(x.get<double>()) <= 100 && std::abs(y.get<double>()) <= 45) {
				play.has_position = true;
				play.x = x.get<double>();
				play.y = y.get<double>();
			}
			play.home_score = integer(entry, "homeScore");
			play.away_score = integer(entry, "awayScore");
			play.strength = str(child(entry, "strength"), "text");
			details.plays.push_back(std::move(play));
		}
	}
	const json &leaders = child(root, "leaders");
	if (leaders.is_array()) {
		for (const json &block : leaders) {
			const std::string team_id = str(child(block, "team"), "id");
			const json &categories = child(block, "leaders");
			if (!categories.is_array())
				continue;
			for (const json &category : categories) {
				const json &list = child(category, "leaders");
				if (!list.is_array() || list.empty())
					continue;
				const json &athlete = child(list.front(), "athlete");
				GameLeader leader;
				leader.category = str(category, "name");
				leader.team_id = team_id;
				leader.name = str(athlete, "displayName");
				leader.short_name = str(athlete, "shortName");
				leader.headshot = espn::https_url(str(child(athlete, "headshot"), "href"));
				leader.value = str(list.front(), "displayValue");
				details.leaders.push_back(std::move(leader));
			}
		}
	}
	const json &chances = child(root, "winprobability");
	if (chances.is_array()) {
		for (const json &point : chances) {
			const json &home = child(point, "homeWinPercentage");
			if (home.is_number())
				details.win_probability.push_back(home.get<double>());
		}
	}
	const json &info = child(root, "gameInfo");
	details.venue = str(child(info, "venue"), "fullName");
	details.city = str(child(child(info, "venue"), "address"), "city");
	details.attendance = integer(info, "attendance");
	return details;
}

std::string summary_url(const std::string &league, const std::string &event_id)
{
	return std::string(espn::kApiBase) + league + "/summary?event=" + event_id;
}

} // namespace hscore
