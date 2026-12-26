// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the NowCaption filter's settings (see filter-properties.h).
#include "ui/filter-properties.h"

#include "engine/word-fixes.h"
#include "outputs/stream-captions.h"
#include "outputs/text-source.h"
#include "packs/install.h"
#include "packs/languages.h"
#include "packs/locale-language.h"
#include "ui/status-text.h"

#include <obs-module.h>

#include <cstdio>

namespace {

const char *S_LANGUAGE = "language";
const char *S_TEXT_SOURCE = "text_source";
const char *S_TEXT_ROWS = "text_lines";
const char *S_TEXT_COLUMNS = "text_chars";
const char *S_TEXT_UPPER = "text_upper";
const char *S_CLEAR = "text_clear_s";
const char *S_STREAM = "stream_captions";
const char *S_SRT = "write_srt";
const char *S_WORDS = "word_fixes";
const char *S_PROFANITY = "profanity";

// Whether the plugin has a list of words for the profanity filter in this language.
bool has_profanity_list(const std::string &language)
{
	char *path = obs_module_file(("profanity/" + language + ".txt").c_str());
	bool found = path != nullptr;
	bfree(path);
	return found;
}

// The note under the profanity filter: this language has no list, so nothing is filtered.
void show_profanity_note(obs_properties_t *props, obs_data_t *settings)
{
	std::string lang = obs_data_get_string(settings, S_LANGUAGE), mode = obs_data_get_string(settings, S_PROFANITY);
	obs_property_set_visible(obs_properties_get(props, "profanity_none"),
				 mode != "off" && !mode.empty() && !has_profanity_list(lang.empty() ? "en" : lang));
}

// The note under the Text source when that kind of source cannot show the language: Hindi in a Text (FreeType 2)
// source (outputs/rtl-rows.h text_source_cannot_show).
void show_text_note(obs_properties_t *props, obs_data_t *settings)
{
	std::string lang = obs_data_get_string(settings, S_LANGUAGE),
		    name = obs_data_get_string(settings, S_TEXT_SOURCE);
	TextSourceKind kind = TextSourceKind::Other;
	if (obs_source_t *s = name.empty() ? nullptr : obs_get_source_by_name(name.c_str())) {
		kind = TextSourceOutput::kind_of(s);
		obs_source_release(s);
	}
	obs_property_set_visible(obs_properties_get(props, "text_note"),
				 text_source_cannot_show(lang.empty() ? "en" : lang, kind));
}

struct Context {
	obs_weak_source_t *filter;
	std::function<std::string()> status;
};

// The caption language a new filter starts with: OBS's own language when NowCaption has it, else English.
std::string default_language()
{
	std::vector<std::string> codes;
	for (const LanguageChoice &choice : Languages::get().choices())
		codes.push_back(choice.code);
	const char *locale = obs_get_locale();
	return nc::speech_language_for(locale ? locale : "", codes);
}

std::string language_of(Context *c)
{
	obs_source_t *f = obs_weak_source_get_source(c->filter);
	if (!f)
		return "en";
	obs_data_t *s = obs_source_get_settings(f);
	std::string lang = obs_data_get_string(s, S_LANGUAGE);
	obs_data_release(s);
	obs_source_release(f);
	return lang.empty() ? "en" : lang;
}

// The status line and the buttons follow the language chosen and its download.
bool language_changed(void *data, obs_properties_t *props, obs_property_t *, obs_data_t *settings)
{
	Context *c = (Context *)data;
	Languages &langs = Languages::get();
	std::string lang = obs_data_get_string(settings, S_LANGUAGE), title = langs.title(lang);
	LanguageState state = langs.state(lang);
	std::string status = language_status_text(state, title);
	obs_source_t *alive = obs_weak_source_get_source(c->filter); // the filter cannot go while it is held
	if (alive && status.empty() && lang == language_of(c))
		status = c->status();
	obs_source_release(alive);
	if (status.empty())
		status = obs_module_text("Status.Ready");
	// Check for new languages says how it went here too, not only in OBS's log.
	LanguageState check = langs.state("catalogue");
	if (check.kind == LanguageState::Downloading || check.kind == LanguageState::Installing)
		status += std::string("\n") + obs_module_text("Status.Checking");
	else if (check.kind == LanguageState::Failed)
		status += "\n" + check.error;
	obs_property_t *st = obs_properties_get(props, "status");
	obs_property_set_description(st, status.c_str());
	char buf[256];
	snprintf(buf, sizeof(buf), obs_module_text("Download"), title.c_str());
	bool busy = state.kind == LanguageState::Downloading || state.kind == LanguageState::Installing;
	obs_property_t *dl = obs_properties_get(props, "download");
	obs_property_set_description(dl, buf);
	obs_property_set_visible(dl, state.kind == LanguageState::NotDownloaded || state.kind == LanguageState::Failed);
	obs_property_set_visible(obs_properties_get(props, "cancel"), busy);
	obs_property_set_visible(obs_properties_get(props, "cea_note"), !StreamCaptionsOutput::can_carry(lang));
	show_profanity_note(props, settings);
	show_text_note(props, settings);
	return true;
}

bool text_source_changed(void *, obs_properties_t *props, obs_property_t *, obs_data_t *settings)
{
	show_text_note(props, settings);
	return true;
}

bool add_text_source(void *list, obs_source_t *src)
{
	if (TextSourceOutput::is_text_source(src))
		obs_property_list_add_string((obs_property_t *)list, obs_source_get_name(src),
					     obs_source_get_name(src));
	return true;
}

void add_language_list(obs_properties_t *props, Context *c)
{
	obs_property_t *list = obs_properties_add_list(props, S_LANGUAGE, obs_module_text("Language"),
						       OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
	for (auto &choice : Languages::get().choices()) {
		std::string label = choice.title;
		if (!choice.installed) {
			char buf[128];
			snprintf(buf, sizeof(buf), obs_module_text("Language.NotDownloaded"),
				 nc::megabytes(choice.download_bytes).c_str());
			label += buf;
		}
		obs_property_list_add_string(list, label.c_str(), choice.code.c_str());
	}
	obs_property_set_modified_callback2(list, language_changed, c);
	obs_properties_add_text(props, "status", "", OBS_TEXT_INFO);
	obs_properties_add_button2(
		props, "download", obs_module_text("Download"),
		[](obs_properties_t *, obs_property_t *, void *d) {
			Languages::get().download(language_of((Context *)d));
			return false;
		},
		c);
	obs_properties_add_button2(
		props, "cancel", obs_module_text("Cancel"),
		[](obs_properties_t *, obs_property_t *, void *) {
			Languages::get().cancel();
			return false;
		},
		c);
	obs_properties_add_button2(
		props, "check_new", obs_module_text("CheckForLanguages"),
		[](obs_properties_t *, obs_property_t *, void *) {
			Languages::get().check_for_new();
			return false;
		},
		c);
}

void add_text_group(obs_properties_t *props)
{
	obs_properties_t *g = obs_properties_create();
	obs_property_t *sources = obs_properties_add_list(g, S_TEXT_SOURCE, obs_module_text("TextSource"),
							  OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(sources, obs_module_text("TextSource.None"), "");
	obs_enum_sources(add_text_source, sources);
	obs_property_set_long_description(sources, obs_module_text("TextSource.Help"));
	obs_property_set_modified_callback2(sources, text_source_changed, nullptr);
	obs_property_t *note =
		obs_properties_add_text(g, "text_note", obs_module_text("TextSource.NoShaping"), OBS_TEXT_INFO);
	obs_property_text_set_info_type(note, OBS_TEXT_INFO_WARNING);
	obs_property_set_visible(note, false);
	obs_properties_add_int(g, S_TEXT_ROWS, obs_module_text("TextLines"), 1, 10, 1);
	obs_properties_add_int(g, S_TEXT_COLUMNS, obs_module_text("TextChars"), 10, 200, 1);
	obs_properties_add_bool(g, S_TEXT_UPPER, obs_module_text("Uppercase"));
	obs_property_t *clear = obs_properties_add_int(g, S_CLEAR, obs_module_text("TextClear"), 0, 600, 1);
	obs_property_int_set_suffix(clear, " s");
	obs_properties_add_group(props, "text_group", obs_module_text("TextGroup"), OBS_GROUP_NORMAL, g);
}

// A note when lines of the word fixes cannot be read (they are left out).
// The note under Word fixes when some lines can't be read. It is set when the settings open, and is kept up to
// date while typing without redrawing the settings: OBS redraws them when a modified callback returns true, and a
// redraw puts the text cursor back at the start of the box, so every key typed after it landed at the start
// (typing "OB -> OBS" gave "SBO >- BO"). So the note's new state shows the next time the settings open.
void show_words_note(obs_properties_t *props, const char *words)
{
	int bad = 0;
	nc::parse_word_fixes(words ? words : "", &bad);
	obs_property_t *note = obs_properties_get(props, "words_bad");
	if (!note)
		return;
	char buf[512];
	snprintf(buf, sizeof(buf), obs_module_text("WordFixes.Bad"), bad);
	obs_property_set_description(note, buf);
	obs_property_set_visible(note, bad > 0);
}

bool words_changed(void *, obs_properties_t *props, obs_property_t *, obs_data_t *settings)
{
	show_words_note(props, obs_data_get_string(settings, S_WORDS));
	return false; // never redraw while typing (see show_words_note)
}

bool profanity_changed(void *, obs_properties_t *props, obs_property_t *, obs_data_t *settings)
{
	show_profanity_note(props, settings);
	return true;
}

void add_words_group(obs_properties_t *props)
{
	obs_properties_t *g = obs_properties_create();
	obs_property_t *words = obs_properties_add_text(g, S_WORDS, obs_module_text("WordFixes"), OBS_TEXT_MULTILINE);
	obs_property_set_modified_callback2(words, words_changed, nullptr);
	obs_properties_add_text(g, "words_help", obs_module_text("WordFixes.Help"), OBS_TEXT_INFO);
	obs_property_t *bad = obs_properties_add_text(g, "words_bad", "", OBS_TEXT_INFO);
	obs_property_text_set_info_type(bad, OBS_TEXT_INFO_WARNING);
	obs_property_set_visible(bad, false);
	obs_property_t *mode = obs_properties_add_list(g, S_PROFANITY, obs_module_text("Profanity"),
						       OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(mode, obs_module_text("Profanity.Off"), "off");
	obs_property_list_add_string(mode, obs_module_text("Profanity.Mask"), "mask");
	obs_property_list_add_string(mode, obs_module_text("Profanity.Hide"), "hide");
	obs_property_list_add_string(mode, obs_module_text("Profanity.Remove"), "remove");
	obs_property_set_modified_callback2(mode, profanity_changed, nullptr);
	obs_properties_add_text(g, "profanity_help", obs_module_text("Profanity.Help"), OBS_TEXT_INFO);
	obs_property_t *none =
		obs_properties_add_text(g, "profanity_none", obs_module_text("Profanity.NoList"), OBS_TEXT_INFO);
	obs_property_set_visible(none, false);
	obs_properties_add_group(props, "words_group", obs_module_text("WordFixesGroup"), OBS_GROUP_NORMAL, g);
}

void add_outputs_group(obs_properties_t *props)
{
	obs_properties_t *g = obs_properties_create();
	obs_properties_add_bool(g, S_STREAM, obs_module_text("StreamCaptions"));
	obs_properties_add_text(g, "cea_help", obs_module_text("StreamCaptions.Help"), OBS_TEXT_INFO);
	obs_properties_add_text(g, "cea_note", obs_module_text("StreamCaptions.Latin"), OBS_TEXT_INFO);
	obs_properties_add_bool(g, S_SRT, obs_module_text("Srt"));
	obs_properties_add_group(props, "out_group", obs_module_text("OutGroup"), OBS_GROUP_NORMAL, g);
}

} // namespace

FilterSettings read_filter_settings(obs_data_t *d)
{
	FilterSettings s;
	s.language = obs_data_get_string(d, S_LANGUAGE);
	if (s.language.empty())
		s.language = "en";
	s.text_source = obs_data_get_string(d, S_TEXT_SOURCE);
	s.text_rows = (int)obs_data_get_int(d, S_TEXT_ROWS);
	s.text_columns = (int)obs_data_get_int(d, S_TEXT_COLUMNS);
	s.text_uppercase = obs_data_get_bool(d, S_TEXT_UPPER);
	s.clear_after_s = (double)obs_data_get_int(d, S_CLEAR);
	s.stream_captions = obs_data_get_bool(d, S_STREAM);
	s.subtitle_files = obs_data_get_bool(d, S_SRT);
	s.word_fixes = obs_data_get_string(d, S_WORDS);
	s.profanity = obs_data_get_string(d, S_PROFANITY);
	return s;
}

void filter_defaults(obs_data_t *d)
{
	obs_data_set_default_string(d, S_LANGUAGE, default_language().c_str());
	obs_data_set_default_string(d, S_TEXT_SOURCE, "");
	obs_data_set_default_int(d, S_TEXT_ROWS, 2);
	obs_data_set_default_int(d, S_TEXT_COLUMNS, 42);
	obs_data_set_default_bool(d, S_TEXT_UPPER, false);
	obs_data_set_default_int(d, S_CLEAR, 10);
	obs_data_set_default_bool(d, S_STREAM, false);
	obs_data_set_default_bool(d, S_SRT, true);
	obs_data_set_default_string(d, S_WORDS, "");
	obs_data_set_default_string(d, S_PROFANITY, "off");
}

obs_properties_t *filter_properties(obs_source_t *filter, std::function<std::string()> status)
{
	obs_properties_t *props = obs_properties_create();
	Context *c = new Context{obs_source_get_weak_source(filter), std::move(status)};
	obs_properties_set_param(props, c, [](void *p) {
		Context *ctx = (Context *)p;
		obs_weak_source_release(ctx->filter);
		delete ctx;
	});
	add_language_list(props, c);
	add_words_group(props);
	if (obs_source_t *f = obs_weak_source_get_source(c->filter)) {
		obs_data_t *settings = obs_source_get_settings(f);
		show_words_note(props, obs_data_get_string(settings, S_WORDS));
		obs_data_release(settings);
		obs_source_release(f);
	}
	add_text_group(props);
	add_outputs_group(props);
	obs_properties_add_text(props, "sources_help", obs_module_text("Filter.SourcesHelp"), OBS_TEXT_INFO);
	obs_properties_add_text(props, "credits", obs_module_text("Credits"), OBS_TEXT_INFO);
	return props;
}

void keep_filter_language(obs_data_t *d)
{
	// Saved once, so the filter keeps its language if OBS's language is changed later.
	if (!obs_data_has_user_value(d, S_LANGUAGE))
		obs_data_set_string(d, S_LANGUAGE, default_language().c_str());
}
