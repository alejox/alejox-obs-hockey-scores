#include "core/rink.hpp"

#include <algorithm>
#include <cmath>

namespace hscore {
namespace {

// +1 when the team shot at the positive end in that period, -1 at the negative one, 0 unknown.
int attacked_end(const std::vector<Play> &plays, int period, TeamSide side)
{
	double sum = 0;
	for (const Play &play : plays) {
		if (play.period != period || !play.has_position || !is_attempt(play.kind) || !play.side)
			continue;
		sum += *play.side == side ? play.x : -play.x;
	}
	return sum > 0 ? 1 : sum < 0 ? -1 : 0;
}

} // namespace

RinkPoint shot_point(const Play &play, const std::vector<Play> &plays)
{
	const TeamSide side = play.side.value_or(TeamSide::Home);
	int end = attacked_end(plays, play.period, side);
	if (end == 0)
		end = play.x >= 0 ? 1 : -1;
	// Turn the ice so the team attacks +x, then put the home team on the left.
	double x = play.x * end, y = play.y * end;
	if (side == TeamSide::Home) {
		x = -x;
		y = -y;
	}
	return {std::clamp((x + kRinkLength / 2) / kRinkLength, 0.0, 1.0),
		std::clamp((kRinkWidth / 2 - y) / kRinkWidth, 0.0, 1.0)};
}

std::vector<ShotMark> shot_marks(const std::vector<Play> &plays)
{
	std::vector<ShotMark> out;
	int rank = 0;
	for (auto it = plays.rbegin(); it != plays.rend(); ++it) {
		if (!it->has_position || !is_attempt(it->kind))
			continue;
		out.push_back({&*it, shot_point(*it, plays), rank++});
	}
	return out;
}

std::vector<int> lead_series(const std::vector<Play> &plays)
{
	std::vector<int> out{0};
	int last = 0;
	for (const Play &play : plays) {
		const int lead = play.home_score - play.away_score;
		if (lead != last) {
			out.push_back(lead);
			last = lead;
		}
	}
	return out;
}

} // namespace hscore
