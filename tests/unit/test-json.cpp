// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of util/json: strict reading.
#include "check.h"
#include "util/json.h"

using namespace nc;

int main()
{
	Json j;
	CHECK(parse_json("{\"a\": [1, 2.5, \"x\\u00e9\\ud83d\\ude00\"], \"b\": true, \"c\": null}", j));
	CHECK(j.get("a") && j.get("a")->arr.size() == 3);
	CHECK(j.get("a")->arr[0].is_int() && !j.get("a")->arr[1].is_int());
	CHECK_EQ(j.get("a")->arr[2].str, "xé😀");
	CHECK(j.get("b")->b && j.get("c")->type == Json::Null);
	CHECK(!parse_json("{\"a\": 1,}", j));
	CHECK(!parse_json("[1] x", j));
	CHECK(!parse_json("\"\x01\"", j));
	CHECK(!parse_json("01", j) || j.num == 0);
	std::string deep(100, '[');
	CHECK(!parse_json(deep + std::string(100, ']'), j)); // too deep
	CHECK_EQ(json_quote("a\"b\n"), "\"a\\\"b\\n\"");
	return check_report("json");
}
