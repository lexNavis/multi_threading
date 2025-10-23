#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "huffman.h"

int main() {

	struct timespec start, end;

	char *path = "/home/administrator/Desktop/lab4/src.txt";
	char *res_path = "/home/administrator/Desktop/lab4/single/res.txt";
	char *dec_path = "/home/administrator/Desktop/lab4/single/dec.txt";

	// Clock start
	clock_gettime(CLOCK_MONOTONIC, &start);
	int char_count = 0;

	Node **nodes = char_freq_count(path, &char_count);

	build_huffman_tree(nodes, char_count);

	CharCode **codes = malloc(char_count * sizeof(CharCode*));
	char code[MAX_CODE_SIZE];
	int root_i = 0;

	get_huffman_codes(nodes[0], 0, code, codes, &root_i);

	encode_file(path, res_path, codes, char_count);
	decode_file(res_path, dec_path, nodes[0]);

    // Clock stop
    clock_gettime(CLOCK_MONOTONIC, &end);

    double time_taken = (end.tv_sec - start.tv_sec) +
                       (end.tv_nsec - start.tv_nsec) / 1e9;

    printf("Total time: %.6f seconds\n", time_taken);

	free_tree(nodes[0]);
	for (int i = 0; i < char_count; i++) {
	    free(codes[i]);
	}
	return 0;
}
