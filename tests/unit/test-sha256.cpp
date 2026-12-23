// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of packs/sha256 against FIPS 180-4's examples.
#include "check.h"
#include "packs/sha256.h"

#include <string>

using namespace nc;

int main()
{
	Sha256 a;
	CHECK_EQ(a.hex(), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
	Sha256 b;
	b.update("abc", 3);
	CHECK_EQ(b.hex(), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
	Sha256 c; // a million a's, in uneven pieces
	std::string m(1000000, 'a');
	c.update(m.data(), 333333);
	c.update(m.data() + 333333, m.size() - 333333);
	CHECK_EQ(c.hex(), "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
	CHECK_EQ(sha256_file("/nonexistent/file"), "");
	return check_report("sha256");
}
