// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: a test-only OBS module that drives one headless run (tests/obs-headless/run.sh): once
// OBS has loaded, it writes which notes the NowCaption filter's settings show to NOWCAPTION_TEST_OUT/filter-notes.txt,
// records for NOWCAPTION_TEST_RECORD_S seconds, takes screenshots of the program output on the way, then writes
// what the Text source shows to text-source.txt and a `done` file. It is never part of the plugin.
#include <obs-frontend-api.h>
#include <obs-module.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

OBS_DECLARE_MODULE()

namespace {

std::thread timer;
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
	} else if (event == OBS_FRONTEND_EVENT_RECORDING_STOPPED) {
		std::thread([] {
			sleep_s(3); // the subtitle file is written on the filter's thread
			obs_source_t *s = obs_get_source_by_name("Captions Text");
			std::string text;
			if (s) {
				obs_data_t *d = obs_source_get_settings(s);
				text = obs_data_get_string(d, "text");
				obs_data_release(d);
				obs_source_release(s);
			}
			write("text-source.txt", text);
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
	obs_frontend_remove_event_callback(on_event, nullptr);
}
