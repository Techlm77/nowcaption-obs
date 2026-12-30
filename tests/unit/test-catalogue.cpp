// SPDX-License-Identifier: GPL-2.0-or-later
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
	const std::vector<std::string> offered{"en", "es", "zh", "pt", "de", "fa", "ja", "ar", "id", "bg", "vi"};
	CHECK(speech_language_for("es-ES", offered) == "es");
	CHECK(speech_language_for("zh-CN", offered) == "zh");
	CHECK(speech_language_for("zh-TW", offered) == "zh");
	CHECK(speech_language_for("pt-BR", offered) == "pt");
	CHECK(speech_language_for("de_DE", offered) == "de");
	CHECK(speech_language_for("en-GB", offered) == "en");
	CHECK(speech_language_for("ja-JP", offered) == "ja");
	CHECK(speech_language_for("ko-KR", offered) == "en"); // not offered yet
	CHECK(speech_language_for("", offered) == "en");
	CHECK(speech_language_for("x1-YY", offered) == "en");
	CHECK(speech_language_for("ES-es", offered) == "es");
	CHECK(speech_language_for("fa-IR", offered) == "fa");
	CHECK(speech_language_for("ar-SA", offered) == "ar"); // OBS in Arabic
	CHECK(speech_language_for("id-ID", offered) == "id"); // OBS in Indonesian
	CHECK(speech_language_for("bg-BG", offered) == "bg"); // OBS in Bulgarian
	CHECK(speech_language_for("vi-VN", offered) == "vi"); // OBS in Vietnamese

	// the catalogue that comes with the plugin (format 5: with the languages written right to left, and Japanese):
	// English is built in, these 29 are packs (Hindi's, Arabic's, Indonesian's, Bulgarian's, Lithuanian's and
	// Vietnamese's among them)
	std::string data, err;
	CHECK(read_file("data/languages.json", data, 1 << 20));
	Catalogue c;
	CHECK(parse_catalogue(data, c, &err));
	CHECK(c.offers.size() == 29);
	CHECK(c.offers.count("hi") && c.offers["hi"].id == "nowcaption-hi-v1");
	CHECK(c.offers.count("ar") && c.offers["ar"].id == "nowcaption-ar-v1" && c.offers["ar"].wer_youtube > 0);
	CHECK_EQ(language_title(c.offers["ar"].name, c.offers["ar"].native), "Arabic (العربية)");
	CHECK(c.offers.count("id") && c.offers["id"].id == "nowcaption-id-v1" && c.offers["id"].wer_youtube > 0);
	CHECK_EQ(language_title(c.offers["id"].name, c.offers["id"].native), "Indonesian (Bahasa Indonesia)");
	CHECK(c.offers.count("bg") && c.offers["bg"].id == "nowcaption-bg-v1" && c.offers["bg"].wer_youtube > 0);
	CHECK_EQ(language_title(c.offers["bg"].name, c.offers["bg"].native), "Bulgarian (Български)");
	CHECK(c.offers.count("lt") && c.offers["lt"].id == "nowcaption-lt-v1" && c.offers["lt"].wer_youtube > 0);
	CHECK_EQ(language_title(c.offers["lt"].name, c.offers["lt"].native), "Lithuanian (Lietuvių)");
	CHECK(c.offers.count("vi") && c.offers["vi"].id == "nowcaption-vi-v1" && c.offers["vi"].wer_youtube > 0);
	CHECK_EQ(language_title(c.offers["vi"].name, c.offers["vi"].native), "Vietnamese (Tiếng Việt)");
	CHECK_EQ(language_title(c.offers["hi"].name, c.offers["hi"].native), "Hindi (हिन्दी)");
	CHECK(c.offers.count("zh") && c.offers["zh"].id == "nowcaption-zh-v3");
	CHECK(c.offers.count("fa") && c.offers["fa"].id == "nowcaption-fa-v1");
	CHECK_EQ(language_title(c.offers["fa"].name, c.offers["fa"].native), "Persian (فارسی)");
	CHECK(c.offers.count("ja") && c.offers["ja"].id == "nowcaption-ja-v1" && c.offers["ja"].cer_youtube > 0);
	CHECK_EQ(language_title(c.offers["ja"].name, c.offers["ja"].native), "Japanese (日本語)");
	CHECK_EQ(language_title("Chinese (Mandarin)", "普通话"), "Chinese (普通话)");
	CHECK_EQ(language_title("French", "Français"), "French (Français)");
	for (int older = 1; older <= 4; older++) // older formats are still read
		CHECK(parse_catalogue("{\"catalogue\": " + std::to_string(older) + ", \"packs\": []}", c, &err));
	CHECK(!parse_catalogue("{\"catalogue\": 6, \"packs\": []}", c, &err)); // a newer one
	CHECK(err.find("newer NowCaption for OBS") != std::string::npos);
	// Format 5 (0.1.10): Hindi needs the Devanagari font 0.1.10 brings (Debian and openSUSE have none), so only
	// versions that have it read the list with Hindi; 0.1.3 to 0.1.9 read languages-4.json, without it (the app's
	// test_hindi_needs_format_5)
	{
		std::string hindi =
			"{\"catalogue\": 5, \"packs\": [{\"id\": \"nowcaption-hi-v1\", \"language\": \"hi\","
			" \"version\": 1, \"file\": \"nowcaption-hi-v1.tar.gz\", \"bytes\": 1, \"unpacked_bytes\": 1,"
			" \"sha256\": \"" +
			std::string(64, 'a') + "\", \"name\": \"Hindi\", \"native\": \"हिन्दी\"}]}";
		Catalogue h;
		CHECK(parse_catalogue(hindi, h, &err) && h.offers.count("hi"));
		CHECK_EQ(language_title(h.offers["hi"].name, h.offers["hi"].native), "Hindi (हिन्दी)");
		CHECK_EQ(h.offers["hi"].file, "nowcaption-hi-v1.tar.gz");
		const std::string five = "\"catalogue\": 5";
		std::string six = hindi;
		six.replace(six.find(five), five.size(), "\"catalogue\": 6");
		CHECK(!parse_catalogue(six, h, &err) && err.find("newer NowCaption for OBS") != std::string::npos);
	}
	// Arabic is written right to left in the Arabic script, as Persian is, and needs nothing that came after it: it is
	// listed from format 3 on (the desktop app's make-language-packs.py), so every version from 0.1.1 offers it
	{
		std::string arabic =
			"{\"catalogue\": 3, \"packs\": [{\"id\": \"nowcaption-ar-v1\", \"language\": \"ar\","
			" \"version\": 1, \"file\": \"nowcaption-ar-v1.tar.gz\", \"bytes\": 1, \"unpacked_bytes\": 1,"
			" \"sha256\": \"" +
			std::string(64, 'a') + "\", \"name\": \"Arabic\", \"native\": \"العربية\"}]}";
		Catalogue a;
		CHECK(parse_catalogue(arabic, a, &err) && a.offers.count("ar"));
		CHECK_EQ(language_title(a.offers["ar"].name, a.offers["ar"].native), "Arabic (العربية)");
		CHECK_EQ(a.offers["ar"].id, "nowcaption-ar-v1");
	}
	// a format 3 list (what 0.1.1 and 0.1.2 read) has everything but Japanese and Hindi (Arabic, Persian and Hebrew
	// among them, as in the release's languages-3.json), and is read as before
	std::string three = data;
	bool cut = true;
	for (const char *id : {"nowcaption-ja-v1", "nowcaption-hi-v1"}) {
		size_t at = three.find(std::string("  {\n   \"id\": \"") + id + "\"");
		cut = cut && at != std::string::npos;
		if (at != std::string::npos)
			three.erase(at, three.find("  {", at + 3) - at);
	}
	CHECK(cut);
	if (cut) {
		const std::string five = "\"catalogue\": 5";
		three.replace(three.find(five), five.size(), "\"catalogue\": 3");
		CHECK(parse_catalogue(three, c, &err));
		CHECK(c.offers.size() == 27 && !c.offers.count("ja") && !c.offers.count("hi") && c.offers.count("id") &&
		      c.offers.count("bg") && c.offers.count("lt") && c.offers.count("vi"));
		CHECK(c.offers.count("ar") && c.offers.count("fa") && c.offers.count("he"));
	}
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
	CHECK(beam_paths("ja") == 1); // Japanese: greedy, no word list
	CHECK(parse_manifest(manifest("nowcaption-ja-v1"), "nowcaption-ja-v1", p, &err) && p.hotwords.empty());
	p.folder = "/x/nowcaption-ja-v1";
	p.language = "ja";
	ModelFiles ja_model = pack_model(p);
	CHECK(ja_model.paths == 1 && ja_model.hotwords.empty());
	p.folder = "/x/nowcaption-zh-v1";
	p.language = "zh";
	p.hotwords = "hotwords.txt";
	p.hotwords_score = 0.7;
	ModelFiles m = pack_model(p);
	CHECK(m.paths == 2 && !m.hotwords.empty() && m.hotwords_score > 0.69f && m.hotwords_score < 0.71f);
	CHECK(english_bytes() > 120000000 && !english_installed("/nonexistent"));
	return check_report("catalogue");
}
