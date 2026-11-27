#include "core/narration.hpp"

#include <regex>
#include <utility>
#include <vector>

namespace hscore {
namespace {

std::string squash(const std::string &text)
{
	std::string out;
	bool space = false;
	for (char c : text) {
		if (c == '\n' || c == '\r' || c == '\t' || c == ' ') {
			space = true;
			continue;
		}
		if (space && !out.empty())
			out += ' ';
		space = false;
		out += c;
	}
	return out;
}

const std::vector<std::pair<const char *, const char *>> &shot_types()
{
	static const std::vector<std::pair<const char *, const char *>> types = {
		{"Wrist Shot", "tiro de muñeca"}, {"Snap Shot", "tiro rápido"}, {"Slap Shot", "slap shot"},
		{"Tip-In", "desvío"},             {"Backhand", "tiro de revés"}, {"Deflected", "tiro desviado"},
		{"Batted", "disco bateado"},      {"Poke", "toque"},             {"Wrap-around", "tiro envolvente"},
		{"Cradle", "tiro tipo lacrosse"}, {"Between Legs", "tiro entre las piernas"},
	};
	return types;
}

// "Mitch Marner Snap Shot" -> {"Mitch Marner", "tiro rápido"}; the type closes the name.
bool split_shot(const std::string &text, std::string &who, std::string &kind, std::string &rest)
{
	for (const auto &[en, es] : shot_types()) {
		const std::string key = std::string(" ") + en;
		const size_t at = text.find(key);
		if (at == std::string::npos)
			continue;
		who = text.substr(0, at);
		kind = es;
		rest = text.substr(at + key.size());
		if (!rest.empty() && rest[0] == ' ')
			rest.erase(0, 1);
		return true;
	}
	return false;
}

std::string miss(const std::string &where)
{
	static const std::vector<std::pair<const char *, const char *>> misses = {
		{"Wide Left", "desviado a la izquierda"}, {"Wide Right", "desviado a la derecha"},
		{"High and Wide Left", "alto y a la izquierda"}, {"High and Wide Right", "alto y a la derecha"},
		{"Above Crossbar", "por encima del larguero"}, {"Over Net", "por encima de la portería"},
		{"Short", "corto"}, {"Failed Bank Attempt", "rebote fallido en la valla"},
		{"Short Failed Bank Attempt", "corto, rebote fallido en la valla"},
	};
	for (const auto &[en, es] : misses) {
		if (where == en)
			return es;
	}
	return {};
}

std::string ordinal(int n)
{
	return std::to_string(n) + (n == 1 || n == 3 ? ".er" : ".º");
}

const std::vector<std::pair<const char *, const char *>> &penalties()
{
	// Longest first: "Interference - Goalkeeper" before "Interference".
	static const std::vector<std::pair<const char *, const char *>> list = {
		{"Delaying Game - Unsucc. chlg", "retrasar el juego (challenge fallido)"},
		{"Delaying Game - Puck over glass", "retrasar el juego (disco fuera de la pista)"},
		{"Delay Gm - Face-off Violation", "retrasar el juego (infracción en el saque)"},
		{"Delaying Game - Smothering puck", "retrasar el juego (cubrir el disco)"},
		{"Delaying the Game", "retrasar el juego"},
		{"Interference - Goalkeeper", "obstrucción al portero"},
		{"Too many men/ice - bench", "demasiados jugadores en la pista"},
		{"Unsportsmanlike conduct", "conducta antideportiva"},
		{"Closing hand on puck", "cerrar la mano sobre el disco"},
		{"Holding the stick", "sujetar el palo"},
		{"Abuse of officials", "abuso a los árbitros"},
		{"Game Misconduct", "mala conducta de partido"},
		{"Match Penalty", "penalización de partido"},
		{"Cross-checking", "cross-check"},
		{"High-sticking - Double minor", "palo alto (doble menor)"},
		{"High-sticking", "palo alto"},
		{"Interference", "obstrucción"},
		{"Misconduct", "mala conducta"},
		{"Embellishment", "simulación"},
		{"Instigator", "instigar la pelea"},
		{"Head-butting", "cabezazo"},
		{"Butt-ending", "golpe con la punta del palo"},
		{"Throwing equipment", "lanzar el equipo"},
		{"Illegal check to head", "carga ilegal a la cabeza"},
		{"Hooking", "enganchar"},
		{"Tripping", "zancadilla"},
		{"Holding", "sujetar"},
		{"Roughing", "brusquedad"},
		{"Slashing", "golpe con el palo"},
		{"Boarding", "carga contra la valla"},
		{"Charging", "carga"},
		{"Elbowing", "codazo"},
		{"Kneeing", "rodillazo"},
		{"Fighting", "pelea"},
		{"Spearing", "lanceo con el palo"},
		{"Clipping", "carga baja"},
		{"Diving", "simulación"},
	};
	return list;
}

std::optional<std::string> penalty(const std::string &text)
{
	for (const auto &[en, es] : penalties()) {
		const std::string key = std::string(" ") + en;
		size_t at = text.find(key);
		if (at == std::string::npos) {
			// "Delaying Game - Unsucc. chlg  served by X": no offender before it.
			if (text.rfind(en, 0) != 0)
				continue;
			at = 0;
		}
		const std::string who = at == 0 && text.rfind(en, 0) == 0 ? std::string() : text.substr(0, at);
		std::string rest = text.substr(at == 0 && who.empty() ? std::string(en).size() : at + key.size());
		std::string victim, served;
		const size_t by = rest.find(" served by ");
		if (by != std::string::npos) {
			served = rest.substr(by + 11);
			rest.erase(by);
		}
		static const std::string against = " against ";
		if (rest.rfind(against, 0) == 0)
			victim = rest.substr(against.size());
		else if (!rest.empty() && rest.find_first_not_of(' ') != std::string::npos)
			return std::nullopt;
		std::string out = "Penalización" + (who.empty() ? std::string() : " a " + who) + " por " + es;
		if (!victim.empty())
			out += " sobre " + victim;
		if (!served.empty())
			out += " (la cumple " + served + ")";
		return out + ".";
	}
	return std::nullopt;
}

} // namespace

std::optional<std::string> narrate_es(const std::string &raw)
{
	const std::string text = squash(raw);
	std::smatch m;

	static const std::regex goal(R"(^(.+?) Goal \((\d+)\)(?: (.+?))?, assists: (.+)$)");
	if (std::regex_match(text, m, goal)) {
		std::string out = "¡GOL de " + m[1].str() + "! (" + m[2].str() + ".º de la temporada";
		std::string kind;
		for (const auto &[en, es] : shot_types()) {
			if (m[3] == en)
				kind = es;
		}
		out += kind.empty() ? ")" : ", " + kind + ")";
		std::string assists = m[4].str();
		if (assists == "none") {
			out += ", sin asistencias.";
		} else {
			static const std::regex number(R"( \(\d+\))");
			assists = std::regex_replace(assists, number, "");
			const size_t comma = assists.find(", ");
			if (comma != std::string::npos)
				assists = assists.substr(0, comma) + " y " + assists.substr(comma + 2);
			out += ". Asistencias: " + assists + ".";
		}
		return out;
	}
	static const std::regex goal_bare(R"(^(.+?) Goal \((\d+)\)(?: (.+?))?$)");
	if (std::regex_match(text, m, goal_bare))
		return "¡GOL de " + m[1].str() + "! (" + m[2].str() + ".º de la temporada).";
	// Shootout goals carry no season count.
	static const std::regex shootout_goal(R"(^(.+?) Goal(?: (.+))?$)");
	if (std::regex_match(text, m, shootout_goal))
		return "¡Gol de " + m[1].str() + " en la tanda!";

	static const std::regex saved(R"(^(.+?) saved by (.+)$)");
	if (std::regex_match(text, m, saved)) {
		std::string who, kind, rest;
		if (split_shot(m[1].str(), who, kind, rest) && rest.empty())
			return "Atajada de " + m[2].str() + " ante el " + kind + " de " + who + ".";
		return "Atajada de " + m[2].str() + " ante el tiro de " + m[1].str() + ".";
	}
	static const std::regex blocked(R"(^(.+?) shot blocked by (.+)$)");
	if (std::regex_match(text, m, blocked))
		return m[2].str() + " bloquea el tiro de " + m[1].str() + ".";
	{
		std::string who, kind, rest;
		if (split_shot(text, who, kind, rest)) {
			if (rest == "Hit Right Post" || rest == "Hit Left Post")
				return "¡Al poste! " + std::string(1, char(std::toupper(kind[0]))) + kind.substr(1) + " de " + who + ".";
			if (rest == "Hit Crossbar" || rest == "Off Crossbar")
				return "¡Al larguero! " + std::string(1, char(std::toupper(kind[0]))) + kind.substr(1) + " de " + who + ".";
			const std::string where = miss(rest);
			if (!where.empty())
				return std::string(1, char(std::toupper(kind[0]))) + kind.substr(1) + " de " + who + ", " + where + ".";
		}
	}
	static const std::regex faceoff(R"(^(.+?) faceoff won against (.+)$)");
	if (std::regex_match(text, m, faceoff))
		return m[1].str() + " gana el saque ante " + m[2].str() + ".";
	static const std::regex hit(R"(^(.+?) hit (.+)$)");
	if (std::regex_match(text, m, hit))
		return "Carga de " + m[1].str() + " sobre " + m[2].str() + ".";
	static const std::regex giveaway(R"(^Giveaway by (.+)$)");
	if (std::regex_match(text, m, giveaway))
		return "Pérdida de " + m[1].str() + ".";
	static const std::regex takeaway(R"(^Takeaway by (.+)$)");
	if (std::regex_match(text, m, takeaway))
		return "Recuperación de " + m[1].str() + ".";

	static const std::regex start(R"(^Start of (?:the )?(\d)(?:st|nd|rd|th) Period$)");
	if (std::regex_match(text, m, start))
		return "Comienza el " + ordinal(std::stoi(m[1].str())) + " periodo.";
	static const std::regex end(R"(^End of (?:the )?(\d)(?:st|nd|rd|th) Period$)");
	if (std::regex_match(text, m, end))
		return "Fin del " + ordinal(std::stoi(m[1].str())) + " periodo.";
	if (text == "Start of Overtime" || text == "Start of OT")
		return "Comienza la prórroga.";
	if (text == "End of Overtime" || text == "End of OT")
		return "Fin de la prórroga.";
	if (text == "Start of Shootout")
		return "Comienza la tanda de shootout.";
	if (text == "End of Shootout" || text == "End of SO")
		return "Fin de la tanda de shootout.";
	if (text == "Game End" || text == "End of Game")
		return "Final del partido.";

	static const std::vector<std::pair<const char *, const char *>> stoppages = {
		{"Goalie Stopped", "El portero detiene el juego."},
		{"Icing", "Icing: despeje prohibido."},
		{"TV Timeout", "Pausa de televisión."},
		{"Puck in Netting", "El disco sale a la red de protección."},
		{"Off-side", "Fuera de juego."},
		{"Offside", "Fuera de juego."},
		{"Puck Frozen - Goalie", "El portero congela el disco."},
		{"Puck Frozen - Skater", "Un jugador congela el disco."},
		{"Puck Frozen", "Disco congelado."},
		{"Puck in Crowd", "El disco sale al público."},
		{"Puck in Benches", "El disco cae en los banquillos."},
		{"Puck in Penalty Benches", "El disco cae en el banquillo de castigo."},
		{"On-Ice Official", "Detiene el árbitro."},
		{"On-Ice Official Video Review", "Revisión de video arbitral."},
		{"Video Review", "Revisión de video."},
		{"High Stick", "Palo alto: se detiene el juego."},
		{"Hand Pass", "Pase con la mano."},
		{"Timeout - Visitor", "Tiempo muerto del visitante."},
		{"Timeout - Home", "Tiempo muerto del local."},
		{"Net Dislodged Offensive Skater", "Portería desplazada por un atacante."},
		{"Net Dislodged Defensive Skater", "Portería desplazada por un defensor."},
		{"Player Injury", "Jugador lesionado."},
		{"Objects on Ice", "Objetos en la pista."},
		{"Ice Problem", "Problema con el hielo."},
	};
	for (const auto &[en, es] : stoppages) {
		if (text == en)
			return std::string(es);
	}
	static const std::regex challenge(R"(^Challenge (Vis|Home|League) - (.+?) - (goal|no goal)$)");
	if (std::regex_match(text, m, challenge)) {
		const std::string who = m[1] == "Vis" ? "del visitante" : m[1] == "Home" ? "del local" : "de la liga";
		const std::string why = m[2] == "off-side" ? "fuera de juego" : m[2] == "goal interference" ? "obstrucción al portero" : m[2].str();
		return "Challenge " + who + " por " + why + ": " + (m[3] == "goal" ? "el gol vale." : "gol anulado.");
	}
	return penalty(text);
}

} // namespace hscore
