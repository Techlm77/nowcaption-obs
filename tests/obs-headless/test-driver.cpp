// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: a test-only OBS module that drives one headless run (tests/obs-headless/run.sh): once
// OBS has loaded, it writes which notes the NowCaption filter's settings show to NOWCAPTION_TEST_OUT/filter-notes.txt,
// records for NOWCAPTION_TEST_RECORD_S seconds, takes screenshots of the program output on the way, then writes
// what the Text source shows to text-source.txt and a `done` file. It is never part of the plugin.
// NOWCAPTION_TEST_MUTE: the speech silenced for a while: WAY:FROM-TO[,WAY:FROM-TO...], in seconds of the speech. WAY is
// button (the mute button), push-to-mute (held down), push-to-talk (not pressed), off (the source disabled), hidden
// (the eye in the scene) or filter (the NowCaption filter off). Everything the Text source showed on the way goes to
// text-history.txt, a line each time it changed.
#include <obs-frontend-api.h>
#include <obs-module.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

OBS_DECLARE_MODULE()

namespace {

std::thread timer, muter;
std::atomic<bool> quit{false};

std::string out_dir()
{
	const char *d = getenv("NOWCAPTION_TEST_OUT");
	return d ? d : ".";
}

void write(const std::string &name, const std::string &text)
{
	FILE *f = fopen((out_dir() + "/" + name).c_str(), "wb");
	if (f) {
		fwrite(text.data(), 1, text.size(), f);
		fclose(f);
	}
}

void sleep_s(double s)
{
	for (int i = 0; i < (int)(s * 10) && !quit; i++)
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

// Which notes the NowCaption filter's settings show, as OBS's settings window draws them (the filter's properties
// with its settings applied): one a line, name=1 (shown) or name=0.
std::string filter_notes()
{
	std::string out;
	obs_source_t *speech = obs_get_source_by_name("Speech");
	obs_source_t *filter = speech ? obs_source_get_filter_by_name(speech, "NowCaption") : nullptr;
	if (filter) {
		obs_properties_t *props = obs_source_properties(filter);
		obs_data_t *settings = obs_source_get_settings(filter);
		obs_properties_apply_settings(props, settings);
		for (const char *name : {"text_note", "cea_note"}) {
			obs_property_t *p = obs_properties_get(props, name);
			out += std::string(name) + "=" + (p && obs_property_visible(p) ? "1" : "0") + "\n";
		}
		obs_data_release(settings);
		obs_properties_destroy(props);
		obs_source_release(filter);
	}
	obs_source_release(speech);
	return out;
}

std::string shown_text()
{
	std::string text;
	if (obs_source_t *s = obs_get_source_by_name("Captions Text")) {
		obs_data_t *d = obs_source_get_settings(s);
		text = obs_data_get_string(d, "text");
		obs_data_release(d);
		obs_source_release(s);
	}
	return text;
}

// As a user presses a source's hotkey.
void press(obs_source_t *source, const char *name, bool pressed)
{
	struct Find {
		obs_source_t *source;
		const char *name;
		obs_hotkey_id id = OBS_INVALID_HOTKEY_ID;
	} find{source, name};
	obs_enum_hotkeys(
		[](void *data, obs_hotkey_id id, obs_hotkey_t *key) {
			Find *f = (Find *)data;
			if (obs_hotkey_get_registerer_type(key) == OBS_HOTKEY_REGISTERER_SOURCE &&
			    !strcmp(obs_hotkey_get_name(key), f->name) &&
			    obs_weak_source_references_source((obs_weak_source_t *)obs_hotkey_get_registerer(key),
							      f->source))
				f->id = id;
			return true;
		},
		&find);
	obs_hotkey_trigger_routed_callback(find.id, pressed);
}

void silence(obs_source_t *speech, const std::string &way, bool on)
{
	if (way == "button") {
		obs_source_set_muted(speech, on);
	} else if (way == "push-to-mute") {
		obs_source_enable_push_to_mute(speech, true);
		press(speech, "libobs.push-to-mute", on);
	} else if (way == "push-to-talk") {
		obs_source_enable_push_to_talk(speech, on);
	} else if (way == "off") {
		obs_source_set_enabled(speech, !on);
	} else if (way == "hidden") {
		obs_source_t *scene = obs_get_source_by_name("Scene");
		obs_sceneitem_t *item = obs_scene_find_source(obs_scene_from_source(scene), "Speech");
		obs_sceneitem_set_visible(item, !on);
		obs_source_release(scene);
	} else if (way == "filter") {
		if (obs_source_t *f = obs_source_get_filter_by_name(speech, "NowCaption")) {
			obs_source_set_enabled(f, !on);
			obs_source_release(f);
		}
	}
	blog(LOG_INFO, "[nowcaption-test] %s: %s at %.2f s of the speech", way.c_str(), on ? "silenced" : "back",
	     (double)obs_source_media_get_time(speech) / 1000);
}

void run_mutes(const char *plan)
{
	struct Span {
		std::string way;
		double from, to;
		bool on = false;
	};
	std::vector<Span> spans;
	std::stringstream all(plan);
	for (std::string one; std::getline(all, one, ',');) {
		Span s;
		size_t colon = one.find(':');
		s.way = one.substr(0, colon);
		if (colon != std::string::npos && sscanf(one.c_str() + colon, ":%lf-%lf", &s.from, &s.to) == 2)
			spans.push_back(s);
	}
	obs_source_t *speech = obs_get_source_by_name("Speech");
	std::string history, last;
	while (speech && !quit) {
		double t = (double)obs_source_media_get_time(speech) / 1000;
		for (Span &s : spans) {
			bool on = t >= s.from && t < s.to;
			if (on != s.on) {
				s.on = on;
				silence(speech, s.way, on);
			}
		}
		std::string text = shown_text();
		if (text != last) {
			last = text;
			for (char &c : text)
				c = c == '\n' ? ' ' : c;
			char at[32];
			snprintf(at, sizeof(at), "%.2f ", t);
			history += at + text + "\n";
			write("text-history.txt", history);
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
	}
	obs_source_release(speech);
}

void run()
{
	const char *r = getenv("NOWCAPTION_TEST_RECORD_S");
	double seconds = r ? atof(r) : 30;
	sleep_s(2); // OBS starts recording itself (--startrecording)
	blog(LOG_INFO, "[nowcaption-test] recording: %s", obs_frontend_recording_active() ? "yes" : "no");
	for (double t : {seconds * 0.4, seconds * 0.4}) { // screenshots part-way, while words are coming
		sleep_s(t);
		obs_frontend_take_screenshot();
	}
	sleep_s(seconds * 0.2);
	obs_frontend_recording_stop();
}

void on_event(enum obs_frontend_event event, void *)
{
	if (event == OBS_FRONTEND_EVENT_FINISHED_LOADING) {
		blog(LOG_INFO, "[nowcaption-test] loaded: recording");
		write("filter-notes.txt", filter_notes());
		timer = std::thread(run);
		const char *plan = getenv("NOWCAPTION_TEST_MUTE");
		if (plan && *plan)
			muter = std::thread(run_mutes, plan);
	} else if (event == OBS_FRONTEND_EVENT_RECORDING_STOPPED) {
		std::thread([] {
			sleep_s(3); // the subtitle file is written on the filter's thread
			write("text-source.txt", shown_text());
			write("done", "1");
			blog(LOG_INFO, "[nowcaption-test] done");
		}).detach();
	}
}

} // namespace

bool obs_module_load(void)
{
	obs_frontend_add_event_callback(on_event, nullptr);
	return true;
}

void obs_module_unload(void)
{
	quit = true;
	if (timer.joinable())
		timer.join();
	if (muter.joinable())
		muter.join();
	obs_frontend_remove_event_callback(on_event, nullptr);
}
