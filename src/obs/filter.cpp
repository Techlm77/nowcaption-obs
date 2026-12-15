// NowCaption for OBS: the NowCaption audio filter, as OBS sees it. It joins the parts: OBS's audio thread puts
// the sound into an InputBuffer (and passes it on unchanged); a CaptionWorker captions it on its own thread;
// what it hears goes to the outputs: the CaptionFeed that caption sources show, a Text source, the stream's
// own captions and a subtitle file beside each recording.
#include "obs/plugin.h"

#include "audio/caption-worker.h"
#include "outputs/caption-feed.h"
#include "outputs/live.h"
#include "outputs/srt.h"
#include "outputs/stream-captions.h"
#include "outputs/text-source.h"
#include "packs/languages.h"
#include "ui/filter-properties.h"
#include "ui/status-text.h"
#include "util/files.h"

#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>

namespace {

class Filter : public CaptionSink, public live::RecordingListener {
public:
	explicit Filter(obs_source_t *self)
		: self_(self),
		  feed_(std::make_shared<CaptionFeed>()),
		  worker_(Languages::get(), *this, input_, make_obs_resampler, now_seconds)
	{
	}

	void start()
	{
		live::add_recording_listener(this);
		worker_.start();
	}

	void stop()
	{
		live::remove_recording_listener(this);
		worker_.stop();
		if (!published_.empty())
			feeds::withdraw(published_, feed_.get());
	}

	void update(obs_data_t *data)
	{
		FilterSettings s = read_filter_settings(data);
		{
			std::lock_guard<std::mutex> lock(m_);
			settings_ = s;
			settings_changed_ = true;
		}
		worker_.set_language(s.language);
	}

	void audio(const struct obs_audio_data *a)
	{
		const float *planes[MAX_AV_PLANES];
		size_t channels = audio_output_get_channels(obs_get_audio());
		for (size_t c = 0; c < MAX_AV_PLANES; c++)
			planes[c] = c < channels ? (const float *)a->data[c] : nullptr;
		input_.push(planes, std::min<size_t>(channels, MAX_AV_PLANES), a->frames,
			    audio_output_get_sample_rate(obs_get_audio()), now_seconds());
	}

	std::string status()
	{
		std::lock_guard<std::mutex> lock(m_);
		return status_;
	}

	obs_source_t *self() const { return self_; }

	// CaptionSink: on the worker's thread
	void on_passage(const std::string &passage, double now) override
	{
		feed_->set_passage(passage, now);
		text_.passage(passage, now);
		stream_.passage(passage, now);
	}

	void on_line(double start, const std::string &text) override { srt_.line(start, text); }

	void on_status(WorkerStatus status, const std::string &language) override
	{
		std::string text = worker_status_text(status, Languages::get().title(language));
		{
			std::lock_guard<std::mutex> lock(m_);
			status_ = text;
			language_ = language;
		}
		feed_->set_status(text);
		if (status == WorkerStatus::Ready)
			blog(LOG_INFO, "[nowcaption] '%s': captioning in %s", obs_source_get_name(self_),
			     Languages::get().title(language).c_str());
		filters_refresh_properties();
	}

	void on_tick(double now) override
	{
		if (now - last_publish_ > 0.5)
			publish();
		FilterSettings s;
		bool changed;
		{
			std::lock_guard<std::mutex> lock(m_);
			s = settings_;
			changed = settings_changed_;
			settings_changed_ = false;
		}
		if (changed) {
			CaptionRows::Options o;
			o.rows = s.text_rows;
			o.columns = s.text_columns;
			o.uppercase = s.text_uppercase;
			o.clear_after_s = s.clear_after_s;
			text_.configure(s.text_source, o);
			stream_.configure(s.stream_captions, s.language, s.clear_after_s);
			subtitle_files_ = s.subtitle_files;
		}
		text_.tick(now);
		stream_.tick(now);
		if (worker_.skipped_sound() && !warned_) {
			blog(LOG_WARNING, "[nowcaption] '%s': the computer could not keep up; some sound was skipped",
			     obs_source_get_name(self_));
			warned_ = true;
		}
	}

	// RecordingListener: on OBS's UI thread
	void recording_started(double at) override { srt_.started(at); }

	void recording_stopped(const std::string &path, double at) override
	{
		double started = -1;
		auto lines = std::make_shared<std::vector<TimedLine>>(srt_.stopped(&started));
		if (!subtitle_files_ || path.empty() || started < 0)
			return;
		// the lines still live are on the worker's thread: add them there, then write the file
		worker_.post([this, lines, path, started, at](nc::Captioner *c) {
			if (c) {
				c->caption_text();
				for (auto &p : c->pending_lines())
					lines->push_back({p.first, nc::to_utf8(p.second)});
			}
			std::string language;
			{
				std::lock_guard<std::mutex> lock(m_);
				language = language_;
			}
			std::string srt = format_srt(*lines, started, at);
			if (srt.empty())
				return;
			std::string out = srt_path(path, language, obs_source_get_name(self_));
			bool ok = nc::write_file_replace(out, srt);
			blog(ok ? LOG_INFO : LOG_WARNING, "[nowcaption] %s %s",
			     ok ? "subtitles saved:" : "could not save", out.c_str());
		});
	}

private:
	// The feed is published under the audio source's UUID, which caption sources look for.
	void publish()
	{
		last_publish_ = now_seconds();
		obs_source_t *parent = obs_filter_get_parent(self_);
		std::string uuid = parent ? obs_source_get_uuid(parent) : "";
		if (parent) {
			std::lock_guard<std::mutex> lock(m_);
			feed_->set_info(language_, obs_source_get_name(parent));
		}
		if (uuid == published_)
			return;
		if (!published_.empty())
			feeds::withdraw(published_, feed_.get());
		published_ = uuid;
		if (!uuid.empty())
			feeds::publish(uuid, feed_);
	}

	obs_source_t *self_;
	std::shared_ptr<CaptionFeed> feed_;
	InputBuffer input_;
	CaptionWorker worker_;
	std::mutex m_;
	FilterSettings settings_;
	bool settings_changed_ = true;
	std::string status_, language_;
	// the worker's thread only
	TextSourceOutput text_;
	StreamCaptionsOutput stream_;
	SrtCollector srt_;
	std::string published_;
	double last_publish_ = 0;
	bool warned_ = false;
	std::atomic<bool> subtitle_files_{true};
};

const char *filter_name(void *)
{
	return obs_module_text("Filter.Name");
}

void *filter_create(obs_data_t *settings, obs_source_t *source)
{
	keep_filter_language(settings);
	Filter *f = new Filter(source);
	f->update(settings);
	filters_add(source);
	f->start();
	return f;
}

void filter_destroy(void *data)
{
	Filter *f = (Filter *)data;
	filters_remove(f->self());
	f->stop();
	delete f;
}

void filter_update(void *data, obs_data_t *settings)
{
	((Filter *)data)->update(settings);
}

struct obs_audio_data *filter_audio(void *data, struct obs_audio_data *audio)
{
	((Filter *)data)->audio(audio);
	return audio;
}

obs_properties_t *filter_get_properties(void *data)
{
	Filter *f = (Filter *)data;
	return filter_properties(f->self(), [f] { return f->status(); });
}

} // namespace

struct obs_source_info nowcaption_filter_info = [] {
	struct obs_source_info i = {};
	i.id = NOWCAPTION_FILTER_ID;
	i.type = OBS_SOURCE_TYPE_FILTER;
	i.output_flags = OBS_SOURCE_AUDIO;
	i.get_name = filter_name;
	i.create = filter_create;
	i.destroy = filter_destroy;
	i.update = filter_update;
	i.get_defaults = filter_defaults;
	i.get_properties = filter_get_properties;
	i.filter_audio = filter_audio;
	return i;
}();
