// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: unpacking a language pack's archive safely (see tar.h).
#include "packs/tar.h"

#include "packs/names.h"
#include "util/files.h"

#include <zlib.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace nc {

namespace {

// Reads a tar stream, gzip-compressed or not, from a file.
class TarReader {
public:
	explicit TarReader(FILE *f) : f_(f) { memset(&z_, 0, sizeof(z_)); }
	~TarReader()
	{
		if (zinit_)
			inflateEnd(&z_);
	}
	bool init()
	{
		unsigned char magic[2] = {0, 0};
		size_t n = fread(magic, 1, 2, f_);
		fseek(f_, 0, SEEK_SET);
		gzip_ = n == 2 && magic[0] == 0x1f && magic[1] == 0x8b;
		if (gzip_) {
			if (inflateInit2(&z_, 15 + 32) != Z_OK)
				return false;
			zinit_ = true;
		}
		return true;
	}
	// Exactly n bytes; false at the end of the data or on damage.
	bool read(void *dst, size_t n)
	{
		unsigned char *out = (unsigned char *)dst;
		if (!gzip_)
			return fread(out, 1, n, f_) == n;
		z_.next_out = out;
		z_.avail_out = (uInt)n;
		while (z_.avail_out) {
			if (!z_.avail_in) {
				size_t got = fread(in_, 1, sizeof(in_), f_);
				if (!got)
					return false;
				z_.next_in = in_;
				z_.avail_in = (uInt)got;
			}
			int r = inflate(&z_, Z_NO_FLUSH);
			if (r == Z_STREAM_END) {
				if (z_.avail_out == 0)
					return true;
				// another gzip member may follow
				if (inflateReset(&z_) != Z_OK)
					return false;
				continue;
			}
			if (r != Z_OK && r != Z_BUF_ERROR)
				return false;
			if (r == Z_BUF_ERROR && z_.avail_in)
				return false;
		}
		return true;
	}

private:
	FILE *f_;
	z_stream z_;
	bool zinit_ = false, gzip_ = false;
	unsigned char in_[1 << 16];
};

} // namespace

static uint64_t octal(const unsigned char *p, size_t n, bool &ok)
{
	if (p[0] & 0x80) { // base-256: far larger than any pack file
		ok = false;
		return 0;
	}
	uint64_t v = 0;
	size_t i = 0;
	while (i < n && (p[i] == ' ' || p[i] == 0))
		i++;
	bool any = false;
	for (; i < n && p[i] >= '0' && p[i] <= '7'; i++) {
		v = v * 8 + (uint64_t)(p[i] - '0');
		any = true;
	}
	for (; i < n; i++)
		if (p[i] != ' ' && p[i] != 0)
			ok = false;
	if (!any && n)
		v = 0;
	return v;
}

static std::string field(const unsigned char *p, size_t n)
{
	size_t len = 0;
	while (len < n && p[len])
		len++;
	return std::string((const char *)p, len);
}

// "len key=value\n" records of a pax extended header.
static std::map<std::string, std::string> pax_records(const std::string &data)
{
	std::map<std::string, std::string> out;
	size_t i = 0;
	while (i < data.size()) {
		size_t sp = data.find(' ', i);
		if (sp == std::string::npos)
			break;
		long len = std::strtol(data.substr(i, sp - i).c_str(), nullptr, 10);
		if (len <= 0 || i + (size_t)len > data.size())
			break;
		std::string rec = data.substr(sp + 1, i + (size_t)len - sp - 1);
		if (!rec.empty() && rec.back() == '\n')
			rec.pop_back();
		size_t eq = rec.find('=');
		if (eq != std::string::npos)
			out[rec.substr(0, eq)] = rec.substr(eq + 1);
		i += (size_t)len;
	}
	return out;
}

TarResult unpack_tar(const std::string &archive, const std::string &folder, const std::string &dest_dir,
		     uint64_t max_total, const std::function<bool()> &cancelled,
		     const std::function<void(uint64_t done)> &progress)
{
	TarResult r;
	FILE *f = open_file(archive, "rb");
	if (!f) {
		r.error = TarError::Damaged;
		return r;
	}
	TarReader tar(f);
	fs::path dest = upath(dest_dir) / upath(folder);
	std::string long_name;
	std::map<std::string, std::string> pax;
	std::vector<char> buf(1 << 16);
	uint64_t total = 0;
	int zero_blocks = 0;
	auto fail = [&](TarError e, const std::string &detail = "") {
		r.error = e;
		r.detail = detail;
	};
	if (!tar.init())
		fail(TarError::Damaged);
	while (r.error == TarError::None) {
		unsigned char h[512];
		if (!tar.read(h, 512)) {
			if (!zero_blocks) // the end, without an end marker
				fail(TarError::Damaged);
			break;
		}
		bool zero = true;
		for (unsigned char c : h)
			zero = zero && c == 0;
		if (zero) {
			if (++zero_blocks == 2)
				break;
			continue;
		}
		if (zero_blocks) {
			fail(TarError::Damaged);
			break;
		}
		bool num_ok = true;
		uint64_t sum = octal(h + 148, 8, num_ok), check = 0;
		for (int i = 0; i < 512; i++)
			check += (i >= 148 && i < 156) ? (unsigned)' ' : h[i];
		uint64_t size = octal(h + 124, 12, num_ok);
		if (!num_ok || sum != check) {
			fail(TarError::Damaged);
			break;
		}
		char type = (char)h[156];
		std::string path = field(h, 100);
		if (memcmp(h + 257, "ustar", 5) == 0) {
			std::string prefix = field(h + 345, 155);
			if (!prefix.empty())
				path = prefix + "/" + path;
		}
		if (!long_name.empty())
			path = long_name;
		long_name.clear();
		if (pax.count("path"))
			path = pax["path"];
		if (pax.count("size"))
			size = std::strtoull(pax["size"].c_str(), nullptr, 10);
		pax.clear();
		uint64_t padded = (size + 511) / 512 * 512;
		if (type == 'x' || type == 'g' || type == 'L') { // about the next entry
			if (size > 65536) {
				fail(TarError::Damaged);
				break;
			}
			std::string data((size_t)padded, '\0');
			if (padded && !tar.read(&data[0], (size_t)padded)) {
				fail(TarError::Damaged);
				break;
			}
			data.resize((size_t)size);
			if (type == 'x')
				pax = pax_records(data);
			else if (type == 'L')
				long_name = field((const unsigned char *)data.data(), data.size());
			continue;
		}
		std::string trimmed = path;
		while (!trimmed.empty() && trimmed.back() == '/')
			trimmed.pop_back();
		if (type == '5' && trimmed == folder && size == 0)
			continue;
		size_t slash = path.find('/');
		std::string top = slash == std::string::npos ? path : path.substr(0, slash);
		std::string name = slash == std::string::npos ? "" : path.substr(slash + 1);
		if (!(type == '0' || type == '\0') || top != folder || !valid_file_name(name) || r.files.count(name)) {
			fail(TarError::Unexpected, path.substr(0, 80));
			break;
		}
		total += size;
		if (total > max_total) {
			fail(TarError::TooLarge);
			break;
		}
		FILE *out = open_file(ustr(dest / upath(name)), "wb");
		if (!out) {
			fail(TarError::WriteFailed);
			break;
		}
		r.files[name] = size;
		uint64_t left = padded, written = 0;
		while (left && r.error == TarError::None) {
			size_t n = (size_t)std::min<uint64_t>(left, buf.size());
			if (!tar.read(buf.data(), n)) {
				fail(TarError::Damaged);
				break;
			}
			size_t keep = (size_t)std::min<uint64_t>(n, size - written);
			if (keep && fwrite(buf.data(), 1, keep, out) != keep)
				fail(TarError::WriteFailed);
			written += keep;
			left -= n;
			if (cancelled && cancelled())
				fail(TarError::Cancelled);
			if (progress)
				progress(total - size + written);
		}
		if (fclose(out) != 0 && r.error == TarError::None)
			fail(TarError::WriteFailed);
	}
	fclose(f);
	return r;
}

} // namespace nc
