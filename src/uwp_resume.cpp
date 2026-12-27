/**************************************************************************/
/*  uwp_resume.cpp                                                        */
/**************************************************************************/
/* Super Metroid: Rebirth on the console, not part of Godot.              */
/**************************************************************************/

#include "uwp_resume.h"

#include "uwp_bridge.h"

#include "core/config/engine.h"
#include "core/io/resource_loader.h"
#include "core/object/callable_mp.h"
#include "core/object/script_language.h"
#include "core/os/os.h"
#include "core/os/thread.h"
#include "scene/2d/node_2d.h"
#include "scene/gui/color_rect.h"
#include "scene/gui/label.h"
#include "scene/main/canvas_layer.h"
#include "scene/main/scene_tree.h"
#include "scene/main/window.h"
#include "servers/audio/audio_server.h"

#include <windows.h>

#include <cstdio>
#include <string>

// The way in that the game is asked to name in these saves. No room has one: it tells them from the player's.
static const char *PLACE_NAME = "XboxPlace";
static const uint32_t BUTTON_START = 0x1;
static const uint32_t BUTTON_A = 0x4;
static const uint32_t BUTTON_B = 0x8;
static const int FAST_UPDATES = 240; // A second, on the way back: four times the game's.

static bool off = true;
static std::wstring saves; // The game's folder, with slot1.json to slot3.json and "chosen".
static std::wstring kept; // Ours: game.json, state.txt and, for an instant, the player's slot.

static std::string mode; // The screen the game last said is in control.
static bool in_game = false; // Neither the title, nor a demo, nor a scene of the story.
static std::string entered; // The room entered through a door, until Samus stands in it.
static std::string entered_at; // The door: what the room does may hang on it.
static int steady_y = 0;
static uint64_t steady_since = 0;

struct State {
	int slot = 0;
	uint64_t own = 0; // What the player's file was, to know whether they have saved since.
	uint64_t game = 0; // What the kept one is.
	int x = 0;
	int y = 0;
	std::string room; // None: the slot as the player left it.
	std::string way_in;
};
static State asked; // What the game has been asked to save.
static uint64_t asked_usec = 0;

static State back; // What is gone back to.
static bool wanted = false;
static bool going = false;
static bool swapped = false; // The kept save is in the player's slot, and theirs is aside.
static bool lent = false; // The buttons aren't the game's until they are let go of.
static uint64_t began_msec = 0;
static uint64_t arrived = 0;
static int usual_updates = 60;
static bool usual_mute = false;
static ObjectID cover;

static std::wstring slot_file(int p_slot) {
	return saves + L"slot" + std::to_wstring(p_slot) + L".json";
}

static std::wstring aside_file(int p_slot) {
	return kept + L"slot" + std::to_wstring(p_slot) + L".json";
}

static bool is_there(const std::wstring &p_path) {
	return GetFileAttributesW(p_path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

static bool read_text(const std::wstring &p_path, std::string &r_text) {
	r_text.clear();
	HANDLE file = CreateFileW(p_path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		return false;
	}
	LARGE_INTEGER size = {};
	DWORD read = 0;
	bool whole = GetFileSizeEx(file, &size) && size.QuadPart > 0 && size.QuadPart < 4 * 1024 * 1024;
	if (whole) {
		r_text.resize((size_t)size.QuadPart);
		whole = ReadFile(file, &r_text[0], (DWORD)r_text.size(), &read, nullptr) && read == r_text.size();
	}
	CloseHandle(file);
	return whole;
}

static bool write_text(const std::wstring &p_path, const std::string &p_text) {
	const std::wstring part = p_path + L".part";
	HANDLE file = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		return false;
	}
	DWORD written = 0;
	const bool whole = WriteFile(file, p_text.data(), (DWORD)p_text.size(), &written, nullptr) && written == p_text.size();
	CloseHandle(file);
	return whole && MoveFileExW(part.c_str(), p_path.c_str(), MOVEFILE_REPLACE_EXISTING);
}

static uint64_t hash_of(const std::string &p_text) {
	uint64_t hash = 14695981039346656037ull;
	for (const char c : p_text) {
		hash = (hash ^ (unsigned char)c) * 1099511628211ull;
	}
	return hash;
}

static bool has(const std::string &p_text, const char *p_what) {
	return p_text.find(p_what) != std::string::npos;
}

// Whether a save is one of these, as the game wrote it or as it is kept; and whether all of it is there.
static bool is_ours(const std::string &p_text) {
	std::string game;
	return has(p_text, "\"XboxPlace\"") || (read_text(kept + L"game.json", game) && game == p_text);
}

static bool is_whole(const std::string &p_text) {
	const size_t last = p_text.find_last_not_of(" \r\n\t");
	return last != std::string::npos && p_text[0] == '{' && p_text[last] == '}' && has(p_text, "\"EntryPoint\"");
}

static int chosen_slot() {
	std::string text;
	if (!read_text(saves + L"chosen", text)) {
		return 1;
	}
	return text.size() == 1 && text[0] >= '1' && text[0] <= '9' ? text[0] - '0' : 0;
}

static void remember(const State &p_state) {
	char numbers[96];
	snprintf(numbers, sizeof(numbers), "%d %016llx %016llx %d %d ", p_state.slot, (unsigned long long)p_state.own, (unsigned long long)p_state.game, p_state.x, p_state.y);
	write_text(kept + L"state.txt", numbers + p_state.room + " " + p_state.way_in + "\n");
}

static void forget() {
	DeleteFileW((kept + L"state.txt").c_str());
}

// The player's file goes back to its slot, over the one of ours that is there.
static void give_back(int p_slot) {
	if (is_there(aside_file(p_slot)) && !MoveFileExW(aside_file(p_slot).c_str(), slot_file(p_slot).c_str(), MOVEFILE_REPLACE_EXISTING)) {
		print_line(vformat("resume: the player's slot %d couldn't be put back, error %d", p_slot, (int)GetLastError()));
	}
	swapped = false;
}

// The player has saved since, so that the one aside is an older one. Nothing of theirs is deleted.
static void put_away(int p_slot) {
	MoveFileExW(aside_file(p_slot).c_str(), (kept + L"older" + std::to_wstring(p_slot) + L".json").c_str(), MOVEFILE_REPLACE_EXISTING);
}

void UwpResume::set_up(bool p_cut_short, bool p_off) {
	saves = std::wstring(uwp::get_local_dir()) + L"saves\\";
	kept = std::wstring(uwp::get_local_dir()) + L"resume\\";
	CreateDirectoryW(kept.c_str(), nullptr);

	// The last run ended with the player's file aside. In its slot there's nothing, or one of ours; or, if they saved
	// just then, a newer one of theirs.
	for (int slot = 1; slot <= 9; slot++) {
		std::string text;
		if (!is_there(aside_file(slot))) {
			continue;
		}
		if (read_text(slot_file(slot), text) && is_whole(text) && !is_ours(text)) {
			put_away(slot);
		} else {
			give_back(slot);
			print_line(vformat("resume: the player's slot %d put back", slot));
		}
	}

	off = p_off;
	std::string text;
	if (off || !p_cut_short || !read_text(kept + L"state.txt", text)) {
		forget();
		return;
	}
	char room[260] = {};
	char way_in[100] = {};
	unsigned long long own = 0;
	unsigned long long kept_one = 0;
	if (sscanf_s(text.c_str(), "%d %llx %llx %d %d %259s %99s", &back.slot, &own, &kept_one, &back.x, &back.y, room, (unsigned)sizeof(room), way_in, (unsigned)sizeof(way_in)) < 5) {
		forget();
		return;
	}
	std::string slot, game;
	if (back.slot < 1 || back.slot != chosen_slot() || !read_text(slot_file(back.slot), slot)) {
		forget();
		return;
	}
	if (way_in[0] != '\0' && hash_of(slot) == own && read_text(kept + L"game.json", game) && hash_of(game) == kept_one) {
		back.room = room;
		back.way_in = way_in;
	}
	wanted = true;
	print_line(vformat("resume: to go on with slot %d, in %s", back.slot, back.room.empty() ? String("the place it was saved at") : String::utf8((back.room + ", from " + back.way_in).c_str())));
}

static bool is_one_of(const std::string &p_mode, std::initializer_list<const char *> p_modes) {
	for (const char *one : p_modes) {
		if (p_mode == one) {
			return true;
		}
	}
	return false;
}

void UwpResume::told(const char *p_line) {
	if (off || !Thread::is_main_thread()) {
		return;
	}
	if (const char *at = strstr(p_line, "] in control: ")) {
		mode = at + strlen("] in control: ");
		if (going && mode == "FileSelectMode" && !back.room.empty()) {
			// It has read the slots, and shows the player's.
			if (MoveFileExW(slot_file(back.slot).c_str(), aside_file(back.slot).c_str(), 0)) {
				swapped = CopyFileW((kept + L"game.json").c_str(), slot_file(back.slot).c_str(), TRUE);
				if (!swapped) {
					give_back(back.slot);
				}
			}
		} else if (mode == "GameLoad") {
			in_game = true;
			if (!going) {
				State state;
				state.slot = chosen_slot();
				remember(state);
			}
		} else if (mode == "PlayingMode") {
			in_game = true; // A demo is told as one, and a page that a mod lays over play goes back to it.
		} else if (!is_one_of(mode, { "Arrival", "DoorTransitionMode", "MessageBoxMode", "PauseScreen", "OptionsMenuMode", "TouchLayoutMode", "SaveMapMode", "SpacetimeFold", "DeathBlackOut", "DeathMode", "GameOverMode", "TimeUpMode" })) {
			in_game = false;
			if (!going && !wanted) {
				forget();
			}
		}
		if (asked.slot != 0 && !is_one_of(mode, { "PlayingMode", "MessageBoxMode", "PauseScreen" })) {
			if (mode == "GameLoad") {
				give_back(asked.slot); // The game lets go of what it was asked.
				asked = State();
			} else {
				CopyFileW(aside_file(asked.slot).c_str(), slot_file(asked.slot).c_str(), TRUE); // It may still write it, but the slots are looked at.
			}
		}
	} else if (const char *at = strstr(p_line, "] room: ")) {
		at += strlen("] room: ");
		const char *end = strstr(at, ", entered at ");
		entered = end && in_game && mode == "DoorTransitionMode" ? std::string(at, end - at) : std::string();
		entered_at = end ? end + strlen(", entered at ") : "";
		steady_since = 0;
		if (swapped) {
			give_back(back.slot); // Loaded.
		}
	}
}

// Play's own node, if nothing is over it: what the game lays over play comes after it.
static Node *find_play() {
	SceneTree *tree = SceneTree::get_singleton();
	Node *scene = tree ? tree->get_current_scene() : nullptr;
	Node *picture = scene ? scene->get_node_or_null(NodePath("Picture")) : nullptr;
	return picture && picture->get_child_count() > 0 ? picture->get_child(picture->get_child_count() - 1) : nullptr;
}

static Node *find_room(Node *p_play, const std::string &p_scene) {
	const String scene = String::utf8(p_scene.c_str());
	for (int i = 0; p_play && i < p_play->get_child_count(); i++) {
		Node2D *one = Object::cast_to<Node2D>(p_play->get_child(i));
		if (one && one->is_visible() && one->get_scene_file_path() == scene) {
			return one;
		}
	}
	return nullptr;
}

// A station takes hold of whoever stands in it, and asks: not while a game is loaded.
static bool is_in_station(Node *p_room, const Point2i &p_place) {
	for (int i = 0; i < p_room->get_child_count(); i++) {
		Node2D *one = Object::cast_to<Node2D>(p_room->get_child(i));
		if (one && one->get("HowUsed").get_type() == Variant::INT && Rect2i(Point2i(one->get_position()), Vector2i(one->get("Size"))).grow(16).has_point(p_place)) {
			return true;
		}
	}
	return false;
}

// Samus stands in the room she has just come into: the game is asked for a save of it as it is, to be gone back to here.
static void ask_for_save(Node *p_room, const Point2i &p_place) {
	State state;
	state.slot = chosen_slot();
	state.x = p_place.x;
	state.y = p_place.y;
	state.room = entered;
	state.way_in = entered_at;
	entered.clear();
	std::string own;
	if (state.slot == 0 || !read_text(slot_file(state.slot), own) || is_ours(own)) {
		return;
	}
	state.own = hash_of(own);
	asked_usec = OS::get_singleton()->get_ticks_usec();
	Node2D *station = memnew(Node2D);
	station->set_script(ResourceLoader::load("res://engine/world/objects/station/Station.cs"));
	station->set("ResumesAt", String(PLACE_NAME));
	if (String(station->get("ResumesAt")) == PLACE_NAME && MoveFileExW(slot_file(state.slot).c_str(), aside_file(state.slot).c_str(), 0)) {
		asked = state;
		station->call("EnterRoom", p_room);
		station->call("RequestSave");
	} else {
		print_line("resume: the game can't be asked for a save");
	}
	memdelete(station);
}

// The game writes it with its next update of play; after a message, if one has just come up.
static void take_save() {
	std::string text;
	if (!read_text(slot_file(asked.slot), text)) {
		if (OS::get_singleton()->get_ticks_usec() - asked_usec > 2000000) {
			CopyFileW(aside_file(asked.slot).c_str(), slot_file(asked.slot).c_str(), TRUE); // Theirs is there meanwhile.
		}
		return;
	}
	if (hash_of(text) == asked.own) {
		return;
	}
	State state = asked;
	asked = State();
	const size_t place = text.find("\"XboxPlace\"");
	if (place == std::string::npos) {
		put_away(state.slot);
		return;
	}
	text.replace(place + 1, strlen(PLACE_NAME), state.way_in);
	state.game = hash_of(text);
	// Against the clock there's no going back: what is left of it isn't in a save.
	const bool escaping = has(text, "\"escape_started\"") || (has(state.room, "/ceres/") && has(text, "\"ceres_self_destruct_started\""));
	const bool taken = !escaping && write_text(kept + L"game.json", text);
	give_back(state.slot);
	if (taken) {
		remember(state);
	}
	print_line(vformat("resume: %s, at %d, %d%s (%d ms)", String::utf8(state.room.c_str()), state.x, state.y, taken ? "" : ", not kept", (int)((OS::get_singleton()->get_ticks_usec() - asked_usec) / 1000)));
}

static void look_for_place() {
	Node *room = find_room(find_play(), entered);
	Node2D *samus = room ? Object::cast_to<Node2D>(room->get("Player").operator Object *()) : nullptr;
	const uint64_t now = Engine::get_singleton()->get_physics_frames();
	if (!samus) {
		steady_since = now;
		return;
	}
	const Point2i place = samus->get_position().floor();
	if (place.y != steady_y || String(samus->get("Form")) != "standing" || !bool(samus->get("IsOnGround")) || bool(samus->get("IsDying"))) {
		steady_y = place.y;
		steady_since = now;
		return;
	}
	if (now - steady_since >= 10 && !is_in_station(room, place)) {
		ask_for_save(room, place);
	}
}

// Who comes in by a door is put at a point of its own, which here is where Samus stood.
static void put_place(Node *p_node) {
	if (p_node->get_scene_file_path() != String::utf8(back.room.c_str())) {
		return;
	}
	Node2D *door = Object::cast_to<Node2D>(p_node->get_node_or_null(NodePath(back.way_in.c_str())));
	if (door && door->get("ArrivalOffset").get_type() == Variant::VECTOR2I) {
		door->set("ArrivalOffset", Point2i(back.x, back.y) - Point2i(door->get_position().round()));
	} else {
		print_line(vformat("resume: %s has no door %s", String::utf8(back.room.c_str()), String::utf8(back.way_in.c_str())));
	}
}

static void begin() {
	wanted = false;
	going = true;
	began_msec = OS::get_singleton()->get_ticks_msec();
	arrived = 0;
	SceneTree *tree = SceneTree::get_singleton();
	if (!back.room.empty()) {
		tree->connect("node_added", callable_mp_static(&put_place));
	}
	usual_updates = Engine::get_singleton()->get_physics_ticks_per_second();
	Engine::get_singleton()->set_physics_ticks_per_second(FAST_UPDATES);
	usual_mute = AudioServer::get_singleton()->is_bus_mute(0);
	AudioServer::get_singleton()->set_bus_mute(0, true);

	std::string options;
	read_text(std::wstring(uwp::get_local_dir()) + L"options.json", options);
	CanvasLayer *layer = memnew(CanvasLayer);
	layer->set_name("XboxResume");
	layer->set_layer(900);
	ColorRect *black = memnew(ColorRect);
	black->set_color(Color(0, 0, 0));
	black->set_anchors_preset(Control::PRESET_FULL_RECT);
	layer->add_child(black);
	Label *label = memnew(Label);
	label->set_text(has(options, "\"spanish\"") ? String::utf8("Volviendo a la partida…\nB: ir al título") : String::utf8("Back to the game…\nB: to the title"));
	label->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
	label->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
	label->set_anchors_preset(Control::PRESET_FULL_RECT);
	label->add_theme_font_size_override("font_size", 8);
	layer->add_child(label);
	tree->get_root()->add_child(layer);
	cover = layer->get_instance_id();
}

static void finish(const char *p_how) {
	going = false;
	if (swapped) {
		give_back(back.slot);
	}
	SceneTree *tree = SceneTree::get_singleton();
	const Callable placing = callable_mp_static(&put_place);
	if (tree->is_connected("node_added", placing)) {
		tree->disconnect("node_added", placing);
	}
	Engine::get_singleton()->set_physics_ticks_per_second(usual_updates);
	AudioServer::get_singleton()->set_bus_mute(0, usual_mute);
	if (Node *layer = ObjectDB::get_instance<Node>(cover)) {
		layer->queue_free();
	}
	print_line(vformat("resume: %s, after %d ms", p_how, (int)(OS::get_singleton()->get_ticks_msec() - began_msec)));
}

void UwpResume::step() {
	if (off) {
		return;
	}
	if (wanted && mode == "TitleMode") {
		begin();
	}
	if (!going) {
		if (asked.slot != 0) {
			take_save();
		} else if (!entered.empty()) {
			look_for_place();
		}
		return;
	}
	const uint64_t now = Engine::get_singleton()->get_physics_frames();
	if (mode == "Arrival") {
		// The screen stays black for 67 updates, and comes up at the game's own pace.
		if (arrived == 0) {
			arrived = now;
		} else if (now - arrived >= 60) {
			finish("back in the game");
		}
	} else if (!is_one_of(mode, { "TitleMode", "FileSelectMode", "OptionsMode", "SaveMapMode", "GameLoad", "PlayingMode" })) {
		finish("the game shows something else");
	} else if (OS::get_singleton()->get_ticks_msec() - began_msec > 20000) {
		finish("it takes too long, so the player goes on");
	}
}

void UwpResume::use_pads(uwp::GamepadState *r_pads) {
	if (!going && !lent) {
		return;
	}
	uint32_t buttons = 0;
	for (int i = 0; i < uwp::MAX_GAMEPADS; i++) {
		buttons |= r_pads[i].buttons;
		const bool connected = r_pads[i].connected;
		r_pads[i] = uwp::GamepadState();
		r_pads[i].connected = connected;
	}
	lent = buttons != 0;
	const bool choosing = is_one_of(mode, { "TitleMode", "FileSelectMode", "OptionsMode", "SaveMapMode" });
	if (going && choosing) {
		const uint64_t since = OS::get_singleton()->get_ticks_msec() - began_msec;
		if (buttons & BUTTON_B) {
			finish("the player would rather have the title");
			forget();
		} else if (since / 100 % 3 == 1) {
			r_pads[0].connected = true;
			r_pads[0].buttons = since < 8000 ? BUTTON_START : BUTTON_A; // The player may have given START something else to do.
		}
	}
}
