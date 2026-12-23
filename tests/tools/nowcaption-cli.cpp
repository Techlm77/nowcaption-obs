// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the plugin's engine from the command line, for tests.
//
//   nowcaption-cli run SET_DIR OUT.json (--models DIR | --pack FOLDER) [--words WORDS.json]
//       The clips of SET_DIR (items.json and 16 kHz WAV files, see tests/reference.py) as one continuous
//       recording, fed in 40 ms blocks exactly as tests/reference.py feeds the desktop app's engine; writes
//       the same JSON (every passage shown, every line, the raw text, the clips).
//   nowcaption-cli replay RECORDING.json
//       Replays tests/replay_record.py's recording of the desktop app's Captioner through the port (with the
//       word fixes it was recorded with).
//   nowcaption-cli wav FILE.wav (--models DIR | --pack FOLDER) [--words WORDS.json]
//       Captions one WAV file (16 kHz mono 16-bit), printing each finished line.
// WORDS.json: word fixes in the desktop app's words.json form, {"fixes": [{"heard": ..., "write": ...}]}.
//   nowcaption-cli install LANGUAGE MODELS_DIR [--base URL] [--catalogue FILE] [--allow-http]
//       Downloads and installs a language (en, or a pack from the catalogue) as the plugin does.
//   nowcaption-cli catalogue [BASE_URL]
//       Fetches the live list of languages, as Check for new languages does.
//   nowcaption-cli packs MODELS_DIR
//       Lists the installed languages.
#include "engine/captioner.h"
#include "engine/words.h"
#include "packs/catalogue.h"
#include "packs/download.h"
#include "packs/install.h"
#include "packs/manifest.h"
#include "packs/models.h"
#include "util/files.h"
#include "util/json.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace nc;

static bool read_wav(const std::string &path, std::vector<int16_t> &out)
{
	std::string data;
	if (!read_file(path, data, 2000000000))
		return false;
	if (data.size() < 12 || data.compare(0, 4, "RIFF") != 0 || data.compare(8, 4, "WAVE") != 0)
		return false;
	size_t i = 12;
	int channels = 0, rate = 0, bits = 0, format = 0;
	while (i + 8 <= data.size()) {
		std::string id = data.substr(i, 4);
		uint32_t len;
		memcpy(&len, data.data() + i + 4, 4);
		size_t body = i + 8;
		if (body + len > data.size())
			len = (uint32_t)(data.size() - body);
		if (id == "fmt " && len >= 16) {
			uint16_t f, c, b;
			uint32_t r;
			memcpy(&f, data.data() + body, 2);
			memcpy(&c, data.data() + body + 2, 2);
			memcpy(&r, data.data() + body + 4, 4);
			memcpy(&b, data.data() + body + 14, 2);
			format = f;
			channels = c;
			rate = (int)r;
			bits = b;
		} else if (id == "data") {
			if (!(format == 1 && channels == 1 && rate == 16000 && bits == 16))
				return false;
			out.resize(len / 2);
			memcpy(out.data(), data.data() + body, out.size() * 2);
			return true;
		}
		i = body + len + (len & 1);
	}
	return false;
}

struct Models {
	std::unique_ptr<Recognizer> rec;
	std::unique_ptr<Punctuation> punct;
	bool cased = false;
	std::string language;
};

// The desktop app's load_words(): {"fixes": [{"heard", "write"}]}, entries without a write left out.
static std::vector<WordFixes::Fix> words_of(const Json *fixes)
{
	std::vector<WordFixes::Fix> out;
	for (size_t i = 0; fixes && fixes->type == Json::Array && i < fixes->arr.size(); i++) {
		const Json &f = fixes->arr[i];
		if (f.type == Json::Object && has_words(from_utf8(f.string_or("write"))))
			out.emplace_back(f.string_or("heard"), f.string_or("write"));
	}
	return out;
}

static bool load_words(int argc, char **argv, int from, WordFixes &out)
{
	for (int i = from; i + 1 < argc; i++)
		if (!strcmp(argv[i], "--words")) {
			std::string data, err;
			Json j;
			if (!read_file(argv[i + 1], data, 10000000) || !parse_json(data, j, &err)) {
				fprintf(stderr, "cannot read the word fixes %s: %s\n", argv[i + 1], err.c_str());
				return false;
			}
			out = WordFixes(words_of(j.get("fixes")));
		}
	return true;
}

static bool load_models(int argc, char **argv, int from, Models &m)
{
	std::string models, pack;
	for (int i = from; i + 1 < argc; i++) {
		if (!strcmp(argv[i], "--models"))
			models = argv[i + 1];
		if (!strcmp(argv[i], "--pack"))
			pack = argv[i + 1];
	}
	std::string err;
	if (!pack.empty()) {
		auto p = read_pack(pack);
		if (!p) {
			fprintf(stderr, "not a complete language pack: %s\n", pack.c_str());
			return false;
		}
		m.rec = load_recognizer(pack_model(*p), &err);
		m.cased = p->cased();
		m.language = p->language;
	} else if (!models.empty()) {
		m.rec = load_recognizer(english_model(models), &err);
		if (m.rec)
			m.punct = load_punctuation(english_punct_model(models), english_punct_vocab(models), &err);
		m.language = "en";
	} else {
		fprintf(stderr, "give --models DIR (English) or --pack FOLDER\n");
		return false;
	}
	if (!m.rec || (m.language == "en" && !m.punct)) {
		fprintf(stderr, "%s\n", err.c_str());
		return false;
	}
	return true;
}

static int run(int argc, char **argv)
{
	if (argc < 4)
		return 2;
	std::string set_dir = argv[2], out_path = argv[3];
	Models m;
	WordFixes words;
	if (!load_models(argc, argv, 4, m) || !load_words(argc, argv, 4, words))
		return 1;
	std::string data, err;
	Json meta;
	if (!read_file(ustr(upath(set_dir) / "items.json"), data, 100000000) || !parse_json(data, meta, &err)) {
		fprintf(stderr, "cannot read items.json: %s\n", err.c_str());
		return 1;
	}
	const int RATE = 16000;
	const Json *lead = meta.get("lead"), *items = meta.get("items");
	size_t lead_n = lead && lead->type == Json::Number ? (size_t)lead->num : 0;
	std::vector<int16_t> audio(lead_n, 0);
	std::string clips = "[";
	for (size_t k = 0; items && k < items->arr.size(); k++) {
		const Json &it = items->arr[k];
		std::vector<int16_t> x;
		std::string file = ustr(upath(set_dir) / upath(it.string_or("file")));
		if (!read_wav(file, x)) {
			fprintf(stderr, "cannot read %s (16 kHz mono 16-bit WAV)\n", file.c_str());
			return 1;
		}
		const Json *id = it.get("id"), *gap = it.get("gap");
		char start[64];
		snprintf(start, sizeof(start), "%.17g", (double)audio.size() / RATE);
		std::string id_json = !id                        ? "null"
				      : id->type == Json::String ? json_quote(id->str)
								 : std::to_string((long long)id->num);
		clips += std::string(k ? ",\n" : "\n") + "{\"id\": " + id_json +
			 ", \"ref\": " + json_quote(it.string_or("ref")) + ", \"start\": " + start + "}";
		audio.insert(audio.end(), x.begin(), x.end());
		double g = gap && gap->type == Json::Number ? gap->num : 0.0;
		audio.insert(audio.end(), (size_t)std::llround(g * RATE), 0); // int(round(gap * RATE))
	}
	clips += "]";

	double clock = 0.0;
	std::vector<std::string> passages;
	std::vector<std::pair<double, std::string>> lines;
	Captioner cap(
		m.rec.get(), m.punct.get(), m.cased, [&](const u32 &p) { passages.push_back(to_utf8(p)); },
		[&](double ts, const u32 &text) { lines.emplace_back(ts, to_utf8(text)); }, [&] { return clock; }, true,
		tight(m.language));
	cap.set_fixes(words);
	std::clock_t c0 = std::clock();
	size_t fed = 0;
	const size_t BLOCK = 640;
	for (size_t i = 0; i < audio.size(); i += BLOCK) {
		size_t n = std::min(BLOCK, audio.size() - i);
		clock = (double)fed / RATE;
		cap.feed(audio.data() + i, n);
		fed += n;
	}
	clock = (double)fed / RATE;
	cap.finish();
	double cpu = (double)(std::clock() - c0) / CLOCKS_PER_SEC;

	std::string out = "{\"engine\": " + json_quote("NowCaption for OBS (C++), sherpa-onnx " + sherpa_version()) +
			  ",\n\"language\": " + json_quote(m.language) +
			  ",\n\"cased\": " + (m.cased ? "true" : "false") +
			  ",\n\"audio_s\": " + std::to_string((double)audio.size() / RATE) +
			  ",\n\"cpu_s\": " + std::to_string(cpu) + ",\n\"unstuck\": " + std::to_string(cap.unstuck()) +
			  ",\n\"passages\": [";
	for (size_t i = 0; i < passages.size(); i++)
		out += (i ? ",\n" : "\n") + json_quote(passages[i]);
	out += "],\n\"lines\": [";
	for (size_t i = 0; i < lines.size(); i++) {
		char ts[64];
		snprintf(ts, sizeof(ts), "%.4f", lines[i].first);
		out += std::string(i ? ",\n" : "\n") + "[" + ts + ", " + json_quote(lines[i].second) + "]";
	}
	out += "],\n\"raw\": " + json_quote(to_utf8(cap.raw_text())) + ",\n\"clips\": " + clips + "}\n";
	if (!write_file_replace(out_path, out)) {
		fprintf(stderr, "cannot write %s\n", out_path.c_str());
		return 1;
	}
	printf("%s: %zu clips, %.0f s of audio, %zu lines, %zu updates, CPU %.1f s\n", m.language.c_str(),
	       items ? items->arr.size() : 0, (double)audio.size() / RATE, lines.size(), passages.size(), cpu);
	return 0;
}

// The desktop app's Captioner, recorded by tests/replay_record.py: the same audio, and a recogniser and
// punctuation model that answer from the recording. Every call must be the call the app made.
struct ReplayLog {
	const Json *log = nullptr;
	size_t pos = 0;
	const Json &next(const char *kind, long id)
	{
		if (pos >= log->arr.size())
			throw std::runtime_error(std::string("the app made no more calls, the port made ") + kind);
		const Json &c = log->arr[pos];
		if (c.arr.empty() || c.arr[0].str != kind || (id >= 0 && (long)c.arr[1].num != id))
			throw std::runtime_error("call " + std::to_string(pos) + ": the app made " + c.arr[0].str +
						 " (stream " +
						 std::to_string((long)(c.arr.size() > 1 ? c.arr[1].num : -1)) +
						 "), the port made " + kind + " (stream " + std::to_string(id) + ")");
		pos++;
		return c;
	}
};

struct ReplayStream : Stream {
	long id;
	explicit ReplayStream(long i) : id(i) {}
};

class ReplayRecognizer : public Recognizer {
public:
	ReplayRecognizer(ReplayLog &log, bool rewrites) : log_(log), rewrites_(rewrites) {}
	std::unique_ptr<Stream> create_stream() override
	{
		log_.next("create", made_);
		return std::make_unique<ReplayStream>(made_++);
	}
	void accept(Stream &s, const float *samples, size_t n) override
	{
		const Json &c = log_.next("accept", id(s));
		long long fp = 0;
		for (size_t i = 0; i < n; i++)
			fp += (long long)std::llround((double)samples[i] * 32768.0) * (long long)(i % 65521 + 1);
		if ((size_t)c.arr[2].num != n || (long long)c.arr[3].num != fp)
			throw std::runtime_error("call " + std::to_string(log_.pos - 1) + ": accepted other audio (" +
						 std::to_string(n) + " samples, the app " +
						 std::to_string((long long)c.arr[2].num) + ")");
	}
	bool is_ready(Stream &s) override { return log_.next("ready", id(s)).arr[2].b; }
	void decode(Stream &s) override { log_.next("decode", id(s)); }
	u32 result(Stream &s) override { return from_utf8(log_.next("result", id(s)).arr[2].str); }
	void reset(Stream &s) override { log_.next("reset", id(s)); }
	bool rewrites() const override { return rewrites_; }

private:
	static long id(Stream &s) { return static_cast<ReplayStream &>(s).id; }
	ReplayLog &log_;
	bool rewrites_;
	long made_ = 0;
};

class ReplayPunctuation : public Punctuation {
public:
	explicit ReplayPunctuation(ReplayLog &log) : log_(log) {}
	bool add(const std::string &text, std::string &out) override
	{
		const Json &c = log_.next("punct", -1);
		if (c.arr[1].str != text)
			throw std::runtime_error("call " + std::to_string(log_.pos - 1) +
						 ": punctuated other text:\n  app : " + c.arr[1].str +
						 "\n  port: " + text);
		out = c.arr[2].str;
		return true;
	}

private:
	ReplayLog &log_;
};

static int replay(int argc, char **argv)
{
	if (argc < 3)
		return 2;
	std::string path = argv[2], data, err;
	Json rec;
	if (!read_file(path, data, 2000000000) || !parse_json(data, rec, &err)) {
		fprintf(stderr, "cannot read %s: %s\n", path.c_str(), err.c_str());
		return 1;
	}
	std::string pcm_path = path.substr(0, path.rfind('.')) + ".pcm", pcm;
	if (!read_file(pcm_path, pcm, 2000000000)) {
		fprintf(stderr, "cannot read %s\n", pcm_path.c_str());
		return 1;
	}
	std::vector<int16_t> audio(pcm.size() / 2);
	memcpy(audio.data(), pcm.data(), audio.size() * 2);
	ReplayLog log;
	log.log = rec.get("log");
	ReplayRecognizer r(log, rec.get("rewrites")->b);
	ReplayPunctuation p(log);
	bool cased = rec.get("cased")->b;
	double clock = 0.0;
	std::vector<std::string> passages;
	std::vector<size_t> passage_at; // the call each update came after
	std::vector<std::pair<double, std::string>> lines;
	std::string failed;
	try {
		Captioner cap(
			&r, rec.get("punctuation")->b ? &p : nullptr, cased,
			[&](const u32 &t) {
				passages.push_back(to_utf8(t));
				passage_at.push_back(log.pos);
			},
			[&](double ts, const u32 &t) { lines.emplace_back(ts, to_utf8(t)); }, [&] { return clock; },
			false, rec.get("tight") ? rec.get("tight")->b : tight(rec.string_or("language")));
		std::vector<WordFixes::Fix> words;
		const Json *w = rec.get("words");
		for (size_t i = 0; w && w->type == Json::Array && i < w->arr.size(); i++)
			if (w->arr[i].type == Json::Array && w->arr[i].arr.size() == 2)
				words.emplace_back(w->arr[i].arr[0].str, w->arr[i].arr[1].str);
		cap.set_fixes(WordFixes(words));
		size_t fed = 0;
		for (size_t i = 0; i < audio.size(); i += 640) {
			size_t n = std::min<size_t>(640, audio.size() - i);
			clock = (double)fed / 16000;
			cap.feed(audio.data() + i, n);
			fed += n;
		}
		clock = (double)fed / 16000;
		cap.finish();
		if (cap.unstuck() != (int)rec.get("unstuck")->num)
			failed = "a fresh stream took over " + std::to_string(cap.unstuck()) + " times, in the app " +
				 std::to_string((int)rec.get("unstuck")->num);
	} catch (const std::exception &e) {
		failed = e.what();
	}
	if (failed.empty() && log.pos != log.log->arr.size())
		failed = "the port made " + std::to_string(log.pos) + " of the app's " +
			 std::to_string(log.log->arr.size()) + " calls";
	const Json *want_p = rec.get("passages"), *want_l = rec.get("lines");
	size_t same_p = 0, same_l = 0;
	for (size_t i = 0; i < passages.size() && i < want_p->arr.size(); i++)
		same_p += passages[i] == want_p->arr[i].str;
	for (size_t i = 0; i < lines.size() && i < want_l->arr.size(); i++)
		same_l += lines[i].second == want_l->arr[i].arr[1].str &&
			  std::fabs(lines[i].first - want_l->arr[i].arr[0].num) < 1e-5;
	bool ok = failed.empty() && same_p == want_p->arr.size() && passages.size() == want_p->arr.size() &&
		  same_l == want_l->arr.size() && lines.size() == want_l->arr.size();
	printf("%s %s: %zu calls replayed of %zu; updates identical %zu/%zu (port %zu); lines identical %zu/%zu (port %zu)%s%s\n",
	       ok ? "PASS" : "FAIL", rec.string_or("language").c_str(), log.pos, log.log->arr.size(), same_p,
	       want_p->arr.size(), passages.size(), same_l, want_l->arr.size(), lines.size(),
	       failed.empty() ? "" : "\n  ", failed.c_str());
	if (!ok)
		for (size_t i = 0; i < passages.size() && i < want_p->arr.size(); i++)
			if (passages[i] != want_p->arr[i].str) {
				printf("  first different update %zu:\n    app : %s\n    port: %s\n", i,
				       want_p->arr[i].str.c_str(), passages[i].c_str());
				size_t at = passage_at[i];
				for (size_t k = at > 40 ? at - 40 : 0; k < at; k++) {
					const Json &c = log.log->arr[k];
					if (c.arr[0].str == "result" || c.arr[0].str == "create" ||
					    c.arr[0].str == "reset")
						printf("    call %zu: %s %s\n", k, c.arr[0].str.c_str(),
						       c.arr.size() > 2
							       ? c.arr[2].str
									 .substr(c.arr[2].str.size() > 120
											 ? c.arr[2].str.size() - 120
											 : 0)
									 .c_str()
							       : "");
				}
				break;
			}
	return ok ? 0 : 1;
}

static int wav(int argc, char **argv)
{
	if (argc < 3)
		return 2;
	Models m;
	WordFixes words;
	if (!load_models(argc, argv, 3, m) || !load_words(argc, argv, 3, words))
		return 1;
	std::vector<int16_t> audio;
	if (!read_wav(argv[2], audio)) {
		fprintf(stderr, "cannot read %s (16 kHz mono 16-bit WAV)\n", argv[2]);
		return 1;
	}
	double clock = 0.0;
	Captioner cap(
		m.rec.get(), m.punct.get(), m.cased, nullptr,
		[&](double ts, const u32 &text) { printf("[%7.2f] %s\n", ts, to_utf8(text).c_str()); },
		[&] { return clock; }, false, tight(m.language));
	cap.set_fixes(words);
	for (size_t i = 0; i < audio.size(); i += 640) {
		clock = (double)i / 16000;
		cap.feed(audio.data() + i, std::min<size_t>(640, audio.size() - i));
	}
	std::vector<int16_t> tail(16000 * 2, 0);
	for (size_t i = 0; i < tail.size(); i += 640)
		cap.feed(tail.data() + i, 640);
	cap.finish();
	return 0;
}

static int install(int argc, char **argv)
{
	if (argc < 4)
		return 2;
	std::string language = argv[2], models = argv[3], base, catalogue_file;
	InstallCallbacks cb;
	for (int i = 4; i < argc; i++) {
		if (!strcmp(argv[i], "--base") && i + 1 < argc)
			base = argv[++i];
		else if (!strcmp(argv[i], "--catalogue") && i + 1 < argc)
			catalogue_file = argv[++i];
		else if (!strcmp(argv[i], "--allow-http"))
			cb.allow_http = true;
	}
	cb.user_agent = "NowCaption-OBS-test";
	int last = -1;
	cb.progress = [&](const char *stage, double f) {
		int pct = (int)(f * 100);
		if (pct / 10 != last / 10 || pct == 100) {
			printf("%s %d%%\n", stage, pct);
			fflush(stdout);
			last = pct;
		}
	};
	http_global_init();
	std::string err;
	bool ok;
	if (language == "en") {
		ok = install_english(models, base.empty() ? ENGLISH_BASE_URL : base, cb, &err);
	} else {
		std::string data;
		if (!catalogue_file.empty()) {
			ok = read_file(catalogue_file, data, 1 << 20);
		} else {
			ok = fetch_catalogue(base.empty() ? PACKS_BASE_URL : base, data, cb, &err);
		}
		Catalogue c;
		if (ok && !parse_catalogue(data, c, &err))
			ok = false;
		if (ok && !c.offers.count(language)) {
			ok = false;
			err = "no such language in the catalogue";
		}
		if (ok)
			ok = install_pack(c.offers[language], models, base.empty() ? PACKS_BASE_URL : base, cb, &err);
	}
	http_global_cleanup();
	if (!ok) {
		printf("FAILED: %s\n", err.c_str());
		return 1;
	}
	printf("installed %s\n", language.c_str());
	return 0;
}

// The live catalogue, as Check for new languages fetches it.
static int catalogue(int argc, char **argv)
{
	InstallCallbacks cb;
	cb.user_agent = "NowCaption-OBS-test";
	http_global_init();
	std::string data, err;
	Catalogue c;
	bool ok = fetch_catalogue(argc > 2 ? argv[2] : PACKS_BASE_URL, data, cb, &err) &&
		  parse_catalogue(data, c, &err);
	http_global_cleanup();
	if (!ok) {
		printf("FAILED: %s\n", err.c_str());
		return 1;
	}
	printf("catalogue of %s: %zu languages\n", c.updated.c_str(), c.offers.size());
	for (auto &kv : c.offers)
		printf("  %s %s (%s)\n", kv.second.id.c_str(), language_title(kv.second.name, kv.second.native).c_str(),
		       megabytes(kv.second.bytes).c_str());
	return 0;
}

static int packs(int argc, char **argv)
{
	if (argc < 3)
		return 2;
	printf("en: %s\n", english_installed(argv[2]) ? "installed" : "not installed");
	for (auto &kv : installed_packs(argv[2]))
		printf("%s: %s v%d (%s)%s\n", kv.first.c_str(), kv.second.name.c_str(), kv.second.version,
		       kv.second.folder.c_str(), kv.second.cased() ? " cased" : "");
	return 0;
}

int main(int argc, char **argv)
{
	if (argc >= 2) {
		std::string cmd = argv[1];
		int rc = 2;
		if (cmd == "run")
			rc = run(argc, argv);
		else if (cmd == "replay")
			rc = replay(argc, argv);
		else if (cmd == "wav")
			rc = wav(argc, argv);
		else if (cmd == "install")
			rc = install(argc, argv);
		else if (cmd == "catalogue")
			rc = catalogue(argc, argv);
		else if (cmd == "packs")
			rc = packs(argc, argv);
		if (rc != 2)
			return rc;
	}
	fprintf(stderr, "usage: see the top of tests/nowcaption-cli.cpp\n");
	return 2;
}
