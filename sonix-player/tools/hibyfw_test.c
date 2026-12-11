// Host test of src/system/streaming/hibyfw.c: takes usr/bin/hiby_player out
// of a stock AP80 Pro Max firmware file. Built and run by
// .github/workflows/internal-firmware.yml:
//
//   cc -O2 -Wall -Wextra -Werror -DHIBYFW_STANDALONE -I. \
//      -o hibyfw_test tools/hibyfw_test.c src/system/streaming/hibyfw.c
//   ./hibyfw_test ap80max.upt hiby_player
#include <stdio.h>

#include "src/system/streaming/hibyfw.h"

static void progress(long done, long total, void *user) {
	int *last = user;
	int pct = total ? (int)(done * 100 / total) : 0;
	if (pct / 25 != *last / 25 || done == total) {
		printf("  %3d%%  %ld of %ld bytes\n", pct, done, total);
	}
	*last = pct;
}

int main(int argc, char **argv) {
	if (argc != 3) {
		fprintf(stderr, "usage: %s FIRMWARE.upt OUT\n", argv[0]);
		return 2;
	}
	char err[160];
	int last = -1;
	if (!hibyfw_extract_file(argv[1], argv[2], err, sizeof(err), progress, &last)) {
		fprintf(stderr, "hibyfw: %s\n", err);
		return 1;
	}
	printf("hibyfw: %s written\n", argv[2]);
	return 0;
}
