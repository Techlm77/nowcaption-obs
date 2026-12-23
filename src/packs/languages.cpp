// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the languages and their downloads (see languages.h).
#include "packs/languages.h"

#include "packs/install.h"
#include "packs/models.h"
#include "util/files.h"

#include <algorithm>
#include <chrono>

using namespace nc;

static double now_s()
{
	return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

Languages &Languages::get()
{
	static Languages instance;
	return instance;
}

void Languages::start(const std::string &models_dir, const std::string &builtin_catalogue,
		      const std::string &fetched_catalogue, const std::string &user_agent)
{
	std::lock_guard<std::mutex> lock(m_);
	models_dir_ = models_dir;
	builtin_ = builtin_catalogue;
	fetched_ = fetched_catalogue;
	user_agent_ = user_agent;
	load_catalogue();
	packs_ = installed_packs(models_dir_);
	english_ = english_installed(models_dir_);
}

void Languages::stop()
{
	cancel_ = true;
	if (thread_.joinable())
		thread_.join();
}

// The newest catalogue known without going online: the one fetched last, if it is at least as new as the
// copy that comes with the plugin.
void Languages::load_catalogue()
{
	std::string data, err;
	Catalogue copy, fetched;
	if (read_file(builtin_, data, 1 << 20))
		parse_catalogue(data, copy, &err);
	if (!fetched_.empty() && read_file(fetched_, data, 1 << 20) && parse_catalogue(data, fetched, &err) &&
	    fetched.updated >= copy.updated)
		catalogue_ = fetched;
	else
		catalogue_ = copy;
}

std::vector<LanguageChoice> Languages::choices()
{
	std::lock_guard<std::mutex> lock(m_);
	std::vector<LanguageChoice> out{{"en", "English", english_, english_bytes()}}, rest;
	for (auto &kv : catalogue_.offers) {
		const Offer &o = kv.second;
		rest.push_back({o.language, language_title(o.name, o.native), packs_.count(o.language) > 0, o.bytes});
	}
	for (auto &kv : packs_) // installed by hand, or no longer offered
		if (!catalogue_.offers.count(kv.first))
			rest.push_back({kv.first, kv.second.name, true, 0});
	std::sort(rest.begin(), rest.end(),
		  [](const LanguageChoice &a, const LanguageChoice &b) { return a.title < b.title; });
	out.insert(out.end(), rest.begin(), rest.end());
	return out;
}

std::string Languages::title(const std::string &code)
{
	if (code == "en")
		return "English";
	std::lock_guard<std::mutex> lock(m_);
	auto it = catalogue_.offers.find(code);
	if (it != catalogue_.offers.end())
		return language_title(it->second.name, it->second.native);
	auto p = packs_.find(code);
	return p != packs_.end() ? p->second.name : code;
}

uint64_t Languages::download_bytes(const std::string &code)
{
	if (code == "en")
		return english_bytes();
	auto it = catalogue_.offers.find(code);
	return it == catalogue_.offers.end() ? 0 : it->second.bytes;
}

LanguageState Languages::state(const std::string &code)
{
	std::lock_guard<std::mutex> lock(m_);
	LanguageState s;
	s.bytes = download_bytes(code);
	auto it = jobs_.find(code);
	if (it != jobs_.end() && it->second.running) {
		s.kind = it->second.stage == "install" ? LanguageState::Installing : LanguageState::Downloading;
		s.fraction = it->second.fraction;
	} else if (it != jobs_.end() && !it->second.error.empty()) {
		s.kind = LanguageState::Failed;
		s.error = it->second.error;
	} else if (code == "en" ? english_ : packs_.count(code) > 0) {
		s.kind = LanguageState::Ready;
	}
	return s;
}

bool Languages::installed(const std::string &code)
{
	std::lock_guard<std::mutex> lock(m_);
	return code == "en" ? english_ : packs_.count(code) > 0;
}

bool Languages::load(const std::string &code, LoadedModels &out, std::string *error)
{
	std::string dir;
	std::optional<Pack> pack;
	{
		std::lock_guard<std::mutex> lock(m_);
		dir = models_dir_;
		auto it = packs_.find(code);
		if (it != packs_.end())
			pack = it->second;
	}
	out = LoadedModels();
	if (code == "en") {
		out.recognizer = load_recognizer(english_model(dir), error);
		if (out.recognizer) // without it, captions are sentence-cased but not punctuated
			out.punctuation = load_punctuation(english_punct_model(dir), english_punct_vocab(dir), nullptr);
	} else if (pack) {
		out.recognizer = load_recognizer(pack_model(*pack), error);
		out.cased = pack->cased();
	} else if (error) {
		*error = "the language is not installed";
	}
	return out.recognizer != nullptr;
}

void Languages::set_listener(std::function<void()> fn)
{
	std::lock_guard<std::mutex> lock(m_);
	listener_ = std::move(fn);
}

void Languages::set_logger(std::function<void(const std::string &, bool, const std::string &)> fn)
{
	std::lock_guard<std::mutex> lock(m_);
	logger_ = std::move(fn);
}

void Languages::notify(bool force)
{
	std::function<void()> fn;
	{
		std::lock_guard<std::mutex> lock(m_);
		double now = now_s();
		if (!force && now - last_notify_ < 0.5)
			return;
		last_notify_ = now;
		fn = listener_;
	}
	if (fn)
		fn();
}

void Languages::download(const std::string &code)
{
	std::lock_guard<std::mutex> lock(m_);
	for (auto &kv : jobs_)
		if (kv.second.running)
			return;
	if (code != "en" && code != "catalogue" && !catalogue_.offers.count(code))
		return;
	if (thread_.joinable())
		thread_.join();
	jobs_[code] = Job{"download", 0, "", true};
	cancel_ = false;
	thread_ = std::thread(&Languages::run, this, code);
}

void Languages::check_for_new()
{
	download("catalogue");
}

void Languages::cancel()
{
	cancel_ = true;
}

void Languages::run(std::string code)
{
	InstallCallbacks cb;
	std::string dir, err, fetched;
	Offer offer;
	{
		std::lock_guard<std::mutex> lock(m_);
		cb.user_agent = user_agent_;
		dir = models_dir_;
		fetched = fetched_;
		if (catalogue_.offers.count(code))
			offer = catalogue_.offers[code];
	}
	cb.cancelled = [this] {
		return cancel_.load();
	};
	cb.progress = [this, code](const char *stage, double fraction) {
		{
			std::lock_guard<std::mutex> lock(m_);
			jobs_[code].stage = stage;
			jobs_[code].fraction = fraction;
		}
		notify(false);
	};
	bool ok;
	if (code == "catalogue") {
		std::string data;
		Catalogue c;
		ok = fetch_catalogue(PACKS_BASE_URL, data, cb, &err) && parse_catalogue(data, c, &err) &&
		     write_file_replace(fetched, data);
	} else if (code == "en") {
		ok = install_english(dir, ENGLISH_BASE_URL, cb, &err);
	} else {
		ok = install_pack(offer, dir, PACKS_BASE_URL, cb, &err);
	}
	std::function<void(const std::string &, bool, const std::string &)> log;
	{
		std::lock_guard<std::mutex> lock(m_);
		jobs_[code].running = false;
		jobs_[code].error = ok ? "" : err;
		if (code == "catalogue")
			load_catalogue();
		packs_ = installed_packs(models_dir_);
		english_ = english_installed(models_dir_);
		log = logger_;
	}
	if (ok)
		generation_++;
	if (log)
		log(code, ok, err);
	notify(true);
}
