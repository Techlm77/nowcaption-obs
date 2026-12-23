// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: captions written into an existing Text source (see text-source.h).
#include "outputs/text-source.h"

#include "outputs/rtl-rows.h"

#include <cstring>

TextSourceOutput::~TextSourceOutput()
{
	obs_weak_source_release(weak_);
}

bool TextSourceOutput::is_text_source(obs_source_t *source)
{
	const char *id = obs_source_get_unversioned_id(source);
	return id && (!strcmp(id, "text_gdiplus") || !strcmp(id, "text_ft2_source"));
}

void TextSourceOutput::configure(const std::string &source_name, const CaptionRows::Options &options)
{
	name_ = source_name;
	rows_.set_options(options);
}

// The source by name, found again when the name changes or it was removed (a weak reference, so the source
// can be deleted while captions run).
obs_source_t *TextSourceOutput::target()
{
	if (name_ != found_name_) {
		obs_weak_source_release(weak_);
		weak_ = nullptr;
		found_name_ = name_;
	}
	obs_source_t *s = weak_ ? obs_weak_source_get_source(weak_) : nullptr;
	if (!s) {
		obs_weak_source_release(weak_);
		weak_ = nullptr;
		s = obs_get_source_by_name(name_.c_str());
		if (s)
			weak_ = obs_source_get_weak_source(s);
	}
	return s;
}

void TextSourceOutput::tick(double now)
{
	if (name_.empty())
		return;
	auto text = rows_.due(now);
	if (!text)
		return;
	obs_source_t *s = target();
	if (!s)
		return;
	if (is_text_source(s)) {
		// right-to-left rows made ready for the kind of source (outputs/rtl-rows.h)
		const char *id = obs_source_get_unversioned_id(s);
		TextSourceKind kind = !strcmp(id, "text_ft2_source") ? TextSourceKind::FreeType2
				      : !strcmp(id, "text_gdiplus")  ? TextSourceKind::GdiPlus
								     : TextSourceKind::Other;
		obs_data_t *d = obs_data_create();
		obs_data_set_string(d, "text", rows_for_text_source(*text, kind).c_str());
		obs_source_update(s, d);
		obs_data_release(d);
	}
	obs_source_release(s);
}
