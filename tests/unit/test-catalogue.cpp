// Tests of packs/catalogue, packs/manifest, packs/names, packs/models and packs/locale-language: what a
// catalogue or a manifest may say, and what the plugin makes of it.
#include "check.h"
#include "packs/catalogue.h"
#include "packs/locale-language.h"
#include "packs/manifest.h"
#include "packs/models.h"
#include "packs/names.h"
#include "util/files.h"

#include <string>
#include <vector>

using namespace nc;

static std::string manifest(const std::string &id, const std::string &extra = "")
{
	std::string sha(64, 'a');
	std::string files;
	for (const char *f : {"tokens.txt", "encoder.int8.onnx", "decoder.int8.onnx", "joiner.int8.onnx"})
		files += std::string(files.empty() ? "" : ",") + "{\"name\": \"" + f +
			 "\", \"bytes\": 1, \"sha256\": \"" + sha + "\"}";
	std::string lang = id.substr(11, 2);
	return "{\"id\": \"" + id + "\", \"language\": \"" + lang +
	       "\", \"version\": 1, \"language_name\": \"Test\","
	       " \"writes\": \"words with capitals and punctuation\", \"files\": [" +
	       files + "]" + extra + "}";
}

int main()
{
	// The default caption language follows OBS's own language when NowCaption has it.
	const std::vector<std::string> offered{"en", "es", "zh", "pt", "de", "fa"};
	CHECK(speech_language_for("es-ES", offered) == "es");
	CHECK(speech_language_for("zh-CN", offered) == "zh");
	CHECK(speech_language_for("zh-TW", offered) == "zh");
	CHECK(speech_language_for("pt-BR", offered) == "pt");
	CHECK(speech_language_for("de_DE", offered) == "de");
	CHECK(speech_language_for("en-GB", offered) == "en");
	CHECK(speech_language_for("ja-JP", offered) == "en"); // not offered yet
	CHECK(speech_language_for("", offered) == "en");
	CHECK(speech_language_for("x1-YY", offered) == "en");
	CHECK(speech_language_for("ES-es", offered) == "es");
	CHECK(speech_language_for("fa-IR", offered) == "fa");

	// the catalogue that comes with the plugin (format 3, with the languages written right to left): English is
	// built in, these 20 are packs
	std::string data, err;
	CHECK(read_file("data/languages.json", data, 1 << 20));
	Catalogue c;
	CHECK(parse_catalogue(data, c, &err));
	CHECK(c.offers.size() == 20);
	CHECK(c.offers.count("zh") && c.offers["zh"].id == "nowcaption-zh-v3");
	CHECK(c.offers.count("fa") && c.offers["fa"].id == "nowcaption-fa-v1");
	CHECK_EQ(language_title(c.offers["fa"].name, c.offers["fa"].native), "Persian (فارسی)");
	CHECK_EQ(language_title("Chinese (Mandarin)", "普通话"), "Chinese (普通话)");
	CHECK_EQ(language_title("French", "Français"), "French (Français)");
	CHECK(parse_catalogue("{\"catalogue\": 2, \"packs\": []}", c, &err));  // an older format
	CHECK(!parse_catalogue("{\"catalogue\": 4, \"packs\": []}", c, &err)); // a newer one
	CHECK(!parse_catalogue("[]", c, &err));
	// a bad entry is left out, the others kept: never a file name with a path in it
	std::string bad = "{\"catalogue\": 2, \"packs\": [{\"id\": \"nowcaption-xx-v1\", \"language\": \"xx\","
			  " \"version\": 1, \"file\": \"../evil.tar.gz\", \"bytes\": 1, \"unpacked_bytes\": 1,"
			  " \"sha256\": \"" +
			  std::string(64, 'a') + "\", \"name\": \"X\"}]}";
	CHECK(parse_catalogue(bad, c, &err) && c.offers.empty());

	CHECK(valid_file_name("encoder.int8.onnx"));
	CHECK(!valid_file_name("../x") && !valid_file_name(".hidden") && !valid_file_name("a/b") &&
	      !valid_file_name(""));
	CHECK(valid_pack_id("nowcaption-zh-v3"));
	CHECK(!valid_pack_id("nowcaption-zh-v") && !valid_pack_id("nowcaption-ZH-v3") && !valid_pack_id("x-zh-v3"));

	Pack p;
	CHECK(parse_manifest(manifest("nowcaption-xx-v1"), "nowcaption-xx-v1", p, &err));
	CHECK(p.cased() && p.files.size() == 4 && p.hotwords.empty());
	CHECK(!parse_manifest(manifest("nowcaption-xx-v1"), "nowcaption-yy-v1", p, &err)); // another pack's
	std::string hw =
		manifest("nowcaption-zh-v1", ", \"decoding\": {\"hotwords\": \"tokens.txt\", \"hotwords_score\": 0.7}");
	CHECK(parse_manifest(hw, "nowcaption-zh-v1", p, &err) && p.hotwords == "tokens.txt" && p.hotwords_score == 0.7);
	std::string unlisted = manifest("nowcaption-zh-v1", ", \"decoding\": {\"hotwords\": \"other.txt\"}");
	CHECK(parse_manifest(unlisted, "nowcaption-zh-v1", p, &err) && p.hotwords.empty()); // only a listed file
	CHECK(!parse_manifest("{\"id\": \"nowcaption-xx-v1\"}", "nowcaption-xx-v1", p, &err));

	// how each language decodes (the desktop app's models.py)
	CHECK(beam_paths("zh") == 2 && beam_paths("en") == 1 && beam_paths("es") == 1);
	p.folder = "/x/nowcaption-zh-v1";
	p.language = "zh";
	p.hotwords = "hotwords.txt";
	p.hotwords_score = 0.7;
	ModelFiles m = pack_model(p);
	CHECK(m.paths == 2 && !m.hotwords.empty() && m.hotwords_score > 0.69f && m.hotwords_score < 0.71f);
	CHECK(english_bytes() > 120000000 && !english_installed("/nonexistent"));
	return check_report("catalogue");
}
