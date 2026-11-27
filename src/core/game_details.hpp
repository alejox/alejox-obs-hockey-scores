// Pure core: no OBS, no Qt. What one game's ESPN summary holds beyond the score:
// the plays (shots and goals with their place on the ice), team stats and the
// game leaders.
#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace hscore {

enum class TeamSide { Home, Away };

enum class PlayKind {
	Goal,
	Shot,     // on goal, saved
	Missed,   // wide, over, off the post
	Blocked,
	Hit,
	Faceoff,
	Giveaway,
	Takeaway,
	Penalty,
	Stoppage,
	PeriodStart,
	PeriodEnd, // end of a period, the shootout or the game
	Other,
};

struct Play {
	int sequence = 0;
	PlayKind kind = PlayKind::Other;
	std::optional<TeamSide> side;
	int period = 0;    // 1..3, 4+ overtime
	std::string clock; // time elapsed in the period: "6:13"
	std::string text;  // the feed's sentence, in English
	std::string type;  // the feed's play type: "Goal", "Hooking"
	bool has_position = false;
	double x = 0, y = 0; // feet from center ice: x along the rink (-100..100), y across it (-42.5..42.5)
	int home_score = 0, away_score = 0;
	std::string strength; // "Power Play", "Even Strength"... when the feed says
};

struct GameLeader {
	std::string category; // "goals", "assists", "points"
	std::string team_id;
	std::string name, short_name, headshot, value;
};

struct GameDetails {
	std::string home_id, away_id;
	std::string home_name, away_name;
	std::map<std::string, std::string> home_stats, away_stats; // "shotsTotal" -> "27"
	std::vector<Play> plays;
	std::vector<GameLeader> leaders;
	std::vector<double> win_probability; // the home team's chance after each play; empty when none
	std::string venue, city;
	int attendance = 0;
};

std::optional<GameDetails> parse_summary(const std::string &body);
std::string summary_url(const std::string &league, const std::string &event_id);

// Shot attempts: goals, saved shots, misses and blocks.
bool is_attempt(PlayKind kind);

} // namespace hscore
