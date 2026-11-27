#include "core/espn.hpp"

#include "fixtures.hpp"
#include "test_harness.hpp"

#include <string>

using namespace hscore;

namespace {

// One live event in the scoreboard shape, with the fields the parser reads.
std::string live_board(const std::string &status_name, const std::string &state, const std::string &home_score)
{
	return R"({"leagues":[{"name":"National Hockey League","logos":[{"href":"http://a.espncdn.com/l.png"}]}],
	"events":[{"id":"9","uid":"s:70~l:90~e:9","date":"2026-11-25T01:00Z","status":{"displayClock":"12:31","period":2,"type":{"name":")" +
	       status_name + R"(","state":")" + state + R"(","shortDetail":"12:31 - 2nd"}},
	"competitions":[{"competitors":[
	  {"homeAway":"away","score":"2","linescores":[{"value":2},{"value":0}],"records":[{"name":"overall","type":"total","summary":"15-6-5"}],
	   "team":{"id":"37","displayName":"Vegas Golden Knights","shortDisplayName":"Golden Knights","abbreviation":"VGK","logo":"https://a.espncdn.com/v.png","color":"344043"}},
	  {"homeAway":"home","score":")" +
	       home_score + R"(","team":{"id":"6","displayName":"Edmonton Oilers","abbreviation":"EDM","logos":[{"href":"https://a.espncdn.com/e.png"}]}}]}]}]})";
}

} // namespace

TEST_CASE(parses_a_real_day_scoreboard)
{
	const auto board = espn::parse_scoreboard(test_harness::read_fixture("nhl_day.json"));
	REQUIRE(board.has_value());
	CHECK_EQ(board->league_name, std::string("National Hockey League"));
	REQUIRE(!board->matches.empty());
	const Match &game = board->matches[0];
	CHECK_EQ(game.id, std::string("401892780"));
	CHECK_EQ(game.home.abbreviation, std::string("EDM"));
	CHECK_EQ(game.away.abbreviation, std::string("VGK"));
	CHECK(game.state == MatchState::Finished);
	CHECK_EQ(game.home.score.value_or(-1), 3);
	CHECK_EQ(game.away.score.value_or(-1), 5);
	REQUIRE(game.home.linescores.size() == 3u);
	CHECK_EQ(game.home.linescores[1], 2);
	CHECK_EQ(game.away.linescores[2], 3);
	CHECK_EQ(game.league_id, std::string("90"));
	CHECK_EQ(game.period, 3);
	CHECK_EQ(game.home.record, std::string("17-6-4"));
}

TEST_CASE(home_and_away_follow_the_feed_not_the_order)
{
	const auto board = espn::parse_scoreboard(live_board("STATUS_IN_PROGRESS", "in", "1"));
	REQUIRE(board && board->matches.size() == 1u);
	const Match &game = board->matches[0];
	CHECK_EQ(game.home.name, std::string("Edmonton Oilers"));
	CHECK_EQ(game.away.short_name, std::string("Golden Knights"));
	CHECK(game.state == MatchState::Live);
	CHECK_EQ(game.clock, std::string("12:31"));
	CHECK_EQ(game.period, 2);
	CHECK_EQ(game.away.record, std::string("15-6-5"));
	CHECK_EQ(game.away.linescores.size(), 2u);
	CHECK_EQ(board->league_logo_url, std::string("https://a.espncdn.com/l.png"));
}

TEST_CASE(maps_the_status_names)
{
	auto state_of = [](const char *name, const char *state) {
		return espn::parse_scoreboard(live_board(name, state, "0"))->matches.at(0).state;
	};
	CHECK(state_of("STATUS_SCHEDULED", "pre") == MatchState::Scheduled);
	CHECK(state_of("STATUS_IN_PROGRESS", "in") == MatchState::Live);
	CHECK(state_of("STATUS_END_PERIOD", "in") == MatchState::HalfTime);
	CHECK(state_of("STATUS_INTERMISSION", "in") == MatchState::HalfTime);
	CHECK(state_of("STATUS_FINAL", "post") == MatchState::Finished);
	CHECK(state_of("STATUS_POSTPONED", "post") == MatchState::Postponed);
	CHECK(state_of("STATUS_SHOOTOUT", "in") == MatchState::Live);
	CHECK(espn::parse_scoreboard(live_board("STATUS_END_PERIOD", "in", "0"))->matches.at(0).in_progress());
}

TEST_CASE(no_scores_before_kick_off)
{
	const auto board = espn::parse_scoreboard(live_board("STATUS_SCHEDULED", "pre", "0"));
	CHECK(!board->matches.at(0).home.score.has_value());
	CHECK(!board->matches.at(0).away.score.has_value());
}

TEST_CASE(rejects_what_is_not_a_scoreboard)
{
	CHECK(!espn::parse_scoreboard(""));
	CHECK(!espn::parse_scoreboard("not json"));
	CHECK(!espn::parse_scoreboard(R"({"code":400,"message":"Failed to get events endpoint."})"));
	const auto empty = espn::parse_scoreboard(R"({"events":[]})");
	REQUIRE(empty.has_value());
	CHECK(empty->matches.empty());
	// Broken events are skipped, not fatal.
	const auto partial = espn::parse_scoreboard(R"({"events":[{"id":"1"},{"competitions":[]}]})");
	REQUIRE(partial.has_value());
	CHECK(partial->matches.empty());
}

TEST_CASE(builds_the_urls)
{
	CHECK_EQ(espn::month_url("nhl", 2026, 11),
		 std::string("https://site.api.espn.com/apis/site/v2/sports/hockey/nhl/scoreboard?dates=202611&limit=1000"));
	CHECK_EQ(espn::day_url("mens-college-hockey", "20261106"),
		 std::string("https://site.api.espn.com/apis/site/v2/sports/hockey/mens-college-hockey/scoreboard?dates=20261106&limit=1000"));
}

TEST_CASE(candidate_days_start_with_the_us_eastern_date)
{
	// 01:00 UTC on the 7th is the evening of the 6th in New York.
	const auto late = espn::candidate_days(1794142800 - 36 * 3600); // 2026-11-07T01:00Z
	REQUIRE(late.size() == 2u);
	CHECK_EQ(late[0], std::string("20261106"));
	CHECK_EQ(late[1], std::string("20261107"));
	// An afternoon kick-off has a single candidate.
	const auto afternoon = espn::candidate_days(1794142800);
	REQUIRE(afternoon.size() == 1u);
	CHECK_EQ(afternoon[0], std::string("20261108"));
}
