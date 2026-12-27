/**************************************************************************/
/*  uwp_resume.h                                                          */
/**************************************************************************/
/* Super Metroid: Rebirth on the console, not part of Godot.              */
/**************************************************************************/

#pragma once

namespace uwp {
struct GamepadState;
}

// The console ends the game once it is out of sight. Opened again, play goes on in the room it was in.
//
// The game has no save but the ones made at a station, and none of its code is changed here. So the game itself is asked
// for one more save each time a room is entered through a door, as a station would ask it, and what it writes is
// taken out of the player's slot at once and kept aside. The player's own file is only ever renamed, never written.
// The next start puts the kept one in the slot, presses the buttons that load it, and gives the player's file back.
namespace UwpResume {
void set_up(bool p_cut_short, bool p_off); // Before the game starts. Whether the console ended the last run.
void told(const char *p_line); // Each line the game logs: it says which screen is in control and which room is entered.
void step(); // Once a picture, between the game's updates.
void use_pads(uwp::GamepadState *r_pads); // While it goes back, the buttons are pressed here and not by the player.
} // namespace UwpResume
