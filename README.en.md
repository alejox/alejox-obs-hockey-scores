# AC Hockey Scores

Native OBS Studio plugin that shows **a live ice hockey game**: the score with team logos, the rink with every shot and goal, live play-by-play, team stats, the score by period, game leaders and the standings. Made for reaction streams: your audience follows the game through data, without the footage.

[Español](README.md)

## Features

- **League → Game**: NHL, NCAA (men's and women's), Olympics and the World Cup of Hockey, plus "🔴 Live now (all leagues)".
- **9 sources**, each separate under "Sources → +": Scoreboard (6 designs, with period and clock), Live rink (top-down or arena perspective, every shot attempt where it was taken, the puck sliding to the net), Live play-by-play (in Spanish when OBS is in Spanish), Game stats, Score by period, Score flow, Game leaders (with photos), Standings and Today's results.
- **Linked sources**: change the game in one source and every linked one follows.
- **Replay dock** (**View → Docks → Hockey · Replays**): step back or forward through the plays of the game and the Live rink replays them with the puck moving, while the Live play-by-play and Score flow go back to that moment with the score as it stood. First, previous, replay, next and "LIVE" buttons; a game line with the periods, goals and penalties (click to jump to a moment); All, Goals, Shots and Penalties filters; puck speed; automatic replay of every goal (back to live after 12 s); optional "REPLAY · 2P 12:31" mark; hotkeys in **Settings → Hotkeys**; and the Ko-fi support button.
- **Updates itself** and shows what each version brings.

## Install

Download your platform's file from [Releases](https://github.com/alejox/alejox-obs-hockey-scores/releases) and follow `INSTALL.txt`. Then in OBS: **Sources → + → Hockey · …**.

## Data

Scores, plays, logos and photos come from ESPN's public API; no key or account needed. The API is unofficial and may change without notice. The rink and the play-by-play are filled for the NHL only: ESPN publishes no plays for college or Olympic games.

Is it useful? [Buy me a coffee on Ko-fi](https://ko-fi.com/alejoxcode).

GPL-2.0, like OBS Studio.
