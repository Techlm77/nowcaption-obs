// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of engine/tokens (copies of a word on one frame) and engine/steady (beam search text held steady).
#include "check.h"
#include "engine/steady.h"
#include "engine/tokens.h"

using namespace nc;

static std::string u8(const u32 &s)
{
	return to_utf8(s);
}
static u32 U(const char *s)
{
	return from_utf8(s);
}

int main()
{
	// "yes" said once, emitted three times on one frame: the copies go
	std::vector<u32> t = {U(" yes"), U(" yes"), U(" yes"), U(" no")};
	CHECK_EQ(u8(join_tokens(t, {0.08f, 0.16f, 0.16f, 0.32f})), "yes yes no");
	CHECK_EQ(u8(join_tokens(t, {0.08f, 0.16f, 0.24f, 0.32f})), "yes yes yes no");
	// the last word is held back while it may still grow into a copy
	std::vector<u32> p = {U(" pl"), U("us"), U(" p")};
	CHECK_EQ(u8(join_tokens(p, {0.08f, 0.08f, 0.08f})), "plus");
	CHECK_EQ(u8(join_tokens(p, {})), "plus p"); // no times: only joined

	SteadyText s(0.5);
	CHECK_EQ(u8(s.update(U("我 们"), 0.0)), "我 们");
	CHECK_EQ(u8(s.update(U("我 们 看"), 1.0)), "我 们 看");       // 我 们 frozen now
	CHECK_EQ(u8(s.update(U("你 们 看 书"), 1.1)), "我 们 看 书"); // a rewrite of frozen words is not shown
	s.hold(5);                                                    // a line was made of 我 们 看
	CHECK_EQ(u8(s.update(U("你 们 看 报 纸"), 1.2)), "我 们 看 报 纸");
	SteadyText g;
	CHECK_EQ(u8(g.update(U("hello wor"), 0.0)), "hello wor");
	CHECK_EQ(u8(g.update(U("hello world"), 0.1)), "hello world"); // a growing word may still change
	CHECK(realigned(U("a b c"), U("x b c d")) == 5);              // the rewritten text goes on after "c"
	return check_report("tokens-steady");
}
