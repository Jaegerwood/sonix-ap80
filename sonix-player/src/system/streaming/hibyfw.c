#define _FILE_OFFSET_BITS 64
#include "hibyfw.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef HIBYFW_STANDALONE
#include "src/system/net/http.h"
#endif

// See hibyfw.h. Three layers, each reading through the one below:
//
//   source   the firmware file, from the card or over HTTP (Range requests),
//            read in 1 MiB windows kept in a small cache;
//   ISO      the Joliet directory of the image, which says where each piece
//            of rootfs.squashfs lies, so the pieces read as one file;
//   squashfs version 4, LZO: the superblock, the metadata (inodes and
//            directories, in 8 KiB blocks) and the data blocks of one file.

#define WIN_SIZE (1024 * 1024)
#define WIN_COUNT 3
#define ISO_SECTOR 2048
#define MD_BLOCK 8192
#define PROGRAM_MAX (24L * 1024 * 1024) // the stock player is 5.6 MB
#define MAX_PIECES 512

typedef struct {
	uint32_t idx;
	uint64_t iso_off;
	uint64_t fs_off;
	uint32_t size;
} piece_t;

typedef struct {
	FILE *f;
	const char *url;
	volatile bool *cancel;
	struct {
		uint64_t off;
		size_t len;
		unsigned char *buf;
		unsigned age;
	} win[WIN_COUNT];
	unsigned tick;

	piece_t *pieces;
	int npieces;
	uint64_t fs_size;

	uint32_t block_size;
	uint32_t frag_count;
	uint64_t root_inode;
	uint64_t inode_table;
	uint64_t dir_table;
	uint64_t frag_table;

	uint64_t md_pos;
	uint64_t md_next;
	size_t md_len;
	bool md_valid;
	unsigned char md_buf[MD_BLOCK];

	char *err;
	size_t err_size;
} fw_t;

static bool fail(fw_t *fw, const char *fmt, ...) {
	if (fw->err && fw->err_size && !fw->err[0]) {
		va_list ap;
		va_start(ap, fmt);
		vsnprintf(fw->err, fw->err_size, fmt, ap);
		va_end(ap);
	}
	return false;
}

static uint16_t le16(const unsigned char *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t le32(const unsigned char *p) {
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint64_t le64(const unsigned char *p) { return (uint64_t)le32(p) | ((uint64_t)le32(p + 4) << 32); }

// ---------------------------------------------------------------------------
// LZO1X decompression (the "safe" form: every read and write is bounds
// checked), as squashfs-tools' LZO compressor needs. 0 on success, with
// *out_len set to what was produced; -1 on corrupt or truncated input.
// ---------------------------------------------------------------------------

static int lzo1x_decompress_safe(const unsigned char *in, size_t in_len, unsigned char *out, size_t *out_len) {
	const unsigned char *ip = in;
	const unsigned char *const ip_end = in + in_len;
	unsigned char *op = out;
	unsigned char *const op_end = out + *out_len;
	size_t t, len, back;

#define NEED_IP(x)                                                                                                     \
	do {                                                                                                               \
		if ((size_t)(ip_end - ip) < (size_t)(x))                                                                       \
			return -1;                                                                                                 \
	} while (0)
#define NEED_OP(x)                                                                                                     \
	do {                                                                                                               \
		if ((size_t)(op_end - op) < (size_t)(x))                                                                       \
			return -1;                                                                                                 \
	} while (0)
#define COPY_BACK(b, n)                                                                                                \
	do {                                                                                                               \
		if ((b) == 0 || (b) > (size_t)(op - out))                                                                      \
			return -1;                                                                                                 \
		NEED_OP(n);                                                                                                    \
		const unsigned char *m_ = op - (b);                                                                            \
		for (size_t k_ = 0; k_ < (n); k_++)                                                                            \
			*op++ = *m_++;                                                                                             \
	} while (0)
// A run length continued in following bytes: each zero adds 255, the first
// non-zero byte ends it.
#define EXTEND(base)                                                                                                   \
	do {                                                                                                               \
		NEED_IP(1);                                                                                                    \
		while (*ip == 0) {                                                                                             \
			t += 255;                                                                                                  \
			ip++;                                                                                                      \
			NEED_IP(1);                                                                                                \
		}                                                                                                              \
		t += (base) + *ip++;                                                                                           \
	} while (0)

	NEED_IP(1);
	if (*ip > 17) {
		t = (size_t)(*ip++ - 17);
		if (t < 4) {
			goto match_next;
		}
		NEED_OP(t);
		NEED_IP(t + 1);
		while (t--) {
			*op++ = *ip++;
		}
		goto first_literal_run;
	}

	for (;;) {
		NEED_IP(1);
		t = *ip++;
		if (t >= 16) {
			goto match;
		}
		// A run of literals: t + 3 bytes.
		if (t == 0) {
			EXTEND(15);
		}
		NEED_OP(t + 3);
		NEED_IP(t + 3 + 1);
		for (size_t k = 0; k < t + 3; k++) {
			*op++ = *ip++;
		}

	first_literal_run:
		t = *ip++;
		if (t >= 16) {
			goto match;
		}
		// Right after a literal run, a short opcode is a 3-byte match up to
		// 0x0800 + 1 + 1023 back.
		NEED_IP(1);
		back = 1 + 0x0800 + (t >> 2) + ((size_t)*ip++ << 2);
		COPY_BACK(back, 3);
		goto match_done;

		for (;;) {
		match:
			if (t >= 64) { // M2: 3..8 bytes, up to 2 KiB back
				NEED_IP(1);
				back = 1 + ((t >> 2) & 7) + ((size_t)*ip++ << 3);
				len = (t >> 5) + 1;
			} else if (t >= 32) { // M3: up to 16 KiB back
				t &= 31;
				if (t == 0) {
					EXTEND(31);
				}
				len = t + 2;
				NEED_IP(2);
				back = 1 + (ip[0] >> 2) + ((size_t)ip[1] << 6);
				ip += 2;
			} else if (t >= 16) { // M4: 16..48 KiB back, or the end marker
				back = (t & 8) << 11;
				t &= 7;
				if (t == 0) {
					EXTEND(7);
				}
				len = t + 2;
				NEED_IP(2);
				back += (ip[0] >> 2) + ((size_t)ip[1] << 6);
				ip += 2;
				if (back == 0) {
					goto eof_found;
				}
				back += 0x4000;
			} else { // M1: 2 bytes, up to 1 KiB back
				NEED_IP(1);
				back = 1 + (t >> 2) + ((size_t)*ip++ << 2);
				len = 2;
			}
			COPY_BACK(back, len);

		match_done:
			// The low two bits of the match's first offset byte (or its
			// opcode) are the number of literals that follow it.
			t = ip[-2] & 3;
			if (t == 0) {
				break;
			}
		match_next:
			NEED_OP(t);
			NEED_IP(t + 1);
			while (t--) {
				*op++ = *ip++;
			}
			t = *ip++;
		}
	}

eof_found:
	*out_len = (size_t)(op - out);
	return ip == ip_end ? 0 : -1;

#undef NEED_IP
#undef NEED_OP
#undef COPY_BACK
#undef EXTEND
}

// ---------------------------------------------------------------------------
// source
// ---------------------------------------------------------------------------

// Raw read of [off, off + len): the number of bytes got, -1 on error.
static long source_read(fw_t *fw, uint64_t off, unsigned char *buf, size_t len) {
	if (fw->cancel && *fw->cancel) {
		fail(fw, "Cancelled");
		return -1;
	}
	if (fw->f) {
		if (fseeko(fw->f, (off_t)off, SEEK_SET) != 0) {
			fail(fw, "Cannot read the firmware file");
			return -1;
		}
		size_t got = fread(buf, 1, len, fw->f);
		if (got < len && ferror(fw->f)) {
			fail(fw, "Cannot read the firmware file");
			return -1;
		}
#ifdef HIBYFW_STANDALONE
		// The host test's stand-in for a server that sends less than asked:
		// the reader must ask again rather than give up.
		if (getenv("HIBYFW_SHORT_READS") && got > 8192) {
			got -= 4096 + (size_t)(off % 4093);
		}
#endif
		return (long)got;
	}
#ifndef HIBYFW_STANDALONE
	char range[80];
	snprintf(range, sizeof(range), "Range: bytes=%llu-%llu\r\n", (unsigned long long)off,
			 (unsigned long long)(off + len - 1));
	http_req_t req = {0};
	req.method = "GET";
	req.extra_headers = range;
	req.allow_empty_body = true;
	char *body = NULL;
	size_t body_len = 0;
	int status = 0;
	bool ok = false;
	for (int attempt = 0; attempt < 3 && !ok; attempt++) {
		if (fw->cancel && *fw->cancel) {
			fail(fw, "Cancelled");
			return -1;
		}
		// One byte over: http.c keeps room for a terminating NUL within the
		// limit, and a reply that fills the limit exactly loses its last read.
		ok = http_request(fw->url, &req, &body, &body_len, len + 1, 60, &status);
		// A server that ignores Range answers 200 with the whole file from its
		// start: only right for a read that starts there.
		if (ok && !(status == 206 || (status == 200 && off == 0))) {
			free(body);
			body = NULL;
			ok = false;
			if (status == 200) {
				break;
			}
		}
	}
	if (!ok) {
		fail(fw, status ? "The download answered %d" : "Could not reach the download", status);
		return -1;
	}
	size_t got = body_len < len ? body_len : len;
	memcpy(buf, body, got);
	free(body);
	return (long)got;
#else
	fail(fw, "No source");
	return -1;
#endif
}

// Cached read of exactly `len` bytes at `off` of the firmware file.
static bool fw_read(fw_t *fw, uint64_t off, void *dst, size_t len) {
	unsigned char *out = dst;
	while (len > 0) {
		int hit = -1;
		for (int i = 0; i < WIN_COUNT; i++) {
			if (fw->win[i].buf && off >= fw->win[i].off && off < fw->win[i].off + fw->win[i].len) {
				hit = i;
				break;
			}
		}
		if (hit < 0) {
			int victim = 0;
			for (int i = 1; i < WIN_COUNT; i++) {
				if (!fw->win[i].buf || (fw->win[victim].buf && fw->win[i].age < fw->win[victim].age)) {
					victim = i;
				}
			}
			if (!fw->win[victim].buf && !(fw->win[victim].buf = malloc(WIN_SIZE))) {
				return fail(fw, "Out of memory");
			}
			uint64_t start = off - off % WIN_SIZE;
			long got = source_read(fw, start, fw->win[victim].buf, WIN_SIZE);
			if (got >= 0 && off >= start + (uint64_t)got) {
				// Less came back than asked for, and not as far as `off`: ask
				// again from there. Only nothing at all means the end.
				start = off;
				got = source_read(fw, start, fw->win[victim].buf, WIN_SIZE);
				if (got == 0) {
					return fail(fw, "The firmware file is cut short");
				}
			}
			if (got < 0) {
				fw->win[victim].len = 0;
				return false;
			}
			fw->win[victim].off = start;
			fw->win[victim].len = (size_t)got;
			hit = victim;
		}
		fw->win[hit].age = ++fw->tick;
		size_t at = (size_t)(off - fw->win[hit].off);
		size_t n = fw->win[hit].len - at;
		if (n > len) {
			n = len;
		}
		memcpy(out, fw->win[hit].buf + at, n);
		out += n;
		off += n;
		len -= n;
	}
	return true;
}

// ---------------------------------------------------------------------------
// ISO 9660, Joliet
// ---------------------------------------------------------------------------

// A Joliet name (UCS-2 big-endian) as ASCII, without the ";1" version; false
// for anything outside ASCII, which no name looked for here contains.
static bool joliet_name(const unsigned char *p, size_t n, char *out, size_t out_size) {
	size_t k = 0;
	for (size_t i = 0; i + 1 < n; i += 2) {
		if (p[i] != 0 || p[i + 1] >= 0x80 || k + 1 >= out_size) {
			return false;
		}
		out[k++] = (char)p[i + 1];
	}
	out[k] = '\0';
	char *semi = strchr(out, ';');
	if (semi) {
		*semi = '\0';
	}
	return true;
}

typedef bool (*dir_visit_fn)(fw_t *fw, const char *name, bool is_dir, uint32_t lba, uint32_t size, void *user);

static bool iso_dir(fw_t *fw, uint32_t lba, uint32_t size, dir_visit_fn visit, void *user) {
	if (size == 0 || size > WIN_SIZE) {
		return fail(fw, "Not a firmware file (directory)");
	}
	unsigned char *d = malloc(size);
	if (!d) {
		return fail(fw, "Out of memory");
	}
	if (!fw_read(fw, (uint64_t)lba * ISO_SECTOR, d, size)) {
		free(d);
		return false;
	}
	bool ok = true;
	size_t i = 0;
	while (i < size && ok) {
		unsigned len = d[i];
		if (len == 0) { // the rest of this sector is padding
			i = (i / ISO_SECTOR + 1) * ISO_SECTOR;
			continue;
		}
		if (len < 34 || i + len > size) {
			break;
		}
		const unsigned char *r = d + i;
		unsigned name_len = r[32];
		char name[128];
		if (33 + name_len <= len && !(name_len == 1 && (r[33] == 0 || r[33] == 1)) &&
			joliet_name(r + 33, name_len, name, sizeof(name))) {
			ok = visit(fw, name, (r[25] & 2) != 0, le32(r + 2), le32(r + 10), user);
		}
		i += len;
	}
	free(d);
	return ok;
}

typedef struct {
	const char *want;
	uint32_t lba, size;
	bool found;
} find_dir_t;

static bool visit_find_dir(fw_t *fw, const char *name, bool is_dir, uint32_t lba, uint32_t size, void *user) {
	(void)fw;
	find_dir_t *fd = user;
	if (is_dir && !fd->found && strcasecmp(name, fd->want) == 0) {
		fd->lba = lba;
		fd->size = size;
		fd->found = true;
	}
	return true;
}

static bool visit_pieces(fw_t *fw, const char *name, bool is_dir, uint32_t lba, uint32_t size, void *user) {
	(void)user;
	static const char PREFIX[] = "rootfs.squashfs.";
	if (is_dir || strncmp(name, PREFIX, sizeof(PREFIX) - 1) != 0) {
		return true;
	}
	const char *num = name + sizeof(PREFIX) - 1;
	if (strlen(num) < 5 || num[4] != '.') {
		return true;
	}
	uint32_t idx = 0;
	for (int k = 0; k < 4; k++) {
		if (num[k] < '0' || num[k] > '9') {
			return true;
		}
		idx = idx * 10 + (uint32_t)(num[k] - '0');
	}
	if (fw->npieces >= MAX_PIECES) {
		return fail(fw, "Not a firmware file (too many pieces)");
	}
	fw->pieces[fw->npieces++] = (piece_t){idx, (uint64_t)lba * ISO_SECTOR, 0, size};
	return true;
}

static int piece_cmp(const void *a, const void *b) {
	const piece_t *x = a, *y = b;
	return x->idx < y->idx ? -1 : x->idx > y->idx;
}

static bool iso_open(fw_t *fw) {
	unsigned char vd[ISO_SECTOR];
	uint32_t root_lba = 0, root_size = 0;
	for (int s = 16; s < 32; s++) {
		if (!fw_read(fw, (uint64_t)s * ISO_SECTOR, vd, sizeof(vd))) {
			return false;
		}
		if (memcmp(vd + 1, "CD001", 5) != 0 || vd[0] == 255) {
			break;
		}
		// The supplementary descriptor with a Joliet escape sequence: the
		// primary one carries the names cut to 8.3.
		if (vd[0] == 2 && vd[88] == '%' && vd[89] == '/' && (vd[90] == '@' || vd[90] == 'C' || vd[90] == 'E')) {
			root_lba = le32(vd + 156 + 2);
			root_size = le32(vd + 156 + 10);
			break;
		}
	}
	if (!root_lba) {
		return fail(fw, "Not a firmware file");
	}
	find_dir_t fd = {"ota_v0", 0, 0, false};
	if (!iso_dir(fw, root_lba, root_size, visit_find_dir, &fd)) {
		return false;
	}
	if (!fd.found) {
		return fail(fw, "Not a firmware file (no ota_v0)");
	}
	if (!(fw->pieces = calloc(MAX_PIECES, sizeof(piece_t)))) {
		return fail(fw, "Out of memory");
	}
	if (!iso_dir(fw, fd.lba, fd.size, visit_pieces, NULL)) {
		return false;
	}
	if (fw->npieces == 0) {
		return fail(fw, "Not a firmware file (no rootfs)");
	}
	qsort(fw->pieces, (size_t)fw->npieces, sizeof(piece_t), piece_cmp);
	uint64_t at = 0;
	for (int i = 0; i < fw->npieces; i++) {
		if (fw->pieces[i].idx != (uint32_t)i) {
			return fail(fw, "The firmware file is missing a piece");
		}
		fw->pieces[i].fs_off = at;
		at += fw->pieces[i].size;
	}
	fw->fs_size = at;
	return true;
}

// Bytes of the joined rootfs.squashfs.
static bool fs_read(fw_t *fw, uint64_t off, void *dst, size_t len) {
	unsigned char *out = dst;
	if (off + len > fw->fs_size || off + len < off) {
		return fail(fw, "The firmware's file system is damaged");
	}
	int lo = 0;
	while (len > 0) {
		while (lo + 1 < fw->npieces && fw->pieces[lo + 1].fs_off <= off) {
			lo++;
		}
		// Reads go forward almost always; start over for the odd one back.
		if (fw->pieces[lo].fs_off > off) {
			lo = 0;
			continue;
		}
		const piece_t *p = &fw->pieces[lo];
		uint64_t at = off - p->fs_off;
		size_t n = (size_t)(p->size - at);
		if (n > len) {
			n = len;
		}
		if (!fw_read(fw, p->iso_off + at, out, n)) {
			return false;
		}
		out += n;
		off += n;
		len -= n;
	}
	return true;
}

// ---------------------------------------------------------------------------
// squashfs 4.0
// ---------------------------------------------------------------------------

static bool sq_open(fw_t *fw) {
	unsigned char sb[96];
	if (!fs_read(fw, 0, sb, sizeof(sb))) {
		return false;
	}
	if (le32(sb) != 0x73717368 || le16(sb + 28) != 4) {
		return fail(fw, "The firmware's file system is not squashfs 4");
	}
	if (le16(sb + 20) != 3) {
		return fail(fw, "The firmware's file system is not LZO compressed");
	}
	fw->block_size = le32(sb + 12);
	fw->frag_count = le32(sb + 16);
	fw->root_inode = le64(sb + 32);
	fw->inode_table = le64(sb + 64);
	fw->dir_table = le64(sb + 72);
	fw->frag_table = le64(sb + 80);
	if (fw->block_size < 4096 || fw->block_size > 1024 * 1024 || (fw->block_size & (fw->block_size - 1))) {
		return fail(fw, "The firmware's file system is damaged");
	}
	return true;
}

// Decodes the metadata block at absolute position `pos`.
static bool md_load(fw_t *fw, uint64_t pos) {
	if (fw->md_valid && fw->md_pos == pos) {
		return true;
	}
	unsigned char head[2];
	if (!fs_read(fw, pos, head, 2)) {
		return false;
	}
	uint16_t h = le16(head);
	size_t size = h & 0x7FFF;
	if (size == 0 || size > MD_BLOCK) {
		return fail(fw, "The firmware's file system is damaged (metadata)");
	}
	unsigned char comp[MD_BLOCK];
	if (!fs_read(fw, pos + 2, comp, size)) {
		return false;
	}
	size_t out_len = MD_BLOCK;
	if (h & 0x8000) {
		memcpy(fw->md_buf, comp, size);
		out_len = size;
	} else if (lzo1x_decompress_safe(comp, size, fw->md_buf, &out_len) != 0) {
		fw->md_valid = false;
		return fail(fw, "The firmware's file system is damaged (LZO)");
	}
	fw->md_pos = pos;
	fw->md_next = pos + 2 + size;
	fw->md_len = out_len;
	fw->md_valid = true;
	return true;
}

// Reads `len` bytes of the metadata stream from block *pos, offset *off,
// leaving both just past what was read.
static bool md_read(fw_t *fw, uint64_t *pos, size_t *off, void *dst, size_t len) {
	unsigned char *out = dst;
	while (len > 0) {
		if (!md_load(fw, *pos)) {
			return false;
		}
		if (*off >= fw->md_len) {
			*off -= fw->md_len;
			*pos = fw->md_next;
			continue;
		}
		size_t n = fw->md_len - *off;
		if (n > len) {
			n = len;
		}
		memcpy(out, fw->md_buf + *off, n);
		out += n;
		*off += n;
		len -= n;
	}
	return true;
}

typedef struct {
	uint16_t type;
	// directories
	uint32_t dir_block;
	uint32_t dir_size;
	uint16_t dir_offset;
	// regular files
	uint64_t blocks_start;
	uint64_t file_size;
	uint32_t frag;
	uint32_t frag_offset;
	// where the block list starts, right after the inode
	uint64_t list_pos;
	size_t list_off;
} inode_t;

static bool sq_inode(fw_t *fw, uint64_t ref, inode_t *ino) {
	uint64_t pos = fw->inode_table + (ref >> 16);
	size_t off = ref & 0xFFFF;
	unsigned char b[40];
	if (!md_read(fw, &pos, &off, b, 16)) {
		return false;
	}
	memset(ino, 0, sizeof(*ino));
	ino->type = le16(b);
	switch (ino->type) {
	case 1: // basic directory
		if (!md_read(fw, &pos, &off, b, 16)) {
			return false;
		}
		ino->dir_block = le32(b);
		ino->dir_size = le16(b + 8);
		ino->dir_offset = le16(b + 10);
		break;
	case 8: // extended directory
		if (!md_read(fw, &pos, &off, b, 24)) {
			return false;
		}
		ino->dir_size = le32(b + 4);
		ino->dir_block = le32(b + 8);
		ino->dir_offset = le16(b + 18);
		break;
	case 2: // basic file
		if (!md_read(fw, &pos, &off, b, 16)) {
			return false;
		}
		ino->blocks_start = le32(b);
		ino->frag = le32(b + 4);
		ino->frag_offset = le32(b + 8);
		ino->file_size = le32(b + 12);
		break;
	case 9: // extended file
		if (!md_read(fw, &pos, &off, b, 40)) {
			return false;
		}
		ino->blocks_start = le64(b);
		ino->file_size = le64(b + 8);
		ino->frag = le32(b + 28);
		ino->frag_offset = le32(b + 32);
		break;
	default:
		break; // the caller says what it expected instead
	}
	ino->list_pos = pos;
	ino->list_off = off;
	return true;
}

// The inode reference of `name` in directory `dir`; false when not there.
static bool sq_lookup(fw_t *fw, const inode_t *dir, const char *name, uint64_t *ref_out) {
	if (dir->type != 1 && dir->type != 8) {
		return fail(fw, "The firmware has no usr/bin/hiby_player");
	}
	uint64_t pos = fw->dir_table + dir->dir_block;
	size_t off = dir->dir_offset;
	// The size counts three bytes more than the listing holds.
	long left = (long)dir->dir_size - 3;
	size_t want_len = strlen(name);
	while (left >= 12) {
		unsigned char h[12];
		if (!md_read(fw, &pos, &off, h, 12)) {
			return false;
		}
		left -= 12;
		uint32_t count = le32(h) + 1;
		uint32_t start = le32(h + 4);
		if (count > 256) {
			return fail(fw, "The firmware's file system is damaged (directory)");
		}
		for (uint32_t i = 0; i < count && left >= 8; i++) {
			unsigned char e[8];
			char ename[258];
			if (!md_read(fw, &pos, &off, e, 8)) {
				return false;
			}
			size_t nlen = (size_t)le16(e + 6) + 1;
			if (nlen > 256 || !md_read(fw, &pos, &off, ename, nlen)) {
				return nlen > 256 ? fail(fw, "The firmware's file system is damaged (name)") : false;
			}
			left -= (long)(8 + nlen);
			if (nlen == want_len && memcmp(ename, name, nlen) == 0) {
				*ref_out = ((uint64_t)start << 16) | le16(e);
				return true;
			}
		}
	}
	return fail(fw, "The firmware has no usr/bin/hiby_player");
}

// One data block (or fragment block) of `stored` bytes at `pos`, decoded into
// `out` (block_size bytes); its decoded length in *got.
static bool sq_block(fw_t *fw, uint64_t pos, uint32_t entry, unsigned char *comp, unsigned char *out, size_t *got) {
	size_t stored = entry & 0xFFFFFF;
	if (stored > fw->block_size) {
		return fail(fw, "The firmware's file system is damaged (block)");
	}
	if (!fs_read(fw, pos, comp, stored)) {
		return false;
	}
	if (entry & (1u << 24)) {
		memcpy(out, comp, stored);
		*got = stored;
		return true;
	}
	*got = fw->block_size;
	if (lzo1x_decompress_safe(comp, stored, out, got) != 0) {
		return fail(fw, "The firmware's file system is damaged (LZO)");
	}
	return true;
}

static bool write_all(FILE *f, const void *p, size_t n) { return n == 0 || fwrite(p, 1, n, f) == n; }

static bool sq_extract(fw_t *fw, const inode_t *ino, FILE *out, hibyfw_progress_fn progress, void *user) {
	if (ino->type != 2 && ino->type != 9) {
		return fail(fw, "usr/bin/hiby_player in the firmware is not a file");
	}
	if (ino->file_size < 1024 || ino->file_size > (uint64_t)PROGRAM_MAX) {
		return fail(fw, "usr/bin/hiby_player in the firmware has an unlikely size");
	}
	const uint32_t bs = fw->block_size;
	const bool has_frag = ino->frag != 0xFFFFFFFFu;
	uint64_t nblocks = has_frag ? ino->file_size / bs : (ino->file_size + bs - 1) / bs;

	unsigned char *comp = malloc(bs), *data = malloc(bs);
	uint32_t *sizes = nblocks ? malloc(nblocks * sizeof(uint32_t)) : NULL;
	bool ok = comp && data && (nblocks == 0 || sizes);
	if (!ok) {
		fail(fw, "Out of memory");
	}

	uint64_t pos = ino->list_pos;
	size_t off = ino->list_off;
	for (uint64_t i = 0; ok && i < nblocks; i++) {
		unsigned char b[4];
		ok = md_read(fw, &pos, &off, b, 4);
		if (ok) {
			sizes[i] = le32(b);
		}
	}

	uint64_t left = ino->file_size;
	uint64_t at = ino->blocks_start;
	for (uint64_t i = 0; ok && i < nblocks; i++) {
		size_t want = left < bs ? (size_t)left : bs;
		size_t got = 0;
		if ((sizes[i] & 0xFFFFFF) == 0) { // a sparse block: zeros
			memset(data, 0, want);
			got = want;
		} else {
			ok = sq_block(fw, at, sizes[i], comp, data, &got);
			at += sizes[i] & 0xFFFFFF;
		}
		if (ok && got < want) {
			ok = fail(fw, "The firmware's file system is damaged (short block)");
		}
		if (ok && !write_all(out, data, want)) {
			ok = fail(fw, "Cannot write the copy");
		}
		left -= want;
		if (ok && progress) {
			progress((long)(ino->file_size - left), (long)ino->file_size, user);
		}
	}

	if (ok && has_frag && left > 0) {
		if (ino->frag >= fw->frag_count) {
			ok = fail(fw, "The firmware's file system is damaged (fragment)");
		}
		unsigned char p8[8], fe[16];
		if (ok) {
			ok = fs_read(fw, fw->frag_table + (uint64_t)(ino->frag / 512) * 8, p8, 8);
		}
		uint64_t fpos = ok ? le64(p8) : 0;
		size_t foff = (size_t)(ino->frag % 512) * 16;
		if (ok) {
			ok = md_read(fw, &fpos, &foff, fe, 16);
		}
		size_t got = 0;
		if (ok) {
			ok = sq_block(fw, le64(fe), le32(fe + 8), comp, data, &got);
		}
		if (ok && (uint64_t)ino->frag_offset + left > got) {
			ok = fail(fw, "The firmware's file system is damaged (fragment)");
		}
		if (ok && !write_all(out, data + ino->frag_offset, (size_t)left)) {
			ok = fail(fw, "Cannot write the copy");
		}
		if (ok && progress) {
			progress((long)ino->file_size, (long)ino->file_size, user);
		}
	}

	free(comp);
	free(data);
	free(sizes);
	return ok;
}

// ---------------------------------------------------------------------------
// the whole job
// ---------------------------------------------------------------------------

static bool is_mips_elf(const char *path) {
	unsigned char h[20];
	FILE *f = fopen(path, "rb");
	if (!f) {
		return false;
	}
	bool ok = fread(h, 1, sizeof(h), f) == sizeof(h);
	fclose(f);
	return ok && memcmp(h, "\x7f" "ELF\x01\x01", 6) == 0 && h[18] == 8 && h[19] == 0;
}

static bool run(fw_t *fw, const char *dest, hibyfw_progress_fn progress, void *user) {
	char tmp[512];
	if (snprintf(tmp, sizeof(tmp), "%s.tmp", dest) >= (int)sizeof(tmp)) {
		return fail(fw, "Path too long");
	}
	static const char *const PATH[] = {"usr", "bin", "hiby_player"};
	inode_t ino;
	bool ok = iso_open(fw) && sq_open(fw) && sq_inode(fw, fw->root_inode, &ino);
	for (size_t i = 0; ok && i < sizeof(PATH) / sizeof(PATH[0]); i++) {
		uint64_t ref = 0;
		ok = sq_lookup(fw, &ino, PATH[i], &ref) && sq_inode(fw, ref, &ino);
	}
	if (!ok) {
		return false;
	}
	FILE *out = fopen(tmp, "wb");
	if (!out) {
		return fail(fw, "Cannot write the copy");
	}
	ok = sq_extract(fw, &ino, out, progress, user);
	if (fclose(out) != 0 && ok) {
		ok = fail(fw, "Cannot write the copy");
	}
	struct stat st;
	if (ok && (stat(tmp, &st) != 0 || (uint64_t)st.st_size != ino.file_size)) {
		ok = fail(fw, "The copy came out the wrong size");
	}
	if (ok && !is_mips_elf(tmp)) {
		ok = fail(fw, "What came out is not the player's program");
	}
	if (ok) {
		chmod(tmp, 0600);
		if (rename(tmp, dest) != 0) {
			ok = fail(fw, "Cannot write the copy");
		}
	}
	if (!ok) {
		unlink(tmp);
		return false;
	}
	sync();
	return true;
}

static void fw_free(fw_t *fw) {
	for (int i = 0; i < WIN_COUNT; i++) {
		free(fw->win[i].buf);
	}
	free(fw->pieces);
	if (fw->f) {
		fclose(fw->f);
	}
}

bool hibyfw_extract_file(const char *upt_path, const char *dest, char *err, size_t err_size,
						 hibyfw_progress_fn progress, void *user) {
	fw_t *fw = calloc(1, sizeof(fw_t));
	if (err && err_size) {
		err[0] = '\0';
	}
	if (!fw) {
		if (err && err_size) {
			snprintf(err, err_size, "Out of memory");
		}
		return false;
	}
	fw->err = err;
	fw->err_size = err_size;
	fw->f = fopen(upt_path, "rb");
	bool ok = fw->f ? run(fw, dest, progress, user) : fail(fw, "Cannot open %s", upt_path);
	fw_free(fw);
	free(fw);
	return ok;
}

#ifndef HIBYFW_STANDALONE
bool hibyfw_extract_url(const char *url, const char *dest, char *err, size_t err_size, volatile bool *cancel,
						hibyfw_progress_fn progress, void *user) {
	fw_t *fw = calloc(1, sizeof(fw_t));
	if (err && err_size) {
		err[0] = '\0';
	}
	if (!fw) {
		if (err && err_size) {
			snprintf(err, err_size, "Out of memory");
		}
		return false;
	}
	fw->err = err;
	fw->err_size = err_size;
	fw->url = url;
	fw->cancel = cancel;
	bool ok = run(fw, dest, progress, user);
	fw_free(fw);
	free(fw);
	return ok;
}
#endif
