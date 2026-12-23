// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: where each language's model files are and how it decodes (see models.h).
#include "packs/models.h"

#include "util/files.h"

#include <system_error>

namespace nc {

const char *ENGLISH_BASE_URL = "https://huggingface.co/Techlm77/nowcaption-models/resolve/main/";

const std::vector<ModelDownload> &english_files()
{
	static const std::vector<ModelDownload> files = {
		{"english-v4/encoder.int8.onnx", 112539556,
		 "3346e333cf42a42a48f7bd64c4627a719dbeba77c51eb69ebee2630a113fa943"},
		{"english-v4/decoder.int8.onnx", 3981473,
		 "47b74c5bfa2c66e1ca902055aa8715c8960f85bdc06d934d3c934fbc135969b2"},
		{"english-v4/joiner.int8.onnx", 1421382,
		 "5cd8f63e2b7a184fc13eef3ed7cbc4eb2cca65b0c5511121a3b0a91857fa03e9"},
		{"english-v4/tokens.txt", 11896, "618dc110fc2213886b52e063ff42329bbdf37a266ca7705184090fa5f39f3131"},
		{"english-v4/README.md", 8677, "7e9fdb5ee131e06c5c8731dfcd09a54034cdd773fab416162f15187661f0d8bb"},
		{"english-punctuation/model.int8.onnx", 7490500,
		 "9d611f445fe4a46186080fe161be6059d87d72eb88d3a8cb00c1a06e83a6067e"},
		{"english-punctuation/bpe.vocab", 149430,
		 "e118b7ad88c54db562517df49e1cffd4836d166c34fb190fd311d7f34eb238f5"},
		{"english-punctuation/README.md", 244,
		 "9963c9b161b436463e418f1831dd367557f48a0f031e160d34058ec4ba7a469b"},
	};
	return files;
}

uint64_t english_bytes()
{
	uint64_t n = 0;
	for (auto &f : english_files())
		n += f.bytes;
	return n;
}

bool english_installed(const std::string &models_dir)
{
	for (auto &f : english_files()) {
		std::error_code ec;
		fs::path p = upath(models_dir) / upath(f.path);
		if (!fs::is_regular_file(p, ec) || fs::file_size(p, ec) != f.bytes || ec)
			return false;
	}
	return true;
}

ModelFiles english_model(const std::string &models_dir)
{
	fs::path d = upath(models_dir) / "english-v4";
	ModelFiles m;
	m.encoder = ustr(d / "encoder.int8.onnx");
	m.decoder = ustr(d / "decoder.int8.onnx");
	m.joiner = ustr(d / "joiner.int8.onnx");
	m.tokens = ustr(d / "tokens.txt");
	m.paths = beam_paths("en");
	return m;
}

std::string english_punct_model(const std::string &models_dir)
{
	return ustr(upath(models_dir) / "english-punctuation" / "model.int8.onnx");
}

std::string english_punct_vocab(const std::string &models_dir)
{
	return ustr(upath(models_dir) / "english-punctuation" / "bpe.vocab");
}

int beam_paths(const std::string &language)
{
	return language == "zh" ? 2 : 1;
}

ModelFiles pack_model(const Pack &pack)
{
	fs::path d = upath(pack.folder);
	ModelFiles m;
	m.encoder = ustr(d / "encoder.int8.onnx");
	m.decoder = ustr(d / "decoder.int8.onnx");
	m.joiner = ustr(d / "joiner.int8.onnx");
	m.tokens = ustr(d / "tokens.txt");
	m.paths = beam_paths(pack.language);
	if (pack.language == "zh" && !pack.hotwords.empty()) { // one token per character: cjkchar hotwords
		m.hotwords = ustr(d / upath(pack.hotwords));
		m.hotwords_score = pack.hotwords_score > 0 ? (float)pack.hotwords_score : 0.5f;
	}
	return m;
}

} // namespace nc
