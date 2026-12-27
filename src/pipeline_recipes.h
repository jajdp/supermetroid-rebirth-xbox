#pragma once

// Rebirth. The Xbox's driver can't hand over a compiled pipeline to be kept: asking for one, or for a pipeline library,
// makes it lose the device. Nor does it keep them by itself, as a PC's does. So what is kept between runs is what each one
// is made from: the code of its shaders, its root signature and its description. Threads in the background compile them
// again in every start, before the game asks for them.
//
// This is the file they're kept in: pieces of code, each written once, recipes that name them by their number, and which of
// them the game has asked for while being played: those go first in the next start. It only grows. What isn't whole at its
// end, since the console may end the app at any moment, is cut off when it's opened.
//
// No engine headers here nor in the .cpp file, so that the two can be tried by themselves.

#include <stddef.h>
#include <stdint.h>

#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class PipelineRecipes {
public:
	static const uint32_t CODES = 3; // The root signature, and the code of one or two stages.
	static const uint32_t KIND_USED = 0x80000000;
	static const uint64_t MAX_BYTES = 192 * 1024 * 1024;

	struct Piece {
		const uint8_t *data = nullptr;
		size_t size = 0;
	};
	struct Recipe {
		uint32_t kind = 0; // The caller's. Neither zero nor KIND_USED.
		uint64_t check = 0; // What tells this pipeline apart from any other.
		Piece codes[CODES];
		Piece description; // Aligned to eight bytes when read.
	};

private:
	struct Head {
		uint32_t kind = 0; // Zero for a piece of code.
		uint32_t size = 0;
		uint64_t hash = 0;
	};
	struct Names {
		uint64_t check = 0;
		uint32_t codes[CODES] = {}; // Number of the piece plus one. Zero for none.
		uint32_t reserved = 0;
	};

	std::wstring directory;
	void *file = nullptr; // Null if there's none, or it couldn't be written to.
	uint64_t file_bytes = 0;
	std::vector<uint64_t> read_bytes; // The whole file as it was when opened, aligned.
	std::vector<Piece> read_codes;
	std::vector<size_t> read_recipes; // Where each one's head is. The ones used before go first, in the order they were.
	uint32_t read_used = 0;

	std::mutex mutex; // For the ones below and for writing.
	std::unordered_map<uint64_t, uint32_t> numbers; // Of the pieces of code, by their hash.
	std::unordered_set<uint64_t> known;
	std::unordered_set<uint64_t> used;
	uint32_t code_count = 0;

	static std::string _beginning(const std::string &p_identity);
	bool _write(const std::vector<uint8_t> &p_bytes);
	static void _append(std::vector<uint8_t> &r_bytes, uint32_t p_kind, const void *p_first, size_t p_first_size, const void *p_second, size_t p_second_size);

public:
	// Whether the file in the directory (with a backslash at its end) was started for this identity.
	static bool is_for(const std::wstring &p_directory, const std::string &p_identity);
	// Puts a file with no recipes in the place of the one there may be.
	static bool start_over(const std::wstring &p_directory, const std::string &p_identity);

	bool open(const std::wstring &p_directory, const std::string &p_identity);
	bool is_open() const { return file != nullptr; }
	uint64_t get_bytes() const { return file_bytes; }
	uint32_t get_count() const { return uint32_t(read_recipes.size()); } // Those there were when it was opened...
	uint32_t get_used_count() const { return read_used; } // ...and how many of them, the first ones, had been used.
	Recipe get(uint32_t p_index) const; // From any thread, until they're forgotten.
	void forget_read();
	void close();

	// From any thread. Answers whether it was written: it isn't if it's known already.
	bool add(const Recipe &p_recipe);
	bool mark_used(uint64_t p_check);
};
