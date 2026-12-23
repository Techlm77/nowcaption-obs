// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the languages on this computer and their downloads, shared by every NowCaption filter.
// Downloads run one at a time on a thread of their own; filters ask for a language's state when they draw
// their settings, and load its models through ModelSource. No OBS in here: the plugin gives it its folders.
#pragma once

#include "audio/model-source.h"
#include "packs/catalogue.h"
#include "packs/manifest.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

struct LanguageChoice {
	std::string code;  // en, fr, zh...
	std::string title; // "French (Français)"
	bool installed = false;
	uint64_t download_bytes = 0;
};

struct LanguageState {
	enum Kind { Ready, NotDownloaded, Downloading, Installing, Failed } kind = NotDownloaded;
	double fraction = 0; // Downloading, Installing
	uint64_t bytes = 0;  // the download's size
	std::string error;   // Failed: why, in plain words
};

class Languages : public ModelSource {
public:
	static Languages &get();
	// models_dir: where languages are installed; builtin_catalogue: the copy that comes with the plugin;
	// fetched_catalogue: where the live one is kept once fetched.
	void start(const std::string &models_dir, const std::string &builtin_catalogue,
		   const std::string &fetched_catalogue, const std::string &user_agent);
	void stop(); // cancels and waits for a download

	std::string models_dir() const { return models_dir_; }
	std::vector<LanguageChoice> choices(); // English first, then the others by name
	std::string title(const std::string &code);
	LanguageState state(const std::string &code);

	void download(const std::string &code); // one at a time; ignored while another runs
	void cancel();
	void check_for_new(); // fetch the live catalogue

	// ModelSource
	bool installed(const std::string &code) override;
	bool load(const std::string &code, LoadedModels &out, std::string *error) override;
	uint64_t generation() override { return generation_.load(); }

	// Called from the download thread when a download moves on (at most twice a second) or ends.
	void set_listener(std::function<void()> fn);
	// Called from the download thread when a download ends: (what, ok, error).
	void set_logger(std::function<void(const std::string &, bool, const std::string &)> fn);

private:
	struct Job {
		std::string stage;
		double fraction = 0;
		std::string error;
		bool running = false;
	};
	void run(std::string code);
	void notify(bool force);
	void load_catalogue();
	uint64_t download_bytes(const std::string &code); // with m_ held

	std::mutex m_;
	std::string models_dir_, builtin_, fetched_, user_agent_;
	nc::Catalogue catalogue_;
	std::map<std::string, nc::Pack> packs_;
	bool english_ = false;
	std::map<std::string, Job> jobs_;
	std::thread thread_;
	std::atomic<bool> cancel_{false};
	std::atomic<uint64_t> generation_{0};
	std::function<void()> listener_;
	std::function<void(const std::string &, bool, const std::string &)> logger_;
	double last_notify_ = 0;
};
