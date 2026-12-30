// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: captions sent in the stream itself (see stream-captions.h).
#include "outputs/stream-captions.h"

#include "outputs/live.h"

void StreamCaptionsOutput::tick(double now)
{
	if (!enabled_ || !live::streaming())
		return;
	if (auto text = due(now)) // already as the track carries it (passage)
		live::send_stream_caption(*text, INTERVAL_S);
}
