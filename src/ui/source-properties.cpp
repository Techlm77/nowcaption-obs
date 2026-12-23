// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: a caption source's settings (see source-properties.h).
#include "ui/source-properties.h"

#include "obs/plugin.h"
#include "platform/platform.h"

#include <obs-module.h>
#ifdef HAVE_FRONTEND_API
#include <obs-frontend-api.h>
#endif

#include <cmath>
#include <cstring>

namespace {

// OBS keeps colours as 0xAABBGGRR
Rgba from_obs(long long v)
{
	uint32_t c = (uint32_t)v;
	return Rgba{(uint8_t)(c & 0xFF), (uint8_t)((c >> 8) & 0xFF), (uint8_t)((c >> 16) & 0xFF), (uint8_t)(c >> 24)};
}

long long to_obs(const Rgba &c)
{
	return (long long)((uint32_t)c.a << 24 | (uint32_t)c.b << 16 | (uint32_t)c.g << 8 | c.r);
}

obs_source_t *audio_source_of(obs_source_t *self)
{
	obs_data_t *s = obs_source_get_settings(self);
	obs_source_t *audio = obs_get_source_by_uuid(obs_data_get_string(s, "audio_source"));
	obs_data_release(s);
	return audio;
}

bool find_filter(obs_source_t *audio)
{
	bool found = false;
	obs_source_enum_filters(
		audio,
		[](obs_source_t *, obs_source_t *f, void *p) {
			if (!strcmp(obs_source_get_unversioned_id(f), NOWCAPTION_FILTER_ID))
				*(bool *)p = true;
		},
		&found);
	return found;
}

// The info line and buttons follow the audio source chosen: is NowCaption on for it?
bool audio_changed(void *, obs_properties_t *props, obs_property_t *, obs_data_t *settings)
{
	obs_source_t *audio = obs_get_source_by_uuid(obs_data_get_string(settings, "audio_source"));
	bool has = audio && find_filter(audio);
	obs_property_t *info = obs_properties_get(props, "audio_info");
	obs_property_set_description(info, obs_module_text(!audio ? "Source.ChooseAudio"
							   : has  ? "Source.FilterOn"
								  : "Source.FilterOff"));
	obs_property_set_visible(obs_properties_get(props, "add_filter"), audio && !has);
	obs_property_set_visible(obs_properties_get(props, "open_filter"), has);
	obs_source_release(audio);
	return true;
}

bool add_audio_source(void *list, obs_source_t *src)
{
	if ((obs_source_get_output_flags(src) & OBS_SOURCE_AUDIO) != 0)
		obs_property_list_add_string((obs_property_t *)list, obs_source_get_name(src),
					     obs_source_get_uuid(src));
	return true;
}

void add_captions_from(obs_properties_t *props, obs_source_t *self)
{
	obs_property_t *list = obs_properties_add_list(props, "audio_source", obs_module_text("Source.From"),
						       OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(list, obs_module_text("Source.FromNone"), "");
	obs_enum_sources(add_audio_source, list);
	obs_property_set_modified_callback2(list, audio_changed, self);
	obs_properties_add_text(props, "audio_info", "", OBS_TEXT_INFO);
	obs_properties_add_button2(
		props, "add_filter", obs_module_text("Source.AddFilter"),
		[](obs_properties_t *props, obs_property_t *, void *self) {
			obs_source_t *audio = audio_source_of((obs_source_t *)self);
			if (audio && !find_filter(audio)) {
				obs_source_t *f = obs_source_create(NOWCAPTION_FILTER_ID,
								    obs_module_text("Filter.Name"), nullptr, nullptr);
				obs_source_filter_add(audio, f);
				obs_source_release(f);
			}
			obs_source_release(audio);
			obs_data_t *s = obs_source_get_settings((obs_source_t *)self);
			audio_changed(nullptr, props, nullptr, s);
			obs_data_release(s);
			return true;
		},
		self);
	obs_properties_add_button2(
		props, "open_filter", obs_module_text("Source.OpenFilter"),
		[](obs_properties_t *, obs_property_t *, void *self) {
#ifdef HAVE_FRONTEND_API
			obs_source_t *audio = audio_source_of((obs_source_t *)self);
			if (audio)
				obs_frontend_open_source_filters(audio);
			obs_source_release(audio);
#endif
			return false;
		},
		self);
}

void add_text_group(obs_properties_t *props)
{
	obs_properties_t *g = obs_properties_create();
	obs_properties_add_font(g, "font", obs_module_text("Style.Font"));
	obs_property_t *colour = obs_properties_add_list(g, "text_colour", obs_module_text("Style.Colour"),
							 OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
	for (auto &preset : COLOUR_PRESETS)
		obs_property_list_add_string(colour, obs_module_text((std::string("Colour.") + preset.key).c_str()),
					     preset.key);
	obs_property_list_add_string(colour, obs_module_text("Colour.custom"), "custom");
	obs_properties_add_color_alpha(g, "text_custom", obs_module_text("Style.CustomColour"));
	obs_properties_add_bool(g, "uppercase", obs_module_text("Uppercase"));
	obs_property_t *align = obs_properties_add_list(g, "align", obs_module_text("Style.Align"), OBS_COMBO_TYPE_LIST,
							OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(align, obs_module_text("Style.Left"), "left");
	obs_property_list_add_string(align, obs_module_text("Style.Centre"), "centre");
	obs_property_list_add_string(align, obs_module_text("Style.Right"), "right");
	obs_property_int_set_suffix(obs_properties_add_int_slider(g, "line_spacing",
								  obs_module_text("Style.LineSpacing"), 80, 200, 5),
				    " %");
	obs_properties_add_group(props, "text_group", obs_module_text("Style.TextGroup"), OBS_GROUP_NORMAL, g);
}

void add_edges_group(obs_properties_t *props)
{
	obs_properties_t *g = obs_properties_create();
	obs_property_int_set_suffix(
		obs_properties_add_int_slider(g, "outline", obs_module_text("Style.Outline"), 0, 20, 1), " px");
	obs_properties_add_color_alpha(g, "outline_colour", obs_module_text("Style.OutlineColour"));
	obs_properties_add_bool(g, "shadow", obs_module_text("Style.Shadow"));
	obs_properties_add_color_alpha(g, "shadow_colour", obs_module_text("Style.ShadowColour"));
	obs_properties_add_int_slider(g, "shadow_x", obs_module_text("Style.ShadowX"), -30, 30, 1);
	obs_properties_add_int_slider(g, "shadow_y", obs_module_text("Style.ShadowY"), -30, 30, 1);
	obs_properties_add_int_slider(g, "shadow_blur", obs_module_text("Style.ShadowBlur"), 0, 30, 1);
	obs_properties_add_group(props, "edges_group", obs_module_text("Style.EdgesGroup"), OBS_GROUP_NORMAL, g);
}

void add_box_group(obs_properties_t *props)
{
	obs_properties_t *g = obs_properties_create();
	obs_properties_add_bool(g, "box", obs_module_text("Style.Box"));
	obs_properties_add_color(g, "box_colour", obs_module_text("Style.BoxColour"));
	obs_property_int_set_suffix(
		obs_properties_add_int_slider(g, "box_opacity", obs_module_text("Style.BoxOpacity"), 0, 100, 1), " %");
	obs_properties_add_int(g, "pad_x", obs_module_text("Style.PadX"), 0, 200, 1);
	obs_properties_add_int(g, "pad_y", obs_module_text("Style.PadY"), 0, 200, 1);
	obs_properties_add_int_slider(g, "radius", obs_module_text("Style.Radius"), 0, 100, 1);
	obs_properties_add_bool(g, "box_fit", obs_module_text("Style.BoxFit"));
	obs_properties_add_group(props, "box_group", obs_module_text("Style.BoxGroup"), OBS_GROUP_NORMAL, g);
}

void add_layout_group(obs_properties_t *props)
{
	obs_properties_t *g = obs_properties_create();
	obs_property_int_set_suffix(obs_properties_add_int(g, "width", obs_module_text("Style.Width"), 100, 8192, 10),
				    " px");
	obs_properties_add_int_slider(g, "rows", obs_module_text("Style.Rows"), 1, 10, 1);
	obs_property_t *effect = obs_properties_add_list(g, "effect", obs_module_text("Style.Effect"),
							 OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(effect, obs_module_text("Effect.none"), "none");
	obs_property_list_add_string(effect, obs_module_text("Effect.fade"), "fade");
	obs_property_t *speed = obs_properties_add_list(g, "speed", obs_module_text("Style.Speed"), OBS_COMBO_TYPE_LIST,
							OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(speed, obs_module_text("Speed.fast"), "fast");
	obs_property_list_add_string(speed, obs_module_text("Speed.normal"), "normal");
	obs_property_list_add_string(speed, obs_module_text("Speed.slow"), "slow");
	obs_properties_add_bool(g, "glide", obs_module_text("Style.Glide"));
	obs_property_int_set_suffix(
		obs_properties_add_int(g, "hide_after", obs_module_text("Style.HideAfter"), 0, 600, 1), " s");
	obs_properties_add_bool(g, "sample", obs_module_text("Style.Sample"));
	obs_properties_add_group(props, "layout_group", obs_module_text("Style.LayoutGroup"), OBS_GROUP_NORMAL, g);
}

} // namespace

SourceSettings read_source_settings(obs_data_t *d)
{
	SourceSettings out;
	out.audio_source = obs_data_get_string(d, "audio_source");
	CaptionStyle &s = out.style;
	obs_data_t *font = obs_data_get_obj(d, "font");
	if (font) {
		s.font_family = obs_data_get_string(font, "face");
		s.font_style = obs_data_get_string(font, "style");
		s.font_size = (int)obs_data_get_int(font, "size");
		long long flags = obs_data_get_int(font, "flags");
		s.bold = flags & OBS_FONT_BOLD;
		s.italic = flags & OBS_FONT_ITALIC;
		s.underline = flags & OBS_FONT_UNDERLINE;
		obs_data_release(font);
	}
	std::string colour = obs_data_get_string(d, "text_colour");
	s.text = from_obs(obs_data_get_int(d, "text_custom"));
	for (auto &preset : COLOUR_PRESETS)
		if (colour == preset.key)
			parse_hex_colour(preset.hex, s.text);
	s.uppercase = obs_data_get_bool(d, "uppercase");
	std::string align = obs_data_get_string(d, "align");
	s.align = align == "left" ? Align::Left : align == "right" ? Align::Right : Align::Centre;
	s.line_spacing = (int)obs_data_get_int(d, "line_spacing");
	s.outline = (int)obs_data_get_int(d, "outline");
	s.outline_colour = from_obs(obs_data_get_int(d, "outline_colour"));
	s.shadow = obs_data_get_bool(d, "shadow");
	s.shadow_colour = from_obs(obs_data_get_int(d, "shadow_colour"));
	s.shadow_x = (int)obs_data_get_int(d, "shadow_x");
	s.shadow_y = (int)obs_data_get_int(d, "shadow_y");
	s.shadow_blur = (int)obs_data_get_int(d, "shadow_blur");
	s.box = obs_data_get_bool(d, "box");
	s.box_colour = from_obs(obs_data_get_int(d, "box_colour"));
	s.box_colour.a = (uint8_t)std::lround(255.0 * (double)obs_data_get_int(d, "box_opacity") / 100.0);
	s.pad_x = (int)obs_data_get_int(d, "pad_x");
	s.pad_y = (int)obs_data_get_int(d, "pad_y");
	s.radius = (int)obs_data_get_int(d, "radius");
	s.box_fits_text = obs_data_get_bool(d, "box_fit");
	s.width = (int)obs_data_get_int(d, "width");
	s.rows = (int)obs_data_get_int(d, "rows");
	s.effect = std::string(obs_data_get_string(d, "effect")) == "none" ? WordEffect::None : WordEffect::Fade;
	std::string speed = obs_data_get_string(d, "speed");
	s.effect_speed = speed == "fast" ? 0.6 : speed == "slow" ? 1.75 : 1.0;
	s.glide = obs_data_get_bool(d, "glide");
	s.hide_after_s = (double)obs_data_get_int(d, "hide_after");
	s.sample_text = obs_data_get_bool(d, "sample");
	return out;
}

void source_defaults(obs_data_t *d)
{
	CaptionStyle s; // the defaults are the style's own
	obs_data_t *font = obs_data_create();
	obs_data_set_default_string(font, "face", platform::default_font_family());
	obs_data_set_default_string(font, "style", "Regular");
	obs_data_set_default_int(font, "size", s.font_size);
	obs_data_set_default_obj(d, "font", font);
	obs_data_release(font);
	obs_data_set_default_string(d, "audio_source", "");
	obs_data_set_default_string(d, "text_colour", "white");
	obs_data_set_default_int(d, "text_custom", to_obs(s.text));
	obs_data_set_default_bool(d, "uppercase", s.uppercase);
	obs_data_set_default_string(d, "align", "centre");
	obs_data_set_default_int(d, "line_spacing", s.line_spacing);
	obs_data_set_default_int(d, "outline", s.outline);
	obs_data_set_default_int(d, "outline_colour", to_obs(s.outline_colour));
	obs_data_set_default_bool(d, "shadow", s.shadow);
	obs_data_set_default_int(d, "shadow_colour", to_obs(s.shadow_colour));
	obs_data_set_default_int(d, "shadow_x", s.shadow_x);
	obs_data_set_default_int(d, "shadow_y", s.shadow_y);
	obs_data_set_default_int(d, "shadow_blur", s.shadow_blur);
	obs_data_set_default_bool(d, "box", s.box);
	obs_data_set_default_int(d, "box_colour", to_obs(Rgba{0, 0, 0, 255}));
	obs_data_set_default_int(d, "box_opacity", 78);
	obs_data_set_default_int(d, "pad_x", s.pad_x);
	obs_data_set_default_int(d, "pad_y", s.pad_y);
	obs_data_set_default_int(d, "radius", s.radius);
	obs_data_set_default_bool(d, "box_fit", s.box_fits_text);
	obs_data_set_default_int(d, "width", s.width);
	obs_data_set_default_int(d, "rows", s.rows);
	obs_data_set_default_string(d, "effect", "fade");
	obs_data_set_default_string(d, "speed", "normal");
	obs_data_set_default_bool(d, "glide", s.glide);
	obs_data_set_default_int(d, "hide_after", (long long)s.hide_after_s);
	obs_data_set_default_bool(d, "sample", s.sample_text);
}

obs_properties_t *source_properties(obs_source_t *source)
{
	obs_properties_t *props = obs_properties_create();
	add_captions_from(props, source);
	add_text_group(props);
	add_edges_group(props);
	add_box_group(props);
	add_layout_group(props);
	obs_properties_add_text(props, "credits", obs_module_text("Credits"), OBS_TEXT_INFO);
	return props;
}
