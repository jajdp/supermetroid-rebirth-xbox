#include "pipeline_recipes.h"

#include <windows.h>

#include <string.h>

static const wchar_t FILE_NAME[] = L"recipes.bin";

static uint64_t hash_bytes(uint64_t p_hash, const void *p_data, size_t p_size) {
	const uint8_t *data = (const uint8_t *)p_data;
	while (p_size >= 8) {
		uint64_t word = 0;
		memcpy(&word, data, 8);
		p_hash = (p_hash ^ word) * 0xff51afd7ed558ccdull;
		p_hash ^= p_hash >> 32;
		data += 8;
		p_size -= 8;
	}
	for (; p_size > 0; p_size--) {
		p_hash = (p_hash ^ (*data++ + 1)) * 1099511628211ull;
	}
	return p_hash ^ (p_hash >> 29);
}

static size_t padded(size_t p_size) {
	return (p_size + 7) & ~size_t(7);
}

std::string PipelineRecipes::_beginning(const std::string &p_identity) {
	std::string text = "Rebirth's shader recipes, 1\n" + p_identity + "\n";
	text.resize(padded(text.size()), '\n');
	return text;
}

// What the hash is of: the kind, the size and the bytes, so that a file of zeros is not taken for anything.
void PipelineRecipes::_append(std::vector<uint8_t> &r_bytes, uint32_t p_kind, const void *p_first, size_t p_first_size, const void *p_second, size_t p_second_size) {
	Head head;
	head.kind = p_kind;
	head.size = uint32_t(p_first_size + p_second_size);
	const size_t at = r_bytes.size();
	r_bytes.resize(at + sizeof(Head) + padded(head.size), 0);
	uint8_t *body = r_bytes.data() + at + sizeof(Head);
	if (p_first_size) {
		memcpy(body, p_first, p_first_size);
	}
	if (p_second_size) {
		memcpy(body + p_first_size, p_second, p_second_size);
	}
	head.hash = hash_bytes(hash_bytes(1, &head, 8), body, head.size);
	memcpy(r_bytes.data() + at, &head, sizeof(Head));
}

bool PipelineRecipes::is_for(const std::wstring &p_directory, const std::string &p_identity) {
	HANDLE handle = CreateFileW((p_directory + FILE_NAME).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (handle == INVALID_HANDLE_VALUE) {
		return false;
	}
	const std::string wanted = _beginning(p_identity);
	std::string found(wanted.size(), 0);
	DWORD read = 0;
	const bool same = ReadFile(handle, &found[0], (DWORD)found.size(), &read, nullptr) && read == found.size() && found == wanted;
	CloseHandle(handle);
	return same;
}

bool PipelineRecipes::start_over(const std::wstring &p_directory, const std::string &p_identity) {
	CreateDirectoryW(p_directory.c_str(), nullptr);
	HANDLE handle = CreateFileW((p_directory + FILE_NAME).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (handle == INVALID_HANDLE_VALUE) {
		return false;
	}
	const std::string text = _beginning(p_identity);
	DWORD written = 0;
	const bool whole = WriteFile(handle, text.data(), (DWORD)text.size(), &written, nullptr) && written == text.size();
	CloseHandle(handle);
	return whole;
}

bool PipelineRecipes::open(const std::wstring &p_directory, const std::string &p_identity) {
	directory = p_directory;
	// Others may read it meanwhile, but not write: a second device goes without.
	HANDLE handle = CreateFileW((p_directory + FILE_NAME).c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (handle == INVALID_HANDLE_VALUE) {
		return false;
	}
	LARGE_INTEGER size = {};
	const std::string beginning = _beginning(p_identity);
	if (!GetFileSizeEx(handle, &size) || uint64_t(size.QuadPart) < beginning.size() || uint64_t(size.QuadPart) > MAX_BYTES + 16 * 1024 * 1024) {
		CloseHandle(handle);
		return false;
	}
	const size_t total = size_t(size.QuadPart);
	read_bytes.assign(padded(total) / 8, 0);
	uint8_t *bytes = (uint8_t *)read_bytes.data();
	DWORD read = 0;
	if (!ReadFile(handle, bytes, (DWORD)total, &read, nullptr) || read != total || memcmp(bytes, beginning.data(), beginning.size()) != 0) {
		CloseHandle(handle);
		read_bytes.clear();
		return false;
	}

	std::unordered_map<uint64_t, size_t> places;
	std::vector<uint64_t> used_order;
	size_t at = beginning.size();
	while (at + sizeof(Head) <= total) {
		Head head;
		memcpy(&head, bytes + at, sizeof(Head));
		const uint8_t *body = bytes + at + sizeof(Head);
		if (head.size > total - at - sizeof(Head) || padded(head.size) > total - at - sizeof(Head) || hash_bytes(hash_bytes(1, &head, 8), body, head.size) != head.hash) {
			break;
		}
		if (head.kind == 0) {
			Piece piece;
			piece.data = body;
			piece.size = head.size;
			read_codes.push_back(piece);
			numbers.emplace(hash_bytes(head.size, body, head.size), code_count++);
		} else if (head.kind == KIND_USED) {
			uint64_t check = 0;
			if (head.size != sizeof(check)) {
				break;
			}
			memcpy(&check, body, sizeof(check));
			if (used.insert(check).second) {
				used_order.push_back(check);
			}
		} else {
			Names names;
			if (head.size < sizeof(Names)) {
				break;
			}
			memcpy(&names, body, sizeof(Names));
			bool all_there = true;
			for (uint32_t number : names.codes) {
				all_there = all_there && number <= code_count;
			}
			if (!all_there) {
				break;
			}
			if (known.insert(names.check).second) {
				places.emplace(names.check, at);
				read_recipes.push_back(at);
			}
		}
		at += sizeof(Head) + padded(head.size);
	}

	std::vector<size_t> ordered;
	for (uint64_t check : used_order) {
		const auto place = places.find(check);
		if (place != places.end()) {
			ordered.push_back(place->second);
		}
	}
	read_used = uint32_t(ordered.size());
	for (size_t place : read_recipes) {
		Names names;
		memcpy(&names, bytes + place + sizeof(Head), sizeof(Names));
		if (!used.count(names.check)) {
			ordered.push_back(place);
		}
	}
	read_recipes.swap(ordered);

	// Whatever is after the last whole one goes, and new ones are written from there.
	LARGE_INTEGER end = {};
	end.QuadPart = (LONGLONG)at;
	if (!SetFilePointerEx(handle, end, nullptr, FILE_BEGIN) || (at != total && !SetEndOfFile(handle))) {
		CloseHandle(handle);
		return false; // What was read can be used all the same.
	}
	file = handle;
	file_bytes = at;
	return true;
}

PipelineRecipes::Recipe PipelineRecipes::get(uint32_t p_index) const {
	const uint8_t *at = (const uint8_t *)read_bytes.data() + read_recipes[p_index];
	Head head;
	Names names;
	memcpy(&head, at, sizeof(Head));
	memcpy(&names, at + sizeof(Head), sizeof(Names));
	Recipe recipe;
	recipe.kind = head.kind;
	recipe.check = names.check;
	for (uint32_t i = 0; i < CODES; i++) {
		if (names.codes[i]) {
			recipe.codes[i] = read_codes[names.codes[i] - 1];
		}
	}
	recipe.description.data = at + sizeof(Head) + sizeof(Names);
	recipe.description.size = head.size - sizeof(Names);
	return recipe;
}

void PipelineRecipes::forget_read() {
	std::vector<uint64_t>().swap(read_bytes);
	std::vector<Piece>().swap(read_codes);
	std::vector<size_t>().swap(read_recipes);
}

bool PipelineRecipes::add(const Recipe &p_recipe) {
	std::lock_guard<std::mutex> lock(mutex);
	if (!file || known.count(p_recipe.check)) {
		return false;
	}
	if (file_bytes >= MAX_BYTES) {
		return false;
	}

	std::vector<uint8_t> bytes;
	Names names;
	names.check = p_recipe.check;
	for (uint32_t i = 0; i < CODES; i++) {
		const Piece &piece = p_recipe.codes[i];
		if (piece.size == 0) {
			continue;
		}
		const uint64_t hash = hash_bytes(piece.size, piece.data, piece.size);
		const auto found = numbers.find(hash);
		if (found != numbers.end()) {
			names.codes[i] = found->second + 1;
			continue;
		}
		_append(bytes, 0, piece.data, piece.size, nullptr, 0);
		numbers.emplace(hash, code_count);
		names.codes[i] = ++code_count;
	}
	_append(bytes, p_recipe.kind, &names, sizeof(Names), p_recipe.description.data, p_recipe.description.size);

	if (!_write(bytes)) {
		return false;
	}
	known.insert(p_recipe.check);
	return true;
}

bool PipelineRecipes::mark_used(uint64_t p_check) {
	std::lock_guard<std::mutex> lock(mutex);
	if (!file || !used.insert(p_check).second) {
		return false;
	}
	std::vector<uint8_t> bytes;
	_append(bytes, KIND_USED, &p_check, sizeof(p_check), nullptr, 0);
	return _write(bytes);
}

bool PipelineRecipes::_write(const std::vector<uint8_t> &p_bytes) {
	DWORD written = 0;
	if (!WriteFile((HANDLE)file, p_bytes.data(), (DWORD)p_bytes.size(), &written, nullptr) || written != p_bytes.size()) {
		// No room, most likely. What there is stays as it was, and no more are written in this run.
		LARGE_INTEGER end = {};
		end.QuadPart = (LONGLONG)file_bytes;
		if (SetFilePointerEx((HANDLE)file, end, nullptr, FILE_BEGIN)) {
			SetEndOfFile((HANDLE)file);
		}
		CloseHandle((HANDLE)file);
		file = nullptr;
		return false;
	}
	file_bytes += p_bytes.size();
	return true;
}

void PipelineRecipes::close() {
	std::lock_guard<std::mutex> lock(mutex);
	if (file) {
		CloseHandle((HANDLE)file);
		file = nullptr;
	}
}
