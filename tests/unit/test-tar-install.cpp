// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of packs/tar and packs/install: a language pack's archive is installed only if it is exactly what a
// pack should be, and nothing is ever written outside the models folder, whatever the archive holds.
#include "check.h"
#include "packs/install.h"
#include "packs/manifest.h"
#include "packs/sha256.h"
#include "util/files.h"

#include <zlib.h>

#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

using namespace nc;

struct Entry {
	std::string name, data;
	char type = '0';
	std::string link;
};

static void octal(char *dst, size_t n, uint64_t v)
{
	char buf[32];
	snprintf(buf, sizeof(buf), "%0*llo", (int)n - 1, (unsigned long long)v);
	memcpy(dst, buf, n - 1); // n - 1 digits and the NUL already there
}

// A ustar archive of these entries, gzip-compressed unless plain.
static void write_tar(const std::string &path, const std::vector<Entry> &entries, bool plain = false, size_t cut = 0)
{
	std::string tar;
	for (auto &e : entries) {
		char h[512] = {0};
		strncpy(h, e.name.c_str(), 99);
		octal(h + 100, 8, 0644);
		octal(h + 108, 8, 0);
		octal(h + 116, 8, 0);
		octal(h + 124, 12, e.data.size());
		octal(h + 136, 12, 0);
		memset(h + 148, ' ', 8);
		h[156] = e.type;
		strncpy(h + 157, e.link.c_str(), 99);
		memcpy(h + 257,
		       "ustar\0"
		       "00",
		       8);
		unsigned sum = 0;
		for (int i = 0; i < 512; i++)
			sum += (unsigned char)h[i];
		snprintf(h + 148, 8, "%06o", sum);
		tar.append(h, 512);
		tar += e.data;
		tar.append((512 - e.data.size() % 512) % 512, '\0');
	}
	tar.append(1024, '\0');
	if (cut)
		tar.resize(cut);
	if (plain) {
		write_file_replace(path, tar);
		return;
	}
	gzFile g = gzopen(path.c_str(), "wb");
	gzwrite(g, tar.data(), (unsigned)tar.size());
	gzclose(g);
}

static std::string sha(const std::string &s)
{
	Sha256 h;
	h.update(s.data(), s.size());
	return h.hex();
}

// A pack's files and a manifest that lists them; `lie` changes what the manifest says of one file.
static std::vector<Entry> pack(const std::string &id, const std::string &lie = "")
{
	std::map<std::string, std::string> files = {{"tokens.txt", "<blk> 0\n"},
						    {"encoder.int8.onnx", "encoder"},
						    {"decoder.int8.onnx", "decoder"},
						    {"joiner.int8.onnx", "joiner"}};
	std::string list;
	for (auto &f : files) {
		std::string digest = sha(f.second);
		size_t bytes = f.second.size();
		if (lie == "sha" && f.first == "encoder.int8.onnx")
			digest = sha("something else");
		if (lie == "size" && f.first == "encoder.int8.onnx")
			bytes += 1;
		list += std::string(list.empty() ? "" : ",") + "{\"name\": \"" + f.first +
			"\", \"bytes\": " + std::to_string(bytes) + ", \"sha256\": \"" + digest + "\"}";
	}
	std::string m = "{\"id\": \"" + id + "\", \"language\": \"" + id.substr(11, 2) +
			"\", \"version\": 1, \"language_name\": \"Test\", \"files\": [" + list + "]}";
	std::vector<Entry> out = {{id + "/", "", '5'}, {id + "/manifest.json", m}};
	for (auto &f : files)
		out.push_back({id + "/" + f.first, f.second});
	return out;
}

int main()
{
	const char *base = getenv("NOWCAPTION_TEST_TMP");
	fs::path root = upath(base ? base : "test-tmp") / "tar-install";
	std::error_code ec;
	fs::remove_all(root, ec);
	fs::create_directories(root / "models");
	std::string id = "nowcaption-xx-v1", models = ustr(root / "models");
	Offer offer;
	offer.id = id;
	offer.name = "Test";
	offer.unpacked_bytes = 100000;

	struct Case {
		const char *name;
		std::vector<Entry> entries;
		bool ok;
		bool plain = false;
		size_t cut = 0;
	};
	std::vector<Case> cases;
	cases.push_back({"good", pack(id), true});
	cases.push_back({"good-plain-tar", pack(id), true, true});
	cases.push_back({"repair-same-version", pack(id), true});
	auto with = [&](Entry e) {
		auto v = pack(id);
		v.push_back(e);
		return v;
	};
	cases.push_back({"path-traversal", with({id + "/../../evil", "x"}), false});
	cases.push_back({"absolute-path", with({"/tmp/nowcaption-evil", "x"}), false});
	cases.push_back({"other-folder", with({"evil/escaped.txt", "x"}), false});
	cases.push_back({"subfolder", with({id + "/sub/file", "x"}), false});
	cases.push_back({"symlink", with({id + "/link", "", '2', "/etc/passwd"}), false});
	cases.push_back({"hardlink", with({id + "/hard", "", '1', id + "/tokens.txt"}), false});
	cases.push_back({"device", with({id + "/dev", "", '3'}), false});
	cases.push_back({"hidden-name", with({id + "/.hidden", "x"}), false});
	cases.push_back({"unlisted-file", with({id + "/extra.bin", "x"}), false});
	cases.push_back({"duplicate-file", with({id + "/tokens.txt", "again"}), false});
	cases.push_back({"wrong-sha", pack(id, "sha"), false});
	cases.push_back({"wrong-size", pack(id, "size"), false});
	auto no_manifest = pack(id);
	no_manifest.erase(no_manifest.begin() + 1);
	cases.push_back({"no-manifest", no_manifest, false});
	auto missing = pack(id);
	missing.pop_back();
	cases.push_back({"missing-file", missing, false});
	cases.push_back({"another-pack", pack("nowcaption-yy-v1"), false});
	cases.push_back({"too-large", with({id + "/SHA256SUMS", std::string(200000, 'x')}), false});
	cases.push_back({"cut-off", pack(id), false, true, 1100});

	for (auto &c : cases) {
		std::string archive = ustr(root / (std::string(c.name) + ".tar.gz")), err;
		write_tar(archive, c.entries, c.plain, c.cut);
		InstallCallbacks cb;
		if (std::string(c.name) != "repair-same-version")
			fs::remove_all(root / "models" / id, ec);
		bool ok = unpack_pack(offer, archive, models, cb, &err);
		bool escaped = fs::exists(root / "evil") || fs::exists("/tmp/nowcaption-evil") ||
			       fs::exists(root / "escaped.txt");
		bool leftovers = false;
		for (auto &e : fs::directory_iterator(root / "models"))
			leftovers = leftovers || ustr(e.path().filename())[0] == '.';
		bool installed = read_pack(ustr(root / "models" / id)).has_value();
		bool pass = ok == c.ok && !escaped && !leftovers && installed == c.ok;
		printf("%s %-20s %s\n", pass ? "PASS" : "FAIL", c.name, ok ? "installed" : err.c_str());
		CHECK(pass);
	}
	CHECK_EQ(megabytes(118325372), "118 MB");
	clean_leftovers(models);
	return check_report("tar-install");
}
