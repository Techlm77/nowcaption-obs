// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: a small JSON reader for the language catalogue and pack manifests (and the tests'
// clip lists). Strict: anything that is not JSON is an error.
#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace nc {

struct Json {
	enum Type { Null, Bool, Number, String, Array, Object } type = Null;
	bool b = false;
	double num = 0.0;
	bool integer = false; // written without a fraction or exponent
	std::string str;
	std::vector<Json> arr;
	std::map<std::string, Json> obj;

	const Json *get(const std::string &key) const; // nullptr if not an object or no such key
	std::string string_or(const std::string &key, const std::string &fallback = "") const;
	bool is_int() const { return type == Number && integer; }
};

// false and *error set if text is not JSON (at most max_depth levels deep).
bool parse_json(const std::string &text, Json &out, std::string *error = nullptr, int max_depth = 32);
std::string json_quote(const std::string &s); // a JSON string literal

} // namespace nc
