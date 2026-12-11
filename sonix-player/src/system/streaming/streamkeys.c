#include "streamkeys.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "build_gen/streamkeys_key.h"
#include "src/system/core/config.h"
#include "src/system/core/sha1.h"
#include "src/system/streaming/hibykeys.h"
#include "src/system/streaming/hibytidal.h"
#include "src/system/streaming/tidalsource.h"

#define STREAMKEYS_MAX_FILE 16384 // mirrored as MAX_FILE in the tool

#define SEAL_MAGIC "SXK1"
#define SEAL_MAGIC_LEN 4
#define SEAL_KEY_LEN 32
#define SEAL_NONCE_LEN 16

// The values stay here for the life of the program: short strings, read once,
// and every caller expects a pointer that does not die under it.
static char qobuz_app_id[64];
static char qobuz_app_secret[128];
static char tidal_client_id[64];
static char tidal_client_secret[128];
static char youtube_client_id[128];
static char youtube_client_secret[128];
static char podcast_key[64];
static char podcast_secret[128];
static char lastfm_key[64];
static char lastfm_secret[64];
static char source_path[256];
static bool loaded_any;

// Not a plain memset: one on a buffer about to be freed may be dropped by the
// compiler.
static void wipe(void *p, size_t n) {
	volatile unsigned char *v = p;
	while (n--) {
		*v++ = 0;
	}
}

static void trim(char *s) {
	char *start = s;
	while (*start == ' ' || *start == '\t') {
		start++;
	}
	if (start != s) {
		memmove(s, start, strlen(start) + 1);
	}
	size_t len = strlen(s);
	while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) {
		s[--len] = '\0';
	}
}

// A tiny INI reader rather than config.c, for two reasons: this file is
// read-only and must not join what the player rewrites, and a failure here must
// not be able to corrupt device_config.ini.
//
// One line of the INI, already trimmed. `section` carries across lines.
static void parse_line(char *line, char section[32]) {
	if (line[0] == '\0' || line[0] == '#' || line[0] == ';') {
		return;
	}

	if (line[0] == '[') {
		char *close = strchr(line, ']');
		if (close) {
			*close = '\0';
			// Clamped to the buffer width: a section name half a kilobyte long
			// is not a section of interest, and the truncation is written out
			// rather than left to happen.
			snprintf(section, 32, "%.31s", line + 1);
			trim(section);
		}
		return;
	}

	char *eq = strchr(line, '=');
	if (!eq) {
		return;
	}
	*eq = '\0';
	char *key = line;
	char *value = eq + 1;
	trim(key);
	trim(value);
	if (value[0] == '\0') {
		return;
	}

	char *dest = NULL;
	size_t dest_size = 0;
	if (strcmp(section, "qobuz") == 0) {
		if (strcmp(key, "app_id") == 0) {
			dest = qobuz_app_id;
			dest_size = sizeof(qobuz_app_id);
		} else if (strcmp(key, "app_secret") == 0) {
			dest = qobuz_app_secret;
			dest_size = sizeof(qobuz_app_secret);
		}
	} else if (strcmp(section, "podcast") == 0) {
		if (strcmp(key, "api_key") == 0) {
			dest = podcast_key;
			dest_size = sizeof(podcast_key);
		} else if (strcmp(key, "api_secret") == 0) {
			dest = podcast_secret;
			dest_size = sizeof(podcast_secret);
		}
	} else if (strcmp(section, "lastfm") == 0) {
		if (strcmp(key, "api_key") == 0) {
			dest = lastfm_key;
			dest_size = sizeof(lastfm_key);
		} else if (strcmp(key, "api_secret") == 0) {
			dest = lastfm_secret;
			dest_size = sizeof(lastfm_secret);
		}
	} else if (strcmp(section, "youtube") == 0) {
		if (strcmp(key, "client_id") == 0) {
			dest = youtube_client_id;
			dest_size = sizeof(youtube_client_id);
		} else if (strcmp(key, "client_secret") == 0) {
			dest = youtube_client_secret;
			dest_size = sizeof(youtube_client_secret);
		}
	} else if (strcmp(section, "tidal") == 0) {
		if (strcmp(key, "client_id") == 0) {
			dest = tidal_client_id;
			dest_size = sizeof(tidal_client_id);
		} else if (strcmp(key, "client_secret") == 0) {
			dest = tidal_client_secret;
			dest_size = sizeof(tidal_client_secret);
		}
	}

	if (dest) {
		snprintf(dest, dest_size, "%s", value);
		loaded_any = true;
	}
}

// Each line is copied out and wiped after use, so the text itself is left
// whole for the caller to wipe.
static void parse_text(char *text, size_t len) {
	char section[32] = "";
	char *p = text;
	char *end = text + len;
	while (p < end) {
		char *nl = memchr(p, '\n', (size_t)(end - p));
		char *stop = nl ? nl : end;
		char line[512];
		size_t n = (size_t)(stop - p);
		if (n >= sizeof(line)) {
			n = sizeof(line) - 1;
		}
		memcpy(line, p, n);
		line[n] = '\0';
		trim(line);
		parse_line(line, section);
		wipe(line, sizeof(line));
		p = stop + 1;
	}
}

#if STREAMKEYS_KEY_LEN == SEAL_KEY_LEN
// SHA1(key | nonce | block as 32-bit big-endian), XORed over `buf`.
static void apply_keystream(const unsigned char *key, const unsigned char *nonce, unsigned char *buf,
							size_t len) {
	unsigned char in[SEAL_KEY_LEN + SEAL_NONCE_LEN + 4];
	unsigned char block[SHA1_DIGEST_LEN];
	memcpy(in, key, SEAL_KEY_LEN);
	memcpy(in + SEAL_KEY_LEN, nonce, SEAL_NONCE_LEN);
	for (size_t off = 0, i = 0; off < len; off += SHA1_DIGEST_LEN, i++) {
		unsigned char *ctr = in + SEAL_KEY_LEN + SEAL_NONCE_LEN;
		ctr[0] = (unsigned char)(i >> 24);
		ctr[1] = (unsigned char)(i >> 16);
		ctr[2] = (unsigned char)(i >> 8);
		ctr[3] = (unsigned char)i;
		sha1(in, sizeof(in), block);
		size_t n = len - off < SHA1_DIGEST_LEN ? len - off : SHA1_DIGEST_LEN;
		for (size_t j = 0; j < n; j++) {
			buf[off + j] ^= block[j];
		}
	}
	wipe(in, sizeof(in));
	wipe(block, sizeof(block));
}
#endif

// The sealed form, laid out in tools/seal_streamkeys.py. False, with the reason
// in the log, when this build cannot open it.
static bool parse_sealed(const char *path, unsigned char *data, size_t len) {
#if STREAMKEYS_KEY_LEN == SEAL_KEY_LEN
	const size_t head = SEAL_MAGIC_LEN + SEAL_NONCE_LEN + SHA1_DIGEST_LEN;
	if (len < head) {
		printf("streamkeys: %s is cut short\n", path);
		return false;
	}
	const unsigned char *nonce = data + SEAL_MAGIC_LEN;
	const unsigned char *tag = nonce + SEAL_NONCE_LEN;
	unsigned char *text = data + head;
	size_t text_len = len - head;

	apply_keystream(streamkeys_key, nonce, text, text_len);

	unsigned char check[SHA1_DIGEST_LEN];
	unsigned char *signed_part = malloc(SEAL_KEY_LEN + SEAL_NONCE_LEN + text_len);
	if (!signed_part) {
		return false;
	}
	memcpy(signed_part, streamkeys_key, SEAL_KEY_LEN);
	memcpy(signed_part + SEAL_KEY_LEN, nonce, SEAL_NONCE_LEN);
	memcpy(signed_part + SEAL_KEY_LEN + SEAL_NONCE_LEN, text, text_len);
	sha1(signed_part, SEAL_KEY_LEN + SEAL_NONCE_LEN + text_len, check);
	wipe(signed_part, SEAL_KEY_LEN + SEAL_NONCE_LEN + text_len);
	free(signed_part);

	if (memcmp(check, tag, SHA1_DIGEST_LEN) != 0) {
		printf("streamkeys: %s was sealed with a key this build does not have\n", path);
		return false;
	}
	parse_text((char *)text, text_len);
	return true;
#else
	(void)data;
	(void)len;
	printf("streamkeys: %s is sealed and this build has no key to open it\n", path);
	return false;
#endif
}

// Reads `path`, sealed or plain. False when it is not there.
static bool load(const char *path) {
	FILE *f = fopen(path, "rb");
	if (!f) {
		return false;
	}
	unsigned char *data = malloc(STREAMKEYS_MAX_FILE + 1);
	if (!data) {
		fclose(f);
		return false;
	}
	size_t len = fread(data, 1, STREAMKEYS_MAX_FILE + 1, f);
	fclose(f);
	if (len > STREAMKEYS_MAX_FILE) {
		printf("streamkeys: %s is over %d bytes, ignored\n", path, STREAMKEYS_MAX_FILE);
		free(data);
		return true;
	}

	if (len >= SEAL_MAGIC_LEN && memcmp(data, SEAL_MAGIC, SEAL_MAGIC_LEN) == 0) {
		parse_sealed(path, data, len);
	} else {
		parse_text((char *)data, len);
	}
	wipe(data, len);
	free(data);
	return true;
}

#ifdef SONIX_INTERNAL
// Whole file into `buf`; -1 when it cannot be read or is larger than `cap`.
static long slurp(const char *path, char *buf, size_t cap) {
	FILE *f = fopen(path, "rb");
	if (!f) {
		return -1;
	}
	size_t len = fread(buf, 1, cap + 1, f);
	fclose(f);
	return len > cap ? -1 : (long)len;
}
#endif

bool streamkeys_import_from_card(const char *card_root) {
#ifdef SONIX_INTERNAL
	if (!card_root || !card_root[0]) {
		return false;
	}
	char src[512];
	snprintf(src, sizeof(src), "%s/%s", card_root, STREAMKEYS_CARD_NAME);
	static char card[STREAMKEYS_MAX_FILE + 1], have[STREAMKEYS_MAX_FILE + 1];
	long len = slurp(src, card, STREAMKEYS_MAX_FILE);
	if (len <= 0) {
		return false;
	}
	long have_len = slurp(STREAMKEYS_USER_PATH, have, STREAMKEYS_MAX_FILE);
	bool same = have_len == len && memcmp(card, have, (size_t)len) == 0;
	wipe(have, sizeof(have));
	if (same) {
		wipe(card, sizeof(card));
		return false;
	}
	mkdir("/usr/data/sonix", 0755);
	const char *tmp = STREAMKEYS_USER_PATH ".tmp";
	FILE *f = fopen(tmp, "wb");
	bool ok = f && fwrite(card, 1, (size_t)len, f) == (size_t)len;
	if (f && fclose(f) != 0) {
		ok = false;
	}
	wipe(card, sizeof(card));
	if (ok) {
		chmod(tmp, 0600);
		ok = rename(tmp, STREAMKEYS_USER_PATH) == 0;
	}
	if (!ok) {
		unlink(tmp);
		printf("streamkeys: copying %s failed\n", src);
		return false;
	}
	sync();
	printf("streamkeys: %s copied to %s\n", src, STREAMKEYS_USER_PATH);
	return true;
#else
	(void)card_root;
	return false;
#endif
}

void streamkeys_init(void) {
#ifdef SONIX_INTERNAL
	// The card is usually mounted by now (the firmware's hotplug rule mounts it
	// at boot); when it is not, extras.c copies the file once it is.
	static const char *const CARD_ROOTS[] = {"/data/mnt/sd_0", "/usr/data/mnt/sd_0", "/mnt/sd_0"};
	for (size_t i = 0; i < sizeof(CARD_ROOTS) / sizeof(CARD_ROOTS[0]); i++) {
		struct stat st;
		char probe[64];
		snprintf(probe, sizeof(probe), "%s/%s", CARD_ROOTS[i], STREAMKEYS_CARD_NAME);
		if (stat(probe, &st) == 0) {
			streamkeys_import_from_card(CARD_ROOTS[i]);
			break;
		}
	}
#endif
	const char *configured = config_get("streaming", "keys_file", NULL);
	const char *path = NULL;
	if (configured && configured[0]) {
		path = load(configured) ? configured : NULL;
#ifdef SONIX_INTERNAL
	} else if (load(STREAMKEYS_USER_PATH)) {
		path = STREAMKEYS_USER_PATH;
#endif
	} else if (load(STREAMKEYS_PATH)) {
		path = STREAMKEYS_PATH;
	} else if (load(STREAMKEYS_PLAIN_PATH)) {
		path = STREAMKEYS_PLAIN_PATH;
	}

	// No Qobuz keys in a file: beside the stock firmware they can be read from
	// the stock player itself (hibykeys.h). A file always wins, so keys someone
	// put on the card are never overridden.
	bool from_hiby = false;
	if (!(qobuz_app_id[0] && qobuz_app_secret[0])) {
		from_hiby = hibykeys_qobuz(qobuz_app_id, sizeof(qobuz_app_id), qobuz_app_secret, sizeof(qobuz_app_secret));
		if (from_hiby) {
			loaded_any = true;
			printf("streamkeys: Qobuz keys read from the stock player on this device\n");
		}
	}

	// Tidal, same source: the stock player holds its client secret as plain
	// text, and the client id it pairs with is a public value (hibytidal.h).
	// The keys file always wins here as well.
	bool from_hiby_tidal = false;
	if (!(tidal_client_id[0] && tidal_client_secret[0])) {
		char secret[128];
		if (hibytidal_secret(secret, sizeof(secret))) {
			if (!tidal_client_secret[0]) {
				snprintf(tidal_client_secret, sizeof(tidal_client_secret), "%s", secret);
			}
			if (!tidal_client_id[0]) {
				snprintf(tidal_client_id, sizeof(tidal_client_id), "%s", HIBYTIDAL_CLIENT_ID);
			}
			from_hiby_tidal = true;
			loaded_any = true;
			printf("streamkeys: Tidal keys read from the stock player on this device\n");
		}
		wipe(secret, sizeof(secret));
	}

	// No stock player to read from, or its layout not recognised: the keys can
	// come from a source file the owner saved to the card (tidalsource.h).
	// Lowest priority; a keys file and the stock player both win over it.
	bool from_source = false;
	if (!(tidal_client_id[0] && tidal_client_secret[0])) {
		from_source = tidalsource_read(tidal_client_id, sizeof(tidal_client_id), tidal_client_secret,
									   sizeof(tidal_client_secret));
		if (from_source) {
			loaded_any = true;
			printf("streamkeys: Tidal keys read from %s\n", TIDALSOURCE_PATH);
		}
	}

	if (!path && !from_hiby && !from_hiby_tidal && !from_source) {
		printf("streamkeys: no %s, Tidal, Qobuz, podcasts and Last.fm stay off\n",
			   configured && configured[0] ? configured : STREAMKEYS_PATH);
		return;
	}
	if (!path) {
		path = (from_hiby || from_hiby_tidal) ? HIBYKEYS_BIN : TIDALSOURCE_PATH;
	}

	snprintf(source_path, sizeof(source_path), "%s", path);

	// The log records that the keys are present, never their values: the log
	// lands on the card and from there goes to whoever asks for it about any
	// problem at all.
	printf("streamkeys: from %s -- Qobuz %s, Tidal %s, Podcast %s, Last.fm %s\n", path,
		   qobuz_app_id[0] && qobuz_app_secret[0] ? "yes" : "no",
		   tidal_client_id[0] && tidal_client_secret[0] ? "yes" : "no",
		   podcast_key[0] && podcast_secret[0] ? "yes" : "no",
		   lastfm_key[0] && lastfm_secret[0] ? "yes" : "no");
}

static const char *or_null(const char *s) { return s[0] ? s : NULL; }

const char *streamkeys_qobuz_app_id(void) { return or_null(qobuz_app_id); }
const char *streamkeys_qobuz_app_secret(void) { return or_null(qobuz_app_secret); }
const char *streamkeys_tidal_client_id(void) { return or_null(tidal_client_id); }
const char *streamkeys_tidal_client_secret(void) { return or_null(tidal_client_secret); }
const char *streamkeys_youtube_client_id(void) { return or_null(youtube_client_id); }
const char *streamkeys_youtube_client_secret(void) { return or_null(youtube_client_secret); }

const char *streamkeys_podcast_key(void) { return or_null(podcast_key); }
const char *streamkeys_podcast_secret(void) { return or_null(podcast_secret); }

const char *streamkeys_lastfm_key(void) { return or_null(lastfm_key); }
const char *streamkeys_lastfm_secret(void) { return or_null(lastfm_secret); }

const char *streamkeys_source(void) { return loaded_any ? source_path : NULL; }
