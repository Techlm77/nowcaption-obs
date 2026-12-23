// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: language packs' manifests and the packs installed (the desktop app's packs.py checks,
// one for one).
#include "packs/manifest.h"

#include "packs/names.h"
#include "util/files.h"
#include "util/json.h"

#include <algorithm>
#include <set>
#include <system_error>

namespace nc {

static const size_t MAX_MANIFEST = 256 * 1024;
static const uint64_t MAX_FILE = 2000000000ULL;
static const char *MANIFEST = "manifest.json";
static const char *CHECKSUMS = "SHA256SUMS";
static const char *ASR_FILES[] = {"tokens.txt", "encoder.int8.onnx", "decoder.int8.onnx", "joiner.int8.onnx"};

bool Pack::cased() const
{
	std::string w = writes;
	std::transform(w.begin(), w.end(), w.begin(), [](char c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; });
	return w.find("capital") != std::string::npos || w.find("punctuation") != std::string::npos;
}

bool parse_manifest(const std::string &data, const std::string &folder_name, Pack &out, std::string *error)
{
	auto fail = [&](const std::string &why) {
		if (error)
			*error = why;
		return false;
	};
	if (data.size() > MAX_MANIFEST)
		return fail("its manifest is too large");
	Json m;
	std::string why;
	if (!parse_json(data, m, &why))
		return fail("its manifest cannot be read (" + why + ")");
	if (m.type != Json::Object)
		return fail("its manifest cannot be read");
	std::string id = m.string_or("id"), language;
	int version = 0;
	if (!valid_pack_id(id, &language, &version) || id != folder_name)
		return fail("its manifest is for another pack");
	const Json *v = m.get("version");
	if (m.string_or("language") != language || !v || !v->is_int() || (int)v->num != version)
		return fail("its manifest does not match its name");
	Pack p;
	p.id = id;
	p.language = language;
	p.version = version;
	p.name = text_of(m.get("language_name"), 60);
	if (p.name.empty())
		return fail("its manifest has no language name");
	std::set<std::string> seen;
	const Json *files = m.get("files");
	if (files && files->type == Json::Array) {
		for (const Json &f : files->arr) {
			PackFile pf;
			if (f.type != Json::Object)
				return fail("its manifest lists a file it does not describe");
			pf.name = f.string_or("name");
			pf.sha256 = f.string_or("sha256");
			const Json *name = f.get("name");
			if (!name || name->type != Json::String || !valid_file_name(pf.name) || pf.name == MANIFEST ||
			    pf.name == CHECKSUMS || seen.count(pf.name) || !json_uint(f.get("bytes"), pf.bytes) ||
			    pf.bytes > MAX_FILE || !valid_sha256(pf.sha256))
				return fail("its manifest lists a file it does not describe");
			seen.insert(pf.name);
			p.files.push_back(pf);
		}
	}
	for (const char *need : ASR_FILES)
		if (!seen.count(need))
			return fail(std::string("its manifest has no ") + need);
	const Json *sources = m.get("sources");
	if (sources && sources->type == Json::Array) {
		for (const Json &s : sources->arr) {
			if (s.type != Json::Object)
				continue;
			Source src{text_of(s.get("use"), 60), text_of(s.get("name"), 200),
				   text_of(s.get("licence"), 80)};
			bool dup = std::any_of(p.sources.begin(), p.sources.end(), [&](const Source &o) {
				return o.use == src.use && o.name == src.name && o.licence == src.licence;
			});
			if (!src.name.empty() && !dup)
				p.sources.push_back(src);
		}
	}
	p.writes = text_of(m.get("writes"), 200);
	p.licence = text_of(m.get("licence"), 80);
	const Json *d = m.get("decoding");
	if (d && d->type == Json::Object) { // a hint for the beam search; the pack works without it
		std::string hw = d->string_or("hotwords");
		if (seen.count(hw)) {
			p.hotwords = hw;
			const Json *score = d->get("hotwords_score");
			if (score && score->type == Json::Number && score->num > 0 && score->num <= 10)
				p.hotwords_score = score->num;
		}
	}
	out = p;
	return true;
}

std::optional<Pack> read_pack(const std::string &folder)
{
	fs::path dir = upath(folder);
	std::string data;
	if (!read_file(ustr(dir / MANIFEST), data, MAX_MANIFEST))
		return std::nullopt;
	Pack p;
	if (!parse_manifest(data, ustr(dir.filename()), p, nullptr))
		return std::nullopt;
	p.folder = folder;
	for (auto &f : p.files) {
		std::error_code ec;
		fs::path path = dir / upath(f.name);
		if (fs::is_symlink(fs::symlink_status(path, ec)) || !fs::is_regular_file(path, ec) ||
		    fs::file_size(path, ec) != f.bytes || ec)
			return std::nullopt;
	}
	return p;
}

std::map<std::string, Pack> installed_packs(const std::string &models_dir)
{
	std::map<std::string, Pack> newest;
	std::error_code ec;
	std::vector<std::string> folders;
	for (auto it = fs::directory_iterator(upath(models_dir), ec); !ec && it != fs::directory_iterator();
	     it.increment(ec)) {
		std::string name = ustr(it->path().filename());
		if (valid_pack_id(name) && it->is_directory(ec))
			folders.push_back(ustr(it->path()));
	}
	std::sort(folders.begin(), folders.end());
	for (auto &f : folders) {
		auto pack = read_pack(f);
		if (!pack || pack->language == "en")
			continue;
		auto it = newest.find(pack->language);
		if (it == newest.end() || pack->version > it->second.version)
			newest[pack->language] = *pack;
	}
	return newest;
}

} // namespace nc
