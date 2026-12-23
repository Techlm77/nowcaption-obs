// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: each language's model files and how it decodes. English is NowCaption's own model with
// the English punctuation model: the same files as the desktop app's (its models-v4 release and
// sherpa-onnx's punctuation-models release), downloaded from NowCaption's Hugging Face repository, where they
// are kept as plain files. Chinese decodes with beam search keeping 2 paths and its pack's word list; the others
// greedily (the desktop app's models.py).
#pragma once

#include "engine/recognizer.h"
#include "packs/manifest.h"

#include <cstdint>
#include <string>
#include <vector>

namespace nc {

struct ModelDownload {
	std::string path; // relative to the models folder, also its place in the repository
	uint64_t bytes;
	std::string sha256;
};
extern const char *ENGLISH_BASE_URL;
const std::vector<ModelDownload> &english_files();
uint64_t english_bytes();
bool english_installed(const std::string &models_dir);
ModelFiles english_model(const std::string &models_dir);
std::string english_punct_model(const std::string &models_dir);
std::string english_punct_vocab(const std::string &models_dir);

int beam_paths(const std::string &language);
ModelFiles pack_model(const Pack &pack);

} // namespace nc
