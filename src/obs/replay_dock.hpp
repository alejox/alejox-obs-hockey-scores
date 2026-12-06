// OBS adapter: the "Hockey · Replays" dock. It follows the game the linked sources show,
// lists its plays and drives the replay cursor the rink, the play-by-play and the score
// flow read: back and forward through the game, and back to live. UI thread.
#pragma once

namespace hscore::obs {

// From obs_module_load: adds the dock and its hotkeys.
void create_replay_dock();
// When OBS starts closing (OBS_FRONTEND_EVENT_EXIT): stops the dock's feeds and hotkeys
// while Qt and the services still exist.
void shutdown_replay_dock();

} // namespace hscore::obs
