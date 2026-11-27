// Pure core: no OBS, no Qt. League tables from ESPN's standings endpoint.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace hscore {

struct StandingRow {
	int rank = 0;
	std::string team_id;
	std::string name;         // "Edmonton Oilers"
	std::string short_name;   // "Oilers" when the feed has one
	std::string abbreviation; // "EDM"
	std::string logo_url;
	int played = 0, wins = 0, losses = 0, ot_losses = 0, points = 0;
	std::string goal_difference; // "+47"
	std::string streak;          // "W3", "L1"
	std::optional<uint32_t> zone_color; // 0xRRGGBB of a playoff / play-in zone, when the feed marks one
	std::string zone;
};

struct StandingsGroup {
	std::string name; // "Eastern Conference", "Big Ten"
	std::vector<StandingRow> rows; // in rank order
};

// Parses /apis/v2/sports/hockey/<league>/standings. nullopt for a body that is not one.
std::optional<std::vector<StandingsGroup>> parse_standings(const std::string &body);

std::string standings_url(const std::string &league);

// The group holding either team (its conference), else the first group.
// nullptr for no groups.
const StandingsGroup *group_for_teams(const std::vector<StandingsGroup> &groups, const std::string &home_id,
				      const std::string &away_id);

// The rows to show when only `max_rows` fit: all of them if they fit; otherwise a
// window that keeps the highlighted teams visible, starting from the top when it can.
std::vector<StandingRow> visible_rows(const StandingsGroup &group, size_t max_rows, const std::string &home_id,
				      const std::string &away_id);

} // namespace hscore
