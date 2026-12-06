#include "core/replay.hpp"

#include "test_harness.hpp"

using namespace hscore;

namespace {

Play play(int sequence, PlayKind kind, int period = 1, const std::string &clock = "")
{
	Play p;
	p.sequence = sequence;
	p.kind = kind;
	p.period = period;
	p.clock = clock;
	return p;
}

// Faceoff 10, shot 20, hit 25, goal 30, penalty 40, missed 50.
std::vector<Play> game_plays()
{
	return {play(10, PlayKind::Faceoff), play(20, PlayKind::Shot),    play(25, PlayKind::Hit),
		play(30, PlayKind::Goal),    play(40, PlayKind::Penalty), play(50, PlayKind::Missed)};
}

} // namespace

TEST_CASE(the_filters_pick_their_family)
{
	const auto plays = game_plays();
	CHECK(replay_list(plays, ReplayFilter::All) == (std::vector<int>{20, 30, 40, 50}));
	CHECK(replay_list(plays, ReplayFilter::Goals) == (std::vector<int>{30}));
	CHECK(replay_list(plays, ReplayFilter::Shots) == (std::vector<int>{20, 30, 50}));
	CHECK(replay_list(plays, ReplayFilter::Penalties) == (std::vector<int>{40}));
}

TEST_CASE(the_buttons_go_back_and_forward)
{
	const auto plays = game_plays();
	const ReplayFilter all = ReplayFilter::All;
	CHECK_EQ(replay_step(plays, all, -1, ReplayStep::Previous), 50); // from live: the latest play
	CHECK_EQ(replay_step(plays, all, -1, ReplayStep::Repeat), 50);
	CHECK_EQ(replay_step(plays, all, -1, ReplayStep::Next), -1);
	CHECK_EQ(replay_step(plays, all, -1, ReplayStep::First), 20);
	CHECK_EQ(replay_step(plays, all, 30, ReplayStep::Previous), 20);
	CHECK_EQ(replay_step(plays, all, 30, ReplayStep::Next), 40);
	CHECK_EQ(replay_step(plays, all, 30, ReplayStep::Repeat), 30);
	CHECK_EQ(replay_step(plays, all, 20, ReplayStep::Previous), 20); // stays on the first
	CHECK_EQ(replay_step(plays, all, 50, ReplayStep::Next), -1);     // past the last: live
	CHECK_EQ(replay_step(plays, all, 30, ReplayStep::Live), -1);
}

TEST_CASE(a_play_the_filter_hides_still_has_neighbours)
{
	const auto plays = game_plays();
	// On the penalty with "Goals": the goal before it, live after it.
	CHECK_EQ(replay_step(plays, ReplayFilter::Goals, 40, ReplayStep::Previous), 30);
	CHECK_EQ(replay_step(plays, ReplayFilter::Goals, 40, ReplayStep::Next), -1);
	CHECK_EQ(replay_step(plays, ReplayFilter::Goals, 20, ReplayStep::Next), 30);
}

TEST_CASE(nothing_to_replay_stays_live)
{
	const std::vector<Play> none = {play(5, PlayKind::Faceoff)};
	CHECK_EQ(replay_step(none, ReplayFilter::All, -1, ReplayStep::Previous), -1);
	CHECK_EQ(replay_step(none, ReplayFilter::All, -1, ReplayStep::First), -1);
	CHECK_EQ(replay_step({}, ReplayFilter::Goals, -1, ReplayStep::Repeat), -1);
}

TEST_CASE(minutes_count_twenty_per_period)
{
	CHECK_EQ(play_minute(play(1, PlayKind::Shot, 1, "0:00")), 0.0);
	CHECK_EQ(play_minute(play(1, PlayKind::Shot, 2, "6:15")), 26.25);
	CHECK_EQ(play_minute(play(1, PlayKind::Shot, 4, "2:30")), 62.5);
	CHECK_EQ(game_minute(3, "20:00"), 60.0);
	CHECK_EQ(game_minute(0, ""), 0.0);
}

TEST_CASE(the_game_is_cut_right_after_the_play)
{
	GameDetails details;
	details.plays = game_plays();
	details.home_name = "Oilers";
	details.win_probability = {0.5, 0.52, 0.48, 0.6, 0.62, 0.7};
	const GameDetails cut = details_until(details, 30);
	CHECK_EQ(cut.plays.size(), size_t(4));
	CHECK_EQ(cut.plays.back().sequence, 30);
	CHECK_EQ(cut.win_probability.size(), size_t(4));
	CHECK_EQ(cut.home_name, std::string("Oilers"));
	// An unknown play leaves the game whole.
	const GameDetails whole = details_until(details, 999);
	CHECK_EQ(whole.plays.size(), size_t(6));
	CHECK_EQ(whole.win_probability.size(), size_t(6));
	// The probability never goes empty.
	CHECK_EQ(details_until(details, 10).win_probability.size(), size_t(1));
}

TEST_CASE(a_new_goal_is_spotted_once)
{
	GoalReplayWatch watch;
	std::vector<Play> plays = game_plays();
	CHECK(!watch.update("g1", plays)); // learns the goal at 30
	CHECK(!watch.update("g1", plays));
	plays.push_back(play(60, PlayKind::Blocked));
	CHECK(!watch.update("g1", plays));
	plays.push_back(play(70, PlayKind::Goal));
	const auto goal = watch.update("g1", plays);
	CHECK(goal && *goal == 70);
	CHECK(!watch.update("g1", plays));
	// Another game: learns again, no replay of its old goals.
	CHECK(!watch.update("g2", plays));
}

TEST_CASE(the_first_goal_of_a_game_is_spotted)
{
	GoalReplayWatch watch;
	std::vector<Play> plays = {play(10, PlayKind::Faceoff)};
	CHECK(!watch.update("g1", plays));
	plays.push_back(play(20, PlayKind::Goal));
	const auto goal = watch.update("g1", plays);
	CHECK(goal && *goal == 20);
}

TEST_CASE(the_channel_bumps_the_revision_on_every_press)
{
	ReplayChannel channel;
	channel.show("g1", 30);
	const ReplayCursor a = channel.get();
	CHECK(a.replaying("g1"));
	CHECK(!a.replaying("g2"));
	channel.show("g1", 30); // "repeat"
	const ReplayCursor b = channel.get();
	CHECK(b.revision > a.revision);
	channel.set_options(2.0, false);
	const ReplayCursor c = channel.get();
	CHECK_EQ(c.revision, b.revision);
	CHECK_EQ(c.speed, 2.0);
	CHECK(!c.badge);
	channel.show("g1", -1);
	CHECK(!channel.get().replaying("g1"));
}
