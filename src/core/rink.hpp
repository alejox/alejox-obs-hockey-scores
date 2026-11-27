// Pure core: no OBS, no Qt. Places the shots of a game on a drawing of the rink.
#pragma once

#include "core/game_details.hpp"

#include <vector>

namespace hscore {

// A point on the rink: x along it (0 = left boards, 1 = right boards), y across it
// (0 = top boards, 1 = bottom boards).
struct RinkPoint {
	double x = 0;
	double y = 0;
};

inline constexpr double kRinkLength = 200.0;
inline constexpr double kRinkWidth = 85.0;
inline constexpr double kGoalLine = 89.0; // feet from center ice

// Teams change ends every period, and ESPN gives the ice as it is. On the drawing the
// home team always attacks the left net and the away team the right one, so every
// shot is turned to its team's end: the side its team shot at most in that period
// (or, with nothing else to go by, the end the shot is nearer to).
RinkPoint shot_point(const Play &play, const std::vector<Play> &plays);

struct ShotMark {
	const Play *play = nullptr;
	RinkPoint at;
	int recency = 0; // 0 = the latest attempt
};

// Every shot attempt with a place, newest first.
std::vector<ShotMark> shot_marks(const std::vector<Play> &plays);

// The home lead after each goal, from 0 at the puck drop.
std::vector<int> lead_series(const std::vector<Play> &plays);

} // namespace hscore
