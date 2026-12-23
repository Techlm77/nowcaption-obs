// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the NowCaption caption source, as OBS sees it. Each frame (on OBS's graphics thread) it
// reads the captions of the audio source it is set to (the CaptionFeed its NowCaption filter publishes), draws
// them in its style with CaptionRenderer when they changed or something moves, and shows the image as a
// texture. While nothing is said and OBS is not streaming, recording or sending the virtual camera, it shows a
// sample in its style (or what the filter needs, such as a language to download), so it can be styled live.
#include "obs/plugin.h"

#include "engine/words.h"
#include "outputs/caption-feed.h"
#include "outputs/live.h"
#include "style/render.h"
#include "ui/source-properties.h"

#include <graphics/graphics.h>

#include <QImage>

#include <algorithm>

namespace {

class CaptionSource {
public:
	explicit CaptionSource(obs_source_t *self) : self_(self) {}
	~CaptionSource()
	{
		obs_enter_graphics();
		gs_texture_destroy(texture_);
		obs_leave_graphics();
	}

	void update(obs_data_t *data)
	{
		settings_ = read_source_settings(data);
		renderer_.set_style(settings_.style);
		redraw_ = true;
		sample_.clear();
		sample_text_.clear();
	}

	void tick();
	void render();
	uint32_t width() const { return (uint32_t)renderer_.width(); }
	uint32_t height() const { return (uint32_t)renderer_.height(); }
	obs_source_t *self() const { return self_; }

private:
	const std::vector<ShownWord> *sample(const CaptionSnapshot &snap, bool has_feed);

	obs_source_t *self_;
	SourceSettings settings_;
	CaptionRenderer renderer_;
	WordTracker words_, sample_;
	std::string sample_text_;
	uint64_t feed_version_ = (uint64_t)-1, words_version_ = 0;
	double fade_out_start_ = -1, shown_since_ = -1;
	bool redraw_ = true, moving_ = false, was_empty_ = true;
	QImage image_;
	bool upload_ = false;
	gs_texture_t *texture_ = nullptr;
};

// The sample shown while nothing is said and OBS sends nothing out: the filter's status if it has one to give,
// else a sample sentence in this source's style.
const std::vector<ShownWord> *CaptionSource::sample(const CaptionSnapshot &snap, bool has_feed)
{
	if (!settings_.style.sample_text || live::on_air())
		return nullptr;
	std::string text = !has_feed ? T(settings_.audio_source.empty() ? "Sample.ChooseAudio" : "Sample.NoFilter")
			   : !snap.status.empty() ? snap.status
						  : T("Sample.Text");
	if (text != sample_text_) {
		sample_.clear();
		// Words are split at spaces, and Chinese and Japanese have none: spaced() makes each of their characters a
		// word, as the engine does for live captions, so a long sample wraps into rows instead of running off the
		// sides as one word. The sample is in OBS's language: in Japanese, Latin words run on ("NowCaption：").
		const nc::u32 wide = nc::from_utf8(text);
		const bool cjk = nc::has_cjk(wide);
		const char *locale = obs_get_locale();
		sample_.set_tight(cjk && locale && std::string(locale).rfind("ja", 0) == 0);
		sample_.update(cjk ? nc::to_utf8(nc::spaced(wide)) : text, 0); // appeared long ago: shown at once
		sample_text_ = text;
		redraw_ = true;
	}
	return &sample_.words();
}

void CaptionSource::tick()
{
	double now = now_seconds();
	auto feed = feeds::find(settings_.audio_source);
	CaptionSnapshot snap = feed ? feed->snapshot() : CaptionSnapshot();
	if (feed && !snap.language.empty() && snap.language != renderer_.language()) {
		renderer_.set_language(snap.language);          // Japanese captions take a Japanese font
		if (words_.set_tight(nc::tight(snap.language))) // and run Latin words on ("10月1日")
			words_version_++;
		redraw_ = true;
	}
	if (feed && snap.version != feed_version_) {
		if (words_.update(snap.passage, now)) {
			words_version_++;
			redraw_ = true;
			fade_out_start_ = -1;
		}
		feed_version_ = snap.version;
	}
	// no new words for a while: the captions fade away, and the next words start afresh
	double hide = settings_.style.hide_after_s;
	if (hide > 0 && words_.any_visible() && now - snap.changed >= hide && fade_out_start_ < 0)
		fade_out_start_ = now;
	double opacity = 1.0;
	if (fade_out_start_ >= 0) {
		double p = (now - fade_out_start_) / motion::FADE_OUT_S;
		if (p >= 1) {
			words_.hide_all();
			words_version_++;
			fade_out_start_ = -1;
		} else {
			opacity = 1 - motion::ease_out(p);
		}
		redraw_ = true;
	}
	bool visible = words_.any_visible();
	const std::vector<ShownWord> *shown = visible ? &words_.words() : sample(snap, feed != nullptr);
	uint64_t version = visible ? words_version_ : (1ULL << 63) | std::hash<std::string>()(sample_text_) >> 1;
	bool empty = !shown;
	if (empty != was_empty_) {
		shown_since_ = empty ? -1 : now;
		was_empty_ = empty;
		redraw_ = true;
	}
	if (shown_since_ >= 0 && now - shown_since_ < motion::FADE_IN_S) { // the box fades in
		opacity *= motion::ease_out((now - shown_since_) / motion::FADE_IN_S);
		redraw_ = true;
	}
	if (!redraw_ && !moving_)
		return;
	static const std::vector<ShownWord> none;
	moving_ = renderer_.render(shown ? *shown : none, version, now, opacity, image_);
	redraw_ = false;
	upload_ = true;
}

void CaptionSource::render()
{
	if (upload_ && !image_.isNull()) {
		uint32_t w = (uint32_t)image_.width(), h = (uint32_t)image_.height();
		if (texture_ && (gs_texture_get_width(texture_) != w || gs_texture_get_height(texture_) != h)) {
			gs_texture_destroy(texture_);
			texture_ = nullptr;
		}
		if (!texture_) {
			const uint8_t *data = image_.constBits();
			texture_ = gs_texture_create(w, h, GS_BGRA, 1, &data, GS_DYNAMIC);
		} else {
			gs_texture_set_image(texture_, image_.constBits(), (uint32_t)image_.bytesPerLine(), false);
		}
		upload_ = false;
	}
	if (!texture_)
		return;
	// the image's colours are premultiplied by their alpha
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
	gs_effect_t *effect = obs_get_base_effect(OBS_EFFECT_DEFAULT);
	gs_effect_set_texture(gs_effect_get_param_by_name(effect, "image"), texture_);
	while (gs_effect_loop(effect, "Draw"))
		gs_draw_sprite(texture_, 0, gs_texture_get_width(texture_), gs_texture_get_height(texture_));
	gs_blend_state_pop();
}

const char *source_name(void *)
{
	return obs_module_text("Source.Name");
}

void *source_create(obs_data_t *settings, obs_source_t *source)
{
	CaptionSource *s = new CaptionSource(source);
	s->update(settings);
	return s;
}

void source_destroy(void *data)
{
	delete (CaptionSource *)data;
}

void source_update(void *data, obs_data_t *settings)
{
	((CaptionSource *)data)->update(settings);
}

void source_tick(void *data, float)
{
	((CaptionSource *)data)->tick();
}

void source_render(void *data, gs_effect_t *)
{
	((CaptionSource *)data)->render();
}

uint32_t source_width(void *data)
{
	return ((CaptionSource *)data)->width();
}

uint32_t source_height(void *data)
{
	return ((CaptionSource *)data)->height();
}

obs_properties_t *source_get_properties(void *data)
{
	return source_properties(((CaptionSource *)data)->self());
}

} // namespace

struct obs_source_info nowcaption_source_info = [] {
	struct obs_source_info i = {};
	i.id = NOWCAPTION_SOURCE_ID;
	i.type = OBS_SOURCE_TYPE_INPUT;
	i.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW;
	i.get_name = source_name;
	i.create = source_create;
	i.destroy = source_destroy;
	i.update = source_update;
	i.get_defaults = source_defaults;
	i.video_tick = source_tick;
	i.video_render = source_render;
	i.get_width = source_width;
	i.get_height = source_height;
	i.get_properties = source_get_properties;
	i.icon_type = OBS_ICON_TYPE_TEXT;
	return i;
}();
