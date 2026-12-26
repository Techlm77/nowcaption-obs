// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: downloading, checking and installing the languages (see install.h).
#include "packs/install.h"

#include "packs/download.h"
#include "packs/manifest.h"
#include "packs/models.h"
#include "packs/sha256.h"
#include "packs/tar.h"
#include "util/files.h"

#include <cmath>
#include <random>
#include <set>
#include <system_error>

namespace nc {

const char *PACKS_BASE_URL = "https://github.com/Techlm77/NowCaption/releases/download/language-packs/";
const char *CATALOGUE_FILE = "languages-5.json";

static const uint64_t SPARE = 20000000; // bytes still free once a pack is installed
static const size_t MAX_CATALOGUE = 256 * 1024;
static const size_t MAX_MANIFEST = 256 * 1024;

std::string megabytes(uint64_t n)
{
	long mb = std::lround((double)n / 1e6);
	return std::to_string(mb < 1 ? 1 : mb) + " MB";
}

static std::string random_suffix()
{
	std::random_device rd;
	static const char hex[] = "0123456789abcdef";
	std::string s;
	for (int i = 0; i < 8; i++)
		s.push_back(hex[rd() & 15]);
	return s;
}

static bool fail(std::string *error, const std::string &why)
{
	if (error)
		*error = why;
	return false;
}

// A temporary folder, removed with whatever is still in it.
struct TempDir {
	fs::path path;
	~TempDir()
	{
		std::error_code ec;
		fs::remove_all(path, ec);
	}
};

static DownloadOptions download_options(const InstallCallbacks &cb, uint64_t offset, uint64_t total)
{
	DownloadOptions o;
	o.user_agent = cb.user_agent;
	o.allow_http = cb.allow_http;
	o.cancelled = cb.cancelled;
	if (cb.progress && total)
		o.progress = [cb, offset, total](uint64_t done) {
			cb.progress("download", (double)(offset + done) / (double)total);
		};
	return o;
}

// The reason a download failed, in plain words.
static std::string download_error(const DownloadResult &r, const std::string &what)
{
	switch (r.error) {
	case DownloadError::NotHttps:
		return "Could not download " + what + ": the address is not https.";
	case DownloadError::TooLarge:
		return "The " + what + " download is larger than expected.";
	case DownloadError::WriteFailed:
		return "Could not save the " + what + " download. Is the disk full?";
	case DownloadError::Cancelled:
		return "Cancelled.";
	default:
		return "Could not download " + what + ": " + r.why + ".";
	}
}

// Fetch url into path, which must then be exactly bytes long with this SHA-256.
static bool fetch_file(const std::string &url, const std::string &path, uint64_t bytes, const std::string &sha256,
		       const DownloadOptions &options, const std::string &what, std::string *error)
{
	FILE *f = open_file(path, "wb");
	if (!f)
		return fail(error, "Could not save the " + what + " download.");
	DownloadResult r = http_download(url, f, nullptr, bytes, options);
	bool closed = fclose(f) == 0;
	if (r.error != DownloadError::None)
		return fail(error, download_error(r, what));
	if (!closed)
		return fail(error, "Could not save the " + what + " download. Is the disk full?");
	if (r.bytes != bytes)
		return fail(error, "The " + what + " download stopped before the end. Try again.");
	if (r.sha256 != sha256)
		return fail(error, "The " + what + " download was damaged on the way. Try again.");
	return true;
}

bool fetch_catalogue(const std::string &base, std::string &data, const InstallCallbacks &cb, std::string *error)
{
	DownloadResult r =
		http_download(base + CATALOGUE_FILE, nullptr, &data, MAX_CATALOGUE, download_options(cb, 0, 0));
	if (r.error != DownloadError::None)
		return fail(error, download_error(r, "the list of languages"));
	return true;
}

static bool has_space(const std::string &dir, uint64_t need, const std::string &name, std::string *error)
{
	std::error_code ec;
	fs::space_info s = fs::space(upath(dir), ec);
	if (!ec && s.available < need)
		return fail(error, "Not enough free space: " + name + " needs " + megabytes(need) + ", and " +
					   megabytes(s.available) + " is free.");
	return true;
}

void clean_leftovers(const std::string &models_dir)
{
	std::error_code ec;
	std::vector<fs::path> gone;
	for (auto it = fs::directory_iterator(upath(models_dir), ec); !ec && it != fs::directory_iterator();
	     it.increment(ec)) {
		std::string n = ustr(it->path().filename());
		bool part = n.rfind(".nowcaption-", 0) == 0 && n.size() > 5 && n.compare(n.size() - 5, 5, ".part") == 0;
		if (n.rfind(".install-", 0) == 0 || n.rfind(".old-", 0) == 0 || n.rfind(".remove-", 0) == 0 || part)
			gone.push_back(it->path());
	}
	for (auto &p : gone)
		fs::remove_all(p, ec);
}

// Put a checked folder in final's place in one step; a folder already there (the same version again, to
// repair it) is moved aside first and deleted after.
static bool move_into_place(const fs::path &from, const fs::path &final_dir, const std::string &name,
			    std::string *error)
{
	std::error_code ec;
	fs::path aside;
	if (fs::exists(fs::symlink_status(final_dir, ec))) {
		aside = final_dir.parent_path() / (".old-" + ustr(final_dir.filename()) + "-" + random_suffix());
		fs::rename(final_dir, aside, ec);
		if (ec)
			return fail(error, "Could not install " + name + ": " + ec.message() + ".");
	}
	fs::rename(from, final_dir, ec);
	if (ec) {
		std::error_code back;
		if (!aside.empty())
			fs::rename(aside, final_dir, back);
		return fail(error, "Could not install " + name + ": " + ec.message() + ".");
	}
	if (!aside.empty())
		fs::remove_all(aside, ec);
	return true;
}

bool install_pack(const Offer &offer, const std::string &models_dir, const std::string &base,
		  const InstallCallbacks &cb, std::string *error)
{
	std::error_code ec;
	fs::create_directories(upath(models_dir), ec);
	if (ec)
		return fail(error, "Could not make the folder for languages: " + ec.message() + ".");
	clean_leftovers(models_dir);
	if (!has_space(models_dir, offer.bytes + offer.unpacked_bytes + SPARE, offer.name, error))
		return false;
	std::string part = ustr(upath(models_dir) / ("." + offer.file + ".part"));
	if (cb.progress)
		cb.progress("download", 0.0);
	bool ok = fetch_file(base + offer.file, part, offer.bytes, offer.sha256, download_options(cb, 0, offer.bytes),
			     offer.name, error) &&
		  unpack_pack(offer, part, models_dir, cb, error);
	fs::remove(upath(part), ec);
	return ok;
}

static std::string tar_error(const TarResult &r, const std::string &name)
{
	switch (r.error) {
	case TarError::Unexpected:
		return "The archive holds something a language pack never has (" + r.detail + ").";
	case TarError::TooLarge:
		return "The " + name + " archive is larger than the list of languages says.";
	case TarError::WriteFailed:
		return "Could not install " + name + ". Is the disk full?";
	case TarError::Cancelled:
		return "Cancelled.";
	default:
		return "The " + name + " archive is damaged. Try again.";
	}
}

// Every file the manifest lists is there at its size and SHA-256, and nothing else is.
static bool check_files(const Pack &manifest, const TarResult &unpacked, const fs::path &dir, const Offer &offer,
			const InstallCallbacks &cb, std::string *error)
{
	std::set<std::string> listed;
	uint64_t to_check = 0, checked = 0;
	for (auto &pf : manifest.files) {
		listed.insert(pf.name);
		to_check += pf.bytes;
		auto it = unpacked.files.find(pf.name);
		if (it == unpacked.files.end())
			return fail(error,
				    "The " + offer.name + " archive does not match its manifest (" + pf.name + ").");
		if (it->second != pf.bytes)
			return fail(error, "The " + offer.name + " archive does not match its manifest.");
	}
	for (auto &kv : unpacked.files)
		if (!listed.count(kv.first) && kv.first != "manifest.json" && kv.first != "SHA256SUMS")
			return fail(error,
				    "The " + offer.name + " archive does not match its manifest (" + kv.first + ").");
	for (auto &pf : manifest.files) {
		std::string digest = sha256_file(ustr(dir / upath(pf.name)), cb.cancelled, [&](uint64_t n) {
			checked += n;
			if (cb.progress)
				cb.progress("install", 0.5 + std::min(1.0, (double)checked / (double)std::max<uint64_t>(
												     1, to_check)) /
								       2);
		});
		if (cb.cancelled && cb.cancelled())
			return fail(error, "Cancelled.");
		if (digest != pf.sha256)
			return fail(error, "The " + offer.name + " archive is damaged (" + pf.name + "). Try again.");
	}
	return true;
}

bool unpack_pack(const Offer &offer, const std::string &archive, const std::string &models_dir,
		 const InstallCallbacks &cb, std::string *error)
{
	std::error_code ec;
	TempDir tmp{upath(models_dir) / (".install-" + random_suffix())};
	fs::path dir = tmp.path / upath(offer.id);
	fs::create_directories(dir, ec);
	if (ec)
		return fail(error, "Could not install " + offer.name + ": " + ec.message() + ".");
	TarResult unpacked =
		unpack_tar(archive, offer.id, ustr(tmp.path), offer.unpacked_bytes, cb.cancelled, [&](uint64_t done) {
			if (cb.progress)
				cb.progress("install", (double)done / (double)offer.unpacked_bytes / 2);
		});
	if (unpacked.error != TarError::None)
		return fail(error, tar_error(unpacked, offer.name));
	std::string data, why;
	if (!unpacked.files.count("manifest.json") || unpacked.files["manifest.json"] > MAX_MANIFEST ||
	    !read_file(ustr(dir / "manifest.json"), data, MAX_MANIFEST))
		return fail(error, "The " + offer.name + " archive has no manifest.");
	Pack manifest;
	if (!parse_manifest(data, offer.id, manifest, &why))
		return fail(error, "The " + offer.name + " archive is not a language pack: " + why + ".");
	if (!check_files(manifest, unpacked, dir, offer, cb, error))
		return false;
	if (cb.progress)
		cb.progress("install", 1.0);
	fs::path final_dir = upath(models_dir) / upath(offer.id);
	if (!move_into_place(dir, final_dir, offer.name, error))
		return false;
	if (!read_pack(ustr(final_dir)))
		return fail(error, offer.name + " was installed but cannot be read.");
	return true;
}

bool install_english(const std::string &models_dir, const std::string &base, const InstallCallbacks &cb,
		     std::string *error)
{
	std::error_code ec;
	fs::create_directories(upath(models_dir), ec);
	if (ec)
		return fail(error, "Could not make the folder for languages: " + ec.message() + ".");
	clean_leftovers(models_dir);
	uint64_t total = english_bytes(), offset = 0;
	if (!has_space(models_dir, total + SPARE, "English", error))
		return false;
	TempDir tmp{upath(models_dir) / (".install-" + random_suffix())};
	std::set<std::string> folders;
	if (cb.progress)
		cb.progress("download", 0.0);
	for (auto &file : english_files()) {
		fs::path dest = tmp.path / upath(file.path);
		folders.insert(file.path.substr(0, file.path.find('/')));
		fs::create_directories(dest.parent_path(), ec);
		if (!fetch_file(base + file.path, ustr(dest), file.bytes, file.sha256,
				download_options(cb, offset, total), "English", error))
			return false;
		offset += file.bytes;
	}
	for (auto &folder : folders)
		if (!move_into_place(tmp.path / upath(folder), upath(models_dir) / upath(folder), "English", error))
			return false;
	if (cb.progress)
		cb.progress("install", 1.0);
	return english_installed(models_dir);
}

} // namespace nc
