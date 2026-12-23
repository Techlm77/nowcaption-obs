// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: one https download with libcurl (see download.h).
#include "packs/download.h"

#include "packs/sha256.h"

#include <curl/curl.h>

namespace nc {

void http_global_init()
{
	curl_global_init(CURL_GLOBAL_DEFAULT);
}

void http_global_cleanup()
{
	curl_global_cleanup();
}

namespace {

struct Transfer {
	FILE *file;
	std::string *memory;
	uint64_t limit;
	const DownloadOptions *options;
	Sha256 sha;
	uint64_t done = 0;
	bool too_large = false, write_failed = false, cancelled = false;
};

size_t on_data(char *data, size_t size, size_t n, void *param)
{
	Transfer *t = (Transfer *)param;
	size_t bytes = size * n;
	if (t->done + bytes > t->limit) {
		t->too_large = true;
		return 0;
	}
	if (t->file && fwrite(data, 1, bytes, t->file) != bytes) {
		t->write_failed = true;
		return 0;
	}
	if (!t->file && t->memory)
		t->memory->append(data, bytes);
	t->sha.update(data, bytes);
	t->done += bytes;
	return bytes;
}

int on_progress(void *param, curl_off_t, curl_off_t, curl_off_t, curl_off_t)
{
	Transfer *t = (Transfer *)param;
	if (t->options->cancelled && t->options->cancelled()) {
		t->cancelled = true;
		return 1;
	}
	if (t->options->progress)
		t->options->progress(t->done);
	return 0;
}

std::string why(CURLcode code, long status)
{
	if (code == CURLE_HTTP_RETURNED_ERROR)
		return status == 404 ? "it was not found" : "the answer was an error (" + std::to_string(status) + ")";
	switch (code) {
	case CURLE_OPERATION_TIMEDOUT:
		return "there was no answer for 30 seconds";
	case CURLE_COULDNT_RESOLVE_HOST:
	case CURLE_COULDNT_CONNECT:
	case CURLE_COULDNT_RESOLVE_PROXY:
		return "it could not connect. Check your internet connection";
	case CURLE_SSL_CONNECT_ERROR:
	case CURLE_PEER_FAILED_VERIFICATION:
	case CURLE_SSL_CACERT_BADFILE:
		return "the secure connection failed";
	case CURLE_UNSUPPORTED_PROTOCOL:
		return "a redirect away from https was refused";
	case CURLE_RECV_ERROR:
	case CURLE_SEND_ERROR:
	case CURLE_GOT_NOTHING:
	case CURLE_PARTIAL_FILE:
		return "the connection was lost";
	default:
		return curl_easy_strerror(code);
	}
}

// The string options are curl 7.85's; an older libcurl at run time (macOS 12's) takes the bit masks.
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)
#endif
void set_protocols(CURL *c, bool http)
{
#if LIBCURL_VERSION_NUM >= 0x075500
	if (curl_easy_setopt(c, CURLOPT_PROTOCOLS_STR, http ? "http,https" : "https") == CURLE_OK &&
	    curl_easy_setopt(c, CURLOPT_REDIR_PROTOCOLS_STR, "https") == CURLE_OK)
		return;
#endif
	curl_easy_setopt(c, CURLOPT_PROTOCOLS, (long)(http ? (CURLPROTO_HTTP | CURLPROTO_HTTPS) : CURLPROTO_HTTPS));
	curl_easy_setopt(c, CURLOPT_REDIR_PROTOCOLS, (long)CURLPROTO_HTTPS);
}
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif

} // namespace

DownloadResult http_download(const std::string &url, FILE *file, std::string *memory, uint64_t limit,
			     const DownloadOptions &options)
{
	DownloadResult r;
	bool http = url.compare(0, 7, "http://") == 0;
	if (!(url.compare(0, 8, "https://") == 0 || (http && options.allow_http))) {
		r.error = DownloadError::NotHttps;
		return r;
	}
	CURL *c = curl_easy_init();
	if (!c) {
		r.error = DownloadError::Failed;
		r.why = "the download could not start";
		return r;
	}
	Transfer t{file, memory, limit, &options};
	curl_easy_setopt(c, CURLOPT_URL, url.c_str());
	set_protocols(c, http);
#if defined(_WIN32) && defined(CURLSSLOPT_REVOKE_BEST_EFFORT)
	// Windows looks up whether a certificate was revoked through a service of its own; where that service cannot
	// go online (a firewall that lets only OBS out), every download would fail. An unanswered lookup is let
	// through, a revoked certificate is not, and every file is SHA-256 checked anyway.
	curl_easy_setopt(c, CURLOPT_SSL_OPTIONS, (long)CURLSSLOPT_REVOKE_BEST_EFFORT);
#endif
	curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
	curl_easy_setopt(c, CURLOPT_MAXREDIRS, 10L);
	curl_easy_setopt(c, CURLOPT_FAILONERROR, 1L);
	curl_easy_setopt(c, CURLOPT_USERAGENT, options.user_agent.c_str());
	curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 30L);
	curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 1L); // nothing for 30 s: give up
	curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 30L);
	curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, on_data);
	curl_easy_setopt(c, CURLOPT_WRITEDATA, &t);
	curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
	curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, on_progress);
	curl_easy_setopt(c, CURLOPT_XFERINFODATA, &t);
	curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
	CURLcode code = curl_easy_perform(c);
	long status = 0;
	curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status);
	curl_easy_cleanup(c);
	r.bytes = t.done;
	if (t.cancelled)
		r.error = DownloadError::Cancelled;
	else if (t.too_large)
		r.error = DownloadError::TooLarge;
	else if (t.write_failed)
		r.error = DownloadError::WriteFailed;
	else if (code != CURLE_OK) {
		r.error = DownloadError::Failed;
		r.why = why(code, status);
	} else
		r.sha256 = t.sha.hex();
	return r;
}

} // namespace nc
