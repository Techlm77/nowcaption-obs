// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of audio/output-gate and the cuts of audio/input-buffer: only the sound OBS puts out reaches the worker,
// bit for bit as it did before there was a gate, and the sound is cut where the source was muted. (What OBS decides,
// and when, is tested on OBS's own library: tests/obs-filter.)
#include "check.h"
#include "audio/output-gate.h"

#include <atomic>
#include <cstring>
#include <random>
#include <thread>

// The sound of a packet and OBS's decision on it, as OBS's audio thread brings them.
static void packet(OutputGate &gate, const std::vector<float> &sound, bool output, uint32_t rate = 48000)
{
	const float *planes[1] = {sound.data()};
	gate.heard(planes, 1, sound.size(), rate);
	gate.decided(output, 1.0);
}

static std::vector<float> level(float v, size_t n = 480)
{
	return std::vector<float>(n, v);
}

int main()
{
	{ // never muted: the worker gets exactly what it got without the gate, whatever the packets and channels are
		std::mt19937 random(1);
		std::uniform_real_distribution<float> sample(-1.0f, 1.0f);
		InputBuffer plain, gated;
		OutputGate gate(gated);
		for (int i = 0; i < 600; i++) {
			size_t frames = 1 + random() % 1100, channels = 1 + i / 100 % 3;
			std::vector<std::vector<float>> sound(channels, std::vector<float>(frames));
			for (auto &c : sound)
				for (float &v : c)
					v = random() % 50 ? sample(random) : -0.0f;
			const float *planes[4] = {};
			for (size_t c = 0; c < channels; c++)
				planes[c] = i % 7 == 3 && c == 1 ? nullptr : sound[c].data(); // a channel not there
			plain.push(planes, 4 - (size_t)(i % 2), frames, 48000, i);
			gate.heard(planes, 4 - (size_t)(i % 2), frames, 48000);
			gate.decided(true, i);
			if (i % 5)
				continue;
			InputBuffer::Taken a = plain.take(0), b = gated.take(0);
			CHECK(a.samples.size() == b.samples.size() &&
			      !memcmp(a.samples.data(), b.samples.data(), a.samples.size() * sizeof(float)));
			CHECK(a.rate == b.rate && a.last_push == b.last_push && !a.dropped && !b.dropped && !b.cut);
		}
	}
	{ // muted: nothing said then comes through, and the sound is cut once, where it was muted
		InputBuffer b;
		OutputGate gate(b);
		packet(gate, level(0.9f), false); // muted from the start: no sound yet, so nothing to cut
		CHECK(b.take(0).samples.empty());
		packet(gate, level(0.1f), true);
		packet(gate, level(0.9f), false);
		packet(gate, level(0.9f), false);
		packet(gate, level(0.2f), true);
		InputBuffer::Taken t = b.take(0);
		CHECK(t.samples == level(0.1f) && t.cut);
		t = b.take(0);
		CHECK(t.samples == level(0.2f) && !t.cut);
		t = b.take(0);
		CHECK(t.samples.empty() && !t.cut);
	}
	{ // no decision yet (a filter after this one holds the sound back): it waits, and then comes in order
		InputBuffer b;
		OutputGate gate(b);
		packet(gate, level(0.1f), true);
		b.take(0);
		std::vector<float> two = level(0.2f), three = level(0.3f);
		const float *p2[1] = {two.data()}, *p3[1] = {three.data()};
		gate.heard(p2, 1, two.size(), 48000);
		CHECK(b.take(0).samples.empty());
		gate.heard(p3, 1, three.size(), 48000);
		gate.decided(true, 2.0);
		InputBuffer::Taken t = b.take(0);
		CHECK(t.samples.size() == 960 && t.samples[0] == 0.2f && t.samples[959] == 0.3f);
		for (int i = 0; i < 200; i++) // it never decides: no more than a second waits
			gate.heard(p2, 1, two.size(), 48000);
		gate.decided(true, 3.0);
		CHECK(b.take(0).samples.size() == 48000);
		gate.heard(p2, 1, two.size(), 48000); // heard, then muted before the decision: not put out
		gate.decided(false, 4.0);
		for (int i = 0; i < 5;
		     i++) // said while muted, still without a decision at the unmute: only the newest waits
			gate.heard(i < 4 ? p2 : p3, 1, two.size(), 48000);
		gate.decided(true, 5.0);
		t = b.take(0);
		CHECK(t.samples.empty() && t.cut);
		CHECK(b.take(0).samples == three);
	}
	{ // OBS's sample rate changes: what waits is of the old one
		InputBuffer b;
		OutputGate gate(b);
		packet(gate, level(0.1f), true);
		b.take(0);
		std::vector<float> old = level(0.2f);
		const float *p[1] = {old.data()};
		gate.heard(p, 1, old.size(), 48000);
		packet(gate, level(0.3f, 441), true, 44100);
		InputBuffer::Taken t = b.take(0);
		CHECK(t.samples == level(0.3f, 441) && t.rate == 44100);
	}
	{ // cuts in the buffer: several wait in order, a cut with no sound before it still counts, two in one place are one
		InputBuffer b;
		std::vector<float> one = level(0.1f, 10), two = level(0.2f, 20);
		const float *p1[1] = {one.data()}, *p2[1] = {two.data()};
		b.cut();
		b.cut();
		b.push(p1, 1, 10, 16000, 1);
		b.cut();
		b.push(p2, 1, 20, 16000, 2);
		b.cut();
		b.push(p1, 1, 10, 16000, 3);
		InputBuffer::Taken t = b.take(0);
		CHECK(t.samples.empty() && t.cut);
		t = b.take(0);
		CHECK(t.samples == one && t.cut);
		t = b.take(0);
		CHECK(t.samples == two && t.cut);
		t = b.take(0);
		CHECK(t.samples == one && !t.cut);
	}
	{ // the oldest sound dropped, a cut in it kept: the worker heard sound from before the cut
		InputBuffer b;
		std::vector<float> sound = level(0.1f, 16000 * 2), more = level(0.2f, 16000 * 9);
		const float *p1[1] = {sound.data()}, *p2[1] = {more.data()};
		b.push(p1, 1, sound.size(), 16000, 1);
		b.cut();
		b.push(p2, 1, more.size(), 16000, 2);
		InputBuffer::Taken t = b.take(0);
		CHECK(t.samples.size() == 16000 && t.samples.back() == 0.1f && t.cut && t.dropped);
		b.push(p2, 1, more.size(), 16000, 3);
		b.cut();
		b.push(p1, 1, sound.size(), 16000, 4);
		b.push(p2, 1, more.size(), 16000, 5); // everything up to the cut is dropped
		t = b.take(0);
		CHECK(t.samples.empty() && t.cut);
		t = b.take(0);
		CHECK(t.samples.size() == 160000 && t.samples.back() == 0.2f && !t.cut);
	}
	{ // the audio thread, the worker and the filter being taken off its source, all at once
		InputBuffer b;
		OutputGate gate(b);
		std::atomic<bool> stop{false}, loud{false};
		std::thread audio([&] {
			for (int i = 0; i < 20000; i++) {
				bool muted = i / 50 % 2 == 1;
				packet(gate, level(muted ? 0.9f : 0.1f, 32), !muted);
			}
			stop = true;
		});
		std::thread remover([&] {
			while (!stop) {
				gate.decided(false, 0);
				std::this_thread::yield();
			}
		});
		while (!stop)
			for (float v : b.take(1).samples)
				loud = loud || v > 0.5f;
		audio.join();
		remover.join();
		CHECK(!loud);
	}
	return check_report("output-gate");
}
