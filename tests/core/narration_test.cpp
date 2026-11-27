#include "core/narration.hpp"

#include "fixtures.hpp"
#include "test_harness.hpp"

#include <sstream>
#include <string>

using namespace hscore;

namespace {
std::string es(const char *text)
{
	return narrate_es(text).value_or("<none>");
}
} // namespace

TEST_CASE(tells_goals_and_shots)
{
	CHECK_EQ(es("Jack Eichel Goal (10) Wrist Shot, assists: Mitch Marner (24), Victor Olofsson (5)"),
		 std::string("¡GOL de Jack Eichel! (10.º de la temporada, tiro de muñeca). Asistencias: Mitch Marner y Victor Olofsson."));
	CHECK_EQ(es("Connor McDavid Goal (15) Backhand, assists: none"),
		 std::string("¡GOL de Connor McDavid! (15.º de la temporada, tiro de revés), sin asistencias."));
	CHECK_EQ(es("Mitch Marner Snap Shot saved by Devon Levi"),
		 std::string("Atajada de Devon Levi ante el tiro rápido de Mitch Marner."));
	CHECK_EQ(es("Mark Stone Deflected Wide Right"), std::string("Tiro desviado de Mark Stone, desviado a la derecha."));
	CHECK_EQ(es("Tommy Novak Snap Shot Hit Right Post"), std::string("¡Al poste! Tiro rápido de Tommy Novak."));
	CHECK_EQ(es("Tommy Novak shot blocked by Brady Skjei"), std::string("Brady Skjei bloquea el tiro de Tommy Novak."));
}

TEST_CASE(tells_the_rest_of_the_game)
{
	CHECK_EQ(es("Connor McDavid faceoff won against Mitch Marner"), std::string("Connor McDavid gana el saque ante Mitch Marner."));
	CHECK_EQ(es("Brayden McNabb hit Leon Draisaitl"), std::string("Carga de Brayden McNabb sobre Leon Draisaitl."));
	CHECK_EQ(es("Giveaway by Mathieu Joseph"), std::string("Pérdida de Mathieu Joseph."));
	CHECK_EQ(es("Brenden Dillon Hooking against Jonatan Berggren"),
		 std::string("Penalización a Brenden Dillon por enganchar sobre Jonatan Berggren."));
	CHECK_EQ(es("Samuel Girard Interference - Goalkeeper against Juuse Saros"),
		 std::string("Penalización a Samuel Girard por obstrucción al portero sobre Juuse Saros."));
	CHECK_EQ(es("Icing"), std::string("Icing: despeje prohibido."));
	CHECK_EQ(es("Start of 2nd Period"), std::string("Comienza el 2.º periodo."));
	CHECK_EQ(es("End of OT"), std::string("Fin de la prórroga."));
	CHECK(!narrate_es("Something the rules have never seen").has_value());
}

TEST_CASE(knows_almost_every_real_play)
{
	std::istringstream lines(test_harness::read_fixture("play_texts.txt"));
	std::string line;
	int total = 0, told = 0;
	while (std::getline(lines, line)) {
		if (line.empty())
			continue;
		++total;
		told += narrate_es(line).has_value();
	}
	CHECK(total > 2000);
	std::printf("narration: %d of %d plays (%.1f%%)\n", told, total, 100.0 * told / total);
	CHECK(told * 100 >= total * 97);
}
