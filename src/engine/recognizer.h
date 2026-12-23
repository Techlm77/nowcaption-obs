// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the speech model as the Captioner sees it. SherpaRecognizer runs NowCaption's
// streaming transducer through sherpa-onnx's C API; tests can give the Captioner another Recognizer.
#pragma once

#include "engine/text.h"

#include <memory>
#include <string>
#include <vector>

namespace nc {

class Stream {
public:
	virtual ~Stream() = default;
};

class Recognizer {
public:
	virtual ~Recognizer() = default;
	virtual std::unique_ptr<Stream> create_stream() = 0;
	virtual void accept(Stream &s, const float *samples, size_t n) = 0; // 16 kHz
	virtual bool is_ready(Stream &s) = 0;
	virtual void decode(Stream &s) = 0;
	virtual u32 result(Stream &s) = 0; // the tokens joined as tokens.py joins them
	virtual void reset(Stream &s) = 0;
	// Beam search can change words it has already given; the Captioner then holds them steady.
	virtual bool rewrites() const = 0;
};

class Punctuation {
public:
	virtual ~Punctuation() = default;
	// Punctuated and cased text; false if the model failed.
	virtual bool add(const std::string &text, std::string &out) = 0;
};

struct ModelFiles {
	std::string encoder, decoder, joiner, tokens;
	int threads = 1;
	int paths = 1;        // 1: greedy search; more: modified beam search keeping this many paths
	std::string hotwords; // a file of words the beam search favours (Chinese only), or empty
	float hotwords_score = 0.5f;
};

// nullptr and *error set if the model cannot be loaded.
std::unique_ptr<Recognizer> load_recognizer(const ModelFiles &files, std::string *error);
std::unique_ptr<Punctuation> load_punctuation(const std::string &model, const std::string &bpe_vocab,
					      std::string *error);
std::string sherpa_version();

} // namespace nc
