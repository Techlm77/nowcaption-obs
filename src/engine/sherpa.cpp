// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: NowCaption's streaming transducer and the English punctuation model through
// sherpa-onnx's C API, set up as the desktop app's engine/models.py sets them up.
#include "engine/recognizer.h"
#include "engine/tokens.h"
#include "platform/platform.h"

#include <sherpa-onnx/c-api/c-api.h>

#include <cstring>

namespace nc {

// sherpa-onnx opens model files by narrow path, which Windows reads in the ANSI code page.
static std::string library_path(const std::string &path)
{
	return platform::narrow_path(path);
}

class SherpaStream : public Stream {
public:
	explicit SherpaStream(const SherpaOnnxOnlineStream *s) : s_(s) {}
	~SherpaStream() override { SherpaOnnxDestroyOnlineStream(s_); }
	const SherpaOnnxOnlineStream *get() const { return s_; }

private:
	const SherpaOnnxOnlineStream *s_;
};

class SherpaRecognizer : public Recognizer {
public:
	SherpaRecognizer(const SherpaOnnxOnlineRecognizer *r, bool rewrites) : r_(r), rewrites_(rewrites) {}
	~SherpaRecognizer() override { SherpaOnnxDestroyOnlineRecognizer(r_); }

	std::unique_ptr<Stream> create_stream() override
	{
		const SherpaOnnxOnlineStream *s = SherpaOnnxCreateOnlineStream(r_);
		// As the app's Recognizer.create_stream: sherpa-onnx 2.0.2 and later drop a mark a result starts
		// with unless the stream keeps it; 2.0.1 ignores the option.
		SherpaOnnxOnlineStreamSetOption(s, "keep_leading_punct", "1");
		return std::make_unique<SherpaStream>(s);
	}
	void accept(Stream &s, const float *samples, size_t n) override
	{
		SherpaOnnxOnlineStreamAcceptWaveform(get(s), 16000, samples, (int32_t)n);
	}
	bool is_ready(Stream &s) override { return SherpaOnnxIsOnlineStreamReady(r_, get(s)) != 0; }
	void decode(Stream &s) override { SherpaOnnxDecodeOnlineStream(r_, get(s)); }
	u32 result(Stream &s) override
	{
		const SherpaOnnxOnlineRecognizerResult *r = SherpaOnnxGetOnlineStreamResult(r_, get(s));
		if (!r)
			return U"";
		std::vector<u32> tokens;
		std::vector<float> times;
		tokens.reserve((size_t)r->count);
		for (int32_t i = 0; i < r->count; i++)
			tokens.push_back(from_utf8(r->tokens_arr[i]));
		if (r->timestamps)
			times.assign(r->timestamps, r->timestamps + r->count);
		SherpaOnnxDestroyOnlineRecognizerResult(r);
		return join_tokens(tokens, times);
	}
	void reset(Stream &s) override { SherpaOnnxOnlineStreamReset(r_, get(s)); }
	bool rewrites() const override { return rewrites_; }

private:
	static const SherpaOnnxOnlineStream *get(Stream &s) { return static_cast<SherpaStream &>(s).get(); }
	const SherpaOnnxOnlineRecognizer *r_;
	bool rewrites_;
};

std::unique_ptr<Recognizer> load_recognizer(const ModelFiles &files, std::string *error)
{
	std::string encoder = library_path(files.encoder), decoder = library_path(files.decoder),
		    joiner = library_path(files.joiner), tokens = library_path(files.tokens),
		    hotwords = library_path(files.hotwords);
	SherpaOnnxOnlineRecognizerConfig c;
	memset(&c, 0, sizeof(c));
	c.feat_config.sample_rate = 16000;
	c.feat_config.feature_dim = 80;
	c.model_config.transducer.encoder = encoder.c_str();
	c.model_config.transducer.decoder = decoder.c_str();
	c.model_config.transducer.joiner = joiner.c_str();
	c.model_config.tokens = tokens.c_str();
	c.model_config.num_threads = files.threads > 0 ? files.threads : 1;
	c.model_config.provider = "cpu";
	if (files.paths > 1) {
		c.decoding_method = "modified_beam_search";
		c.max_active_paths = files.paths;
		if (!files.hotwords.empty()) {
			c.hotwords_file = hotwords.c_str();
			c.hotwords_score = files.hotwords_score;
			c.model_config.modeling_unit = "cjkchar";
		}
	} else {
		c.decoding_method = "greedy_search";
	}
	const SherpaOnnxOnlineRecognizer *r = SherpaOnnxCreateOnlineRecognizer(&c);
	if (!r) {
		if (error)
			*error = "the speech model could not be loaded";
		return nullptr;
	}
	return std::make_unique<SherpaRecognizer>(r, files.paths > 1);
}

class SherpaPunctuation : public Punctuation {
public:
	explicit SherpaPunctuation(const SherpaOnnxOnlinePunctuation *p) : p_(p) {}
	~SherpaPunctuation() override { SherpaOnnxDestroyOnlinePunctuation(p_); }
	bool add(const std::string &text, std::string &out) override
	{
		const char *s = SherpaOnnxOnlinePunctuationAddPunct(p_, text.c_str());
		if (!s)
			return false;
		out = s;
		SherpaOnnxOnlinePunctuationFreeText(s);
		return true;
	}

private:
	const SherpaOnnxOnlinePunctuation *p_;
};

std::unique_ptr<Punctuation> load_punctuation(const std::string &model, const std::string &bpe_vocab,
					      std::string *error)
{
	std::string m = library_path(model), v = library_path(bpe_vocab);
	SherpaOnnxOnlinePunctuationConfig c;
	memset(&c, 0, sizeof(c));
	c.model.cnn_bilstm = m.c_str();
	c.model.bpe_vocab = v.c_str();
	c.model.num_threads = 1;
	c.model.provider = "cpu";
	const SherpaOnnxOnlinePunctuation *p = SherpaOnnxCreateOnlinePunctuation(&c);
	if (!p) {
		if (error)
			*error = "the punctuation model could not be loaded";
		return nullptr;
	}
	return std::make_unique<SherpaPunctuation>(p);
}

std::string sherpa_version()
{
	return SherpaOnnxGetVersionStr();
}

} // namespace nc
