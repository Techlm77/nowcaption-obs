// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the catalogue of languages (the desktop app's catalogue.py checks, one for one).
#include "packs/catalogue.h"

#include "packs/names.h"
#include "util/json.h"

#include <string>
#include <utility>

namespace nc {

static const size_t MAX_CATALOGUE = 256 * 1024;
static const uint64_t MAX_PACK = 1000000000ULL;
// The format this plugin reads: 2 added languages written without spaces (Chinese), 3 languages written right to left
// (Persian), 4 Japanese, which needs a Japanese font (the desktop app brings its own from 1.2.18), 5 Hindi, written in
// Devanagari, which needs a Devanagari font (Debian and openSUSE install none: the plugin brings NowCaption's own from
// 0.1.10, as the desktop app does from 1.2.27). Each version reads its own file and any older format: 0.1.0
// languages-2.json, 0.1.1 and 0.1.2 languages-3.json, 0.1.3 to 0.1.9 languages-4.json, which leave out what they
// would draw wrongly; 0.1.10 reads languages-5.json.
static const int CATALOGUE_VERSION = 5;

std::string language_title(const std::string &name, const std::string &native)
{
	if (native.empty() || native == name)
		return name;
	std::string n = name;
	size_t bracket = n.find(" (");
	if (!n.empty() && n.back() == ')' && bracket != std::string::npos)
		n = n.substr(0, bracket);
	return n + " (" + native + ")";
}

static bool parse_offer(const Json &p, Offer &o, std::string &why)
{
	auto fail = [&why](std::string reason) {
		why = std::move(reason);
		return false;
	};
	if (p.type != Json::Object)
		return fail("an entry is not a pack");
	o.language = p.string_or("language");
	if (!valid_language(o.language))
		return fail("bad language");
	const Json *version = p.get("version");
	if (!version || !version->is_int() || version->num <= 0 || version->num >= 1000000)
		return fail("bad version");
	o.version = (int)version->num;
	o.id = "nowcaption-" + o.language + "-v" + std::to_string(o.version);
	if (p.string_or("id") != o.id)
		return fail("id does not match " + o.id);
	o.file = p.string_or("file");
	if (o.file != o.id + ".tar.gz" && o.file != o.id + ".tar")
		return fail("bad file name for " + o.id);
	if (!json_uint(p.get("bytes"), o.bytes) || !json_uint(p.get("unpacked_bytes"), o.unpacked_bytes) ||
	    o.bytes == 0 || o.unpacked_bytes == 0 || o.bytes > MAX_PACK || o.unpacked_bytes > MAX_PACK)
		return fail("bad size for " + o.id);
	o.sha256 = p.string_or("sha256");
	if (!valid_sha256(o.sha256))
		return fail("bad SHA-256 for " + o.id);
	o.name = text_of(p.get("name"), 60);
	o.native = text_of(p.get("native"), 60);
	if (o.name.empty())
		return fail("no name for " + o.id);
	if (o.native.empty())
		o.native = o.name;
	o.licence = text_of(p.get("licence"), 80);
	o.wer_youtube = json_number(p.get("wer_youtube"));
	o.cer_youtube = json_number(p.get("cer_youtube"));
	return true;
}

bool parse_catalogue(const std::string &data, Catalogue &out, std::string *error)
{
	auto fail = [&](const std::string &why) {
		if (error)
			*error = why;
		return false;
	};
	if (data.size() > MAX_CATALOGUE)
		return fail("it is too large");
	Json c;
	if (!parse_json(data, c) || c.type != Json::Object)
		return fail("it is not a list of languages");
	const Json *packs = c.get("packs"), *form = c.get("catalogue");
	if (!packs || packs->type != Json::Array || !form || !form->is_int() || form->num < 1)
		return fail("it is not a list of languages");
	if (form->num > CATALOGUE_VERSION)
		return fail("it needs a newer NowCaption for OBS");
	out = Catalogue();
	for (const Json &p : packs->arr) {
		Offer o;
		std::string why;
		if (!parse_offer(p, o, why))
			continue; // left out; the others are kept
		auto it = out.offers.find(o.language);
		if (it == out.offers.end() || o.version > it->second.version)
			out.offers[o.language] = o;
	}
	out.updated = c.string_or("updated").substr(0, 10);
	return true;
}

} // namespace nc
