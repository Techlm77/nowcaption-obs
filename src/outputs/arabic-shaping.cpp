// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: Arabic-script letters in their joined forms (see arabic-shaping.h).
#include "outputs/arabic-shaping.h"

#include "outputs/arabic-forms.h"

#include <algorithm>
#include <iterator>
#include <vector>

namespace arabic {

namespace {

enum class Join { None, Right, Dual, Causing, Mark };

const auto *forms_of(char32_t c)
{
	auto it = std::lower_bound(std::begin(ARABIC_FORMS), std::end(ARABIC_FORMS), c,
				   [](const auto &f, char32_t v) { return f.letter < v; });
	return it != std::end(ARABIC_FORMS) && it->letter == c ? &*it : nullptr;
}

Join join_of(char32_t c)
{
	if (c == 0x0640 || c == 0x200D) // tatweel, zero-width joiner
		return Join::Causing;
	if (is_mark(c))
		return Join::Mark;
	const auto *f = forms_of(c);
	if (!f)
		return Join::None;
	return f->first || f->middle ? Join::Dual : f->last ? Join::Right : Join::None;
}

} // namespace

bool is_mark(char32_t c)
{
	for (const auto &r : ARABIC_MARKS_RANGES)
		if (c >= r.first && c <= r.last)
			return true;
	return false;
}

std::u32string shape(const std::u32string &text)
{
	size_t n = text.size();
	std::vector<Join> join(n);
	for (size_t i = 0; i < n; i++)
		join[i] = join_of(text[i]);
	// the letter before or after i, across marks (npos: none)
	auto before = [&](size_t i) {
		while (i-- > 0)
			if (join[i] != Join::Mark)
				return i;
		return std::u32string::npos;
	};
	auto after = [&](size_t i) {
		while (++i < n)
			if (join[i] != Join::Mark)
				return i;
		return std::u32string::npos;
	};
	auto joins_next = [&](size_t i) {
		return i != std::u32string::npos && (join[i] == Join::Dual || join[i] == Join::Causing);
	};
	std::u32string out;
	out.reserve(n);
	for (size_t i = 0; i < n; i++) {
		char32_t c = text[i];
		if (join[i] != Join::Dual && join[i] != Join::Right) {
			out += c;
			continue;
		}
		bool from_before = joins_next(before(i));
		if (c == 0x0644 && i + 1 < n) { // lam and alef: one ligature, which ends the run
			const auto *la = std::find_if(std::begin(LAM_ALEF), std::end(LAM_ALEF),
						      [&](const auto &l) { return l.alef == text[i + 1]; });
			if (la != std::end(LAM_ALEF)) {
				out += from_before ? la->last : la->isolated;
				i++;
				continue;
			}
		}
		size_t next = after(i);
		bool to_after = join[i] == Join::Dual && next != std::u32string::npos &&
				(join[next] == Join::Dual || join[next] == Join::Right || join[next] == Join::Causing);
		const auto *f = forms_of(c);
		char32_t form = from_before && to_after ? (f->middle ? f->middle : f->last)
				: from_before           ? f->last
				: to_after              ? f->first
							: f->isolated;
		out += form ? form : c;
	}
	return out;
}

} // namespace arabic
