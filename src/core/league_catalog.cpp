#include "core/league_catalog.hpp"

namespace hscore {

const std::vector<League> &league_catalog()
{
	// Every slug was checked against the live API; the country codes are the
	// ones ESPN uses for its flag images.
	static const std::vector<League> leagues = {
		{"nhl", "NHL", "", "90", "https://a.espncdn.com/i/teamlogos/leagues/500-dark/nhl.png"},
		{"mens-college-hockey", "NCAA Hockey (masculino)", "usa", "91",
		 "https://a.espncdn.com/redesign/assets/img/icons/ESPN-icon-hockey.png"},
		{"womens-college-hockey", "NCAA Hockey (femenino)", "usa", "92",
		 "https://a.espncdn.com/redesign/assets/img/icons/ESPN-icon-hockey.png"},
		{"olympics-mens-ice-hockey", "Juegos Olímpicos (masculino)", "", "20146",
		 "https://a.espncdn.com/redesign/assets/img/icons/ESPN-icon-hockey.png"},
		{"olympics-womens-ice-hockey", "Juegos Olímpicos (femenino)", "", "20147",
		 "https://a.espncdn.com/redesign/assets/img/icons/ESPN-icon-hockey.png"},
		{"hockey-world-cup", "Copa del Mundo de Hockey", "", "3455",
		 "https://a.espncdn.com/redesign/assets/img/icons/ESPN-icon-hockey.png"},
	};
	return leagues;
}

const League *find_league(const std::string &slug)
{
	for (const League &league : league_catalog()) {
		if (slug == league.slug)
			return &league;
	}
	return nullptr;
}

const League *find_league_by_espn_id(const std::string &espn_id)
{
	if (espn_id.empty())
		return nullptr;
	for (const League &league : league_catalog()) {
		if (espn_id == league.espn_id)
			return &league;
	}
	return nullptr;
}

std::string country_flag_url(const std::string &country)
{
	if (country.empty())
		return {};
	return "https://a.espncdn.com/i/teamlogos/countries/500/" + country + ".png";
}

} // namespace hscore
