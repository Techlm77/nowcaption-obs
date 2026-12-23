// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: where a caption worker gets a language's models from (packs::Languages in the plugin, a
// fake in tests).
#pragma once

#include "engine/recognizer.h"

#include <cstdint>
#include <memory>
#include <string>

struct LoadedModels {
	std::unique_ptr<nc::Recognizer> recognizer;
	std::unique_ptr<nc::Punctuation> punctuation; // English only; none for a pack
	bool cased = false;                           // the model writes its own capitals and punctuation
};

class ModelSource {
public:
	virtual ~ModelSource() = default;
	virtual bool installed(const std::string &language) = 0;
	virtual bool load(const std::string &language, LoadedModels &out, std::string *error) = 0;
	virtual uint64_t generation() = 0; // grows when a language has been installed
};
