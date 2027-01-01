// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: a test-only OBS module that drives one headless run (tests/obs-headless/run.sh): once
// OBS has loaded, it writes which notes the NowCaption filter's settings show to NOWCAPTION_TEST_OUT/filter-notes.txt,
// records for NOWCAPTION_TEST_RECORD_S seconds, takes screenshots of the program output on the way, then writes
// what the Text source shows to text-source.txt and a `done` file. It is never part of the plugin.
// NOWCAPTION_TEST_MUTE: the speech silenced for a while: WAY:FROM-TO[,WAY:FROM-TO...], in seconds of the speech. WAY is
// button (the mute button), volume (turned down to zero), push-to-mute (held down), push-to-talk (not pressed), off
// (the source disabled), filter (the NowCaption filter off), or not on air: hidden (the eye in the scene), scene (the
// program goes to the scene Other) or studio (the same in Studio Mode, with the speech's scene in the preview). One way
// does not silence it: canvas (hidden in the program, but on air in a second, vertical canvas). Everything the Text
// source showed on the way goes to text-history.txt, a line each time it changed, and when each way began and ended to
// silenced.txt.
#include <obs-frontend-api.h>
#include <obs-module.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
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

void on_ui_thread(std::function<void()> f)
{
	obs_queue_task(OBS_TASK_UI, [](void *p) { (*(std::function<void()> *)p)(); }, &f, true);
}

// The eye beside the speech in the program's scene.
void show_in_program(bool visible)
{
	obs_source_t *scene = obs_get_source_by_name("Scene");
	obs_sceneitem_set_visible(obs_scene_find_source(obs_scene_from_source(scene), "Speech"), visible);
	obs_source_release(scene);
}

void put_on_air(const char *name)
{
	obs_source_t *scene = obs_get_source_by_name(name);
	obs_frontend_set_current_scene(scene);
	obs_source_release(scene);
}

#if LIBOBS_API_VER >= MAKE_SEMANTIC_VERSION(31, 1, 0)
// The speech in a scene of a second canvas: Aitum Vertical's own, if run.sh loaded that plugin (FIRST_PLUGIN), or one
// made and mixed the way it does.
void second_canvas(obs_source_t *speech, bool on)
{
	static obs_canvas_t *canvas = nullptr;
	static obs_scene_t *scene = nullptr;
	static bool ours = false;
	if (on) {
		canvas = obs_get_canvas_by_name("Aitum Vertical");
		ours = !canvas;
		if (ours) {
			struct obs_video_info video = {};
			obs_get_video_info(&video);
			video.base_width = video.output_width = 720;
			video.base_height = video.output_height = 1280;
			on_ui_thread([&] { canvas = obs_frontend_add_canvas("Vertical", &video, PROGRAM); });
			scene = obs_canvas_scene_create(canvas, "Vertical scene");
		} else {
			obs_canvas_enum_scenes(
				canvas,
				[](void *found, obs_source_t *source) {
					*(obs_scene_t **)found = obs_scene_get_ref(obs_scene_from_source(source));
					return false;
				},
				&scene);
		}
		obs_scene_add(scene, speech);
		if (ours)
			obs_canvas_set_channel(canvas, 0, obs_scene_get_source(scene));
		blog(LOG_INFO, "[nowcaption-test] the speech is in the canvas %s", obs_canvas_get_name(canvas));
	} else if (canvas) {
		obs_sceneitem_remove(obs_scene_find_source(scene, obs_source_get_name(speech)));
		if (ours) {
			obs_canvas_set_channel(canvas, 0, nullptr);
			obs_canvas_scene_remove(scene);
			on_ui_thread([&] { obs_frontend_remove_canvas(canvas); });
		}
		obs_scene_release(scene);
		obs_canvas_release(canvas);
		canvas = nullptr;
		scene = nullptr;
	}
}
#endif

void silence(obs_source_t *speech, const std::string &way, bool on)
{
	if (way == "button") {
		obs_source_set_muted(speech, on);
	} else if (way == "volume") {
		obs_source_set_volume(speech, on ? 0.0f : 1.0f);
	} else if (way == "push-to-mute") {
		obs_source_enable_push_to_mute(speech, true);
		press(speech, "libobs.push-to-mute", on);
	} else if (way == "push-to-talk") {
		obs_source_enable_push_to_talk(speech, on);
	} else if (way == "off") {
		obs_source_set_enabled(speech, !on);
	} else if (way == "hidden") {
		show_in_program(!on);
	} else if (way == "scene") {
		put_on_air(on ? "Other" : "Scene");
	} else if (way == "studio") {
		if (on)
			on_ui_thread([] { obs_frontend_set_preview_program_mode(true); });
		put_on_air(on ? "Other" : "Scene"); // the scene in the preview stays the speech's
		if (!on)
			on_ui_thread([] { obs_frontend_set_preview_program_mode(false); });
#if LIBOBS_API_VER >= MAKE_SEMANTIC_VERSION(31, 1, 0)
	} else if (way == "canvas") {
		// never out of both: a few frames in both at each change
		if (on)
			second_canvas(speech, true);
		else
			show_in_program(true);
		std::this_thread::sleep_for(std::chrono::milliseconds(200));
		if (on)
			show_in_program(false);
		else
			second_canvas(speech, false);
#endif
	} else if (way == "filter") {
		if (obs_source_t *f = obs_source_get_filter_by_name(speech, "NowCaption")) {
			obs_source_set_enabled(f, !on);
			obs_source_release(f);
		}
	}
	blog(LOG_INFO, "[nowcaption-test] %s: %s at %.2f s of the speech (on air: %s)", way.c_str(), on ? "on" : "back",
	     (double)obs_source_media_get_time(speech) / 1000, obs_source_active(speech) ? "yes" : "no");
}

void run_mutes(const char *plan)
{
	struct Span {
		std::string way;
		double from, to, began = 0;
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
	std::string history, last, silenced;
	while (speech && !quit) {
		double t = (double)obs_source_media_get_time(speech) / 1000;
		for (Span &s : spans) {
			bool on = t >= s.from && t < s.to;
			if (on == s.on)
				continue;
			s.on = on;
			silence(speech, s.way, on);
			double now = (double)obs_source_media_get_time(speech) / 1000;
			if (on) {
				s.began = now;
				continue;
			}
			char line[80];
			snprintf(line, sizeof(line), "%s %.2f %.2f\n", s.way.c_str(), s.began, now);
			silenced += line;
			write("silenced.txt", silenced);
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
