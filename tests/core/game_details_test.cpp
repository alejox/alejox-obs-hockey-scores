#include "core/game_details.hpp"
#include "core/rink.hpp"

#include "fixtures.hpp"
#include "test_harness.hpp"

#include <cmath>
#include <string>

using namespace hscore;

TEST_CASE(parses_a_real_summary)
{
	const auto details = parse_summary(test_harness::read_fixture("nhl_summary.json"));
	REQUIRE(details.has_value());
	CHECK_EQ(details->home_id, std::string("6"));
	CHECK_EQ(details->away_id, std::string("37"));
	CHECK_EQ(details->home_name, std::string("Edmonton Oilers"));
	CHECK_EQ(details->home_stats.at("shotsTotal"), std::string("24"));
	CHECK_EQ(details->away_stats.at("faceoffPercent"), std::string("46.2"));
	CHECK_EQ(details->home_stats.at("penaltyMinutes"), std::string("6"));
	REQUIRE(details->plays.size() == 312u);
	CHECK(details->win_probability.empty()); // the NHL publishes none
	CHECK_EQ(details->venue, std::string("Rogers Place"));
	CHECK_EQ(details->attendance, 18347);

	int goals = 0, placed = 0, attempts = 0, penalties = 0;
	for (const Play &play : details->plays) {
		goals += play.kind == PlayKind::Goal;
		placed += play.has_position;
		attempts += play.has_position && is_attempt(play.kind);
		penalties += play.kind == PlayKind::Penalty;
	}
	CHECK_EQ(goals, 8);
	CHECK_EQ(placed, 292);
	CHECK_EQ(attempts, 110);
	CHECK(penalties >= 2);
	const Play &takeaway = details->plays[2];
	CHECK(takeaway.kind == PlayKind::Takeaway);
	CHECK(takeaway.side == TeamSide::Away);
	CHECK_EQ(takeaway.x, -96.0);
	CHECK_EQ(takeaway.clock, std::string("0:13"));
	CHECK_EQ(details->plays.back().home_score, 3);
	CHECK_EQ(details->plays.back().away_score, 5);
	// Leaders: goals, assists and points for each team.
	REQUIRE(details->leaders.size() == 6u);
	CHECK_EQ(details->leaders[0].category, std::string("goals"));
	CHECK_EQ(details->leaders[0].name, std::string("Colton Dach"));
}

TEST_CASE(rejects_what_is_not_a_summary)
{
	CHECK(!parse_summary(""));
	CHECK(!parse_summary(R"({"code":404})"));
}

TEST_CASE(each_team_shoots_at_its_own_end)
{
	const auto details = parse_summary(test_harness::read_fixture("nhl_summary.json"));
	REQUIRE(details.has_value());
	const auto marks = shot_marks(details->plays);
	REQUIRE(marks.size() == 110u);
	CHECK_EQ(marks.front().recency, 0);
	int home_left = 0, home = 0, away_right = 0, away = 0;
	for (const ShotMark &mark : marks) {
		if (mark.play->side == TeamSide::Home) {
			++home;
			home_left += mark.at.x < 0.5;
		} else {
			++away;
			away_right += mark.at.x > 0.5;
		}
	}
	// Teams change ends every period; on the drawing nearly every attempt is in its own end.
	CHECK(home_left * 100 >= home * 90);
	CHECK(away_right * 100 >= away * 90);
	// Goals land close to the net they went into.
	for (const ShotMark &mark : marks) {
		if (mark.play->kind != PlayKind::Goal)
			continue;
		const double from_net = mark.play->side == TeamSide::Home ? mark.at.x : 1 - mark.at.x;
		CHECK(from_net < 0.35);
	}
}

TEST_CASE(a_lone_shot_goes_to_the_nearer_end)
{
	Play shot;
	shot.kind = PlayKind::Shot;
	shot.side = TeamSide::Home;
	shot.period = 1;
	shot.has_position = true;
	shot.x = 80;
	shot.y = 10;
	const std::vector<Play> plays{shot};
	const RinkPoint at = shot_point(shot, plays);
	CHECK(std::abs(at.x - (100 - 80) / kRinkLength) < 1e-9); // home: turned to the left end
	CHECK(at.y > 0.5);
}

TEST_CASE(lead_series_follows_the_goals)
{
	std::vector<Play> plays(3);
	plays[0].away_score = 1;
	plays[1].away_score = 1;
	plays[2].away_score = 1;
	plays[2].home_score = 2;
	const auto lead = lead_series(plays);
	REQUIRE(lead.size() == 3u);
	CHECK_EQ(lead[1], -1);
	CHECK_EQ(lead[2], 1);
}
