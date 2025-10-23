#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#include <time.h>
#include "huffman.h"

#define ALL_CHAR_COUNT 256

int main(int argc, char* argv[]) {

	if (argc != 2) {
	    printf("Usage: %s <num_threads>\n", argv[0]);
	    printf("Example: %s 4\n", argv[0]);
	    return 1;
	}

	struct timespec start, end;

	char *path = "//home/administrator/Desktop/lab4/src.txt";
	char *res_path_dir = "/home/administrator/Desktop/lab4/parallel";
	char *res_path = "/home/administrator/Desktop/lab4/parallel/enc.txt";
	char *dec_path = "/home/administrator/Desktop/lab4/parallel/dec.txt";

	char *endptr;
	long num_threads_long = strtol(argv[1], &endptr, 10);

	// Check for valid thread count
	if (*endptr != '\0' || num_threads_long <= 0 || num_threads_long > 100) {
	    printf("Error: Number of threads must be integer between 1 and 100\n");
	    return 1;
	}

	int num_threads = (int)num_threads_long;

	// Clock start
	clock_gettime(CLOCK_MONOTONIC, &start);

	/*******************FREQ COUNT PARALLEL********************************/

	// Array of thread info
	FreqThreadData *threads = malloc(num_threads * sizeof(FreqThreadData));

	// Array of thread ids
	pthread_t *t_ids = malloc(num_threads * sizeof(pthread_t));

	// Get file size
	FILE *f = fopen(path, "rb");
	if (!f) {
		perror("Error opening file!");
		exit(1);
	}
	fseek(f, 0, SEEK_END);
	long f_size = ftell(f);
	fclose(f);

	// Initialise thread info
	for (int i = 0; i < num_threads; i++) {
		threads[i].path = path;
		threads[i].start = f_size * i / num_threads;
		threads[i].end = f_size * (i + 1) / num_threads;
	}

	// Create threads for freq count
	for (int i = 0; i < num_threads; i++) {
		pthread_create(&t_ids[i], NULL, char_freq_count_parallel, &threads[i]);
	}

	int total_freq[ALL_CHAR_COUNT] = {0}; 	// array of total symbols

	// Wait for threads over
	void *retval;
	for (int i = 0; i < num_threads; i++) {
		pthread_join(t_ids[i], &retval);

		// Update total_freq with local_freq from retval
		int *local_freq = (int*)retval;

		for (int j = 0; j < ALL_CHAR_COUNT; j++) {
			total_freq[j] += local_freq[j];
		}
		free(local_freq);
	}

	// Create a nodes array of char with frequency > 0
	int char_count = 0;
	Node **nodes = malloc(ALL_CHAR_COUNT * sizeof(Node*));

	for (int i = 0; i < ALL_CHAR_COUNT; i++) {
		if (total_freq[i] > 0) {
			nodes[char_count] = createNode(i, total_freq[i]);
			char_count++;
		}
	}

	// Decrease array size
	nodes = realloc(nodes, char_count * sizeof(Node*));

/******************* LEAST PART ******************************/

	CharCode **codes = malloc(char_count * sizeof(CharCode*));
	char code[MAX_CODE_SIZE];
	int root_i = 0;

	build_huffman_tree(nodes, char_count);

	get_huffman_codes(nodes[0], 0, code, codes, &root_i);

	// Init thread info for encoding
	EncodeThreadData *encode_threads = malloc(num_threads * sizeof(EncodeThreadData));

	// Unique path for files

	for(int i = 0; i < num_threads; i++) {
		char *fullpath = malloc(256);

		encode_threads[i].char_count = char_count;
		encode_threads[i].codes = codes;
		encode_threads[i].input_path = path;
		snprintf(fullpath, 256, "%s/e_part_%d.txt", res_path_dir, i);
		encode_threads[i].output_path = fullpath;
		encode_threads[i].start = (f_size * i) / num_threads;
		encode_threads[i].end = (f_size * (i + 1))/ num_threads;
	}

	for (int i = 0; i < num_threads; i++) {
		pthread_create(&t_ids[i], NULL, encode_file_parallel, &encode_threads[i]);
	}

	for (int i = 0; i < num_threads; i++) {
		pthread_join(t_ids[i], &retval);
	}

	// Write in result file
	FILE *f_res = fopen(res_path, "wb");

	unsigned char buffer[4096];
	size_t bytes_read;

	for (int i = 0; i < num_threads; i++) {
	    FILE *part = fopen(encode_threads[i].output_path, "rb");
	    while ((bytes_read = fread(buffer, 1, sizeof(buffer), part)) > 0) {
	        fwrite(buffer, 1, bytes_read, f_res);
	    }

	    fclose(part);
	}
	fclose(f_res);

	// Init decoding params
	DecodeThreadData *decode_threads = malloc(num_threads * sizeof(DecodeThreadData));
	// Get headers from encoded file
	FILE *f_h = fopen(res_path, "rb");
	uint32_t size = 0;
	for (int i = 0; i < num_threads; i++) {
		decode_threads[i].input_path = res_path;
		char *fullpath = malloc(256);
		snprintf(fullpath, 256, "%s/d_part_%d.txt", res_path_dir, i);
		decode_threads[i].output_path = fullpath;
		decode_threads[i].root = nodes[0];
		fread(&size, sizeof(uint32_t), 1, f_h);
		decode_threads[i].encoded_count = size;
		fread(&size, sizeof(uint32_t), 1, f_h);
		decode_threads[i].length = size;
		decode_threads[i].start = ftell(f_h);
		fseek(f_h, decode_threads[i].length, SEEK_CUR);
	}
	fclose(f_h);

	// Call threads
	for (int i = 0; i < num_threads; i++) {
		pthread_create(&t_ids[i], NULL, decode_file_parallel, &decode_threads[i]);
	}

	for (int i = 0; i < num_threads; i++) {
		pthread_join(t_ids[i], &retval);
	}

	// Combine files
	// Write in result file
	FILE *f_dec = fopen(dec_path, "wb");

	for (int i = 0; i < num_threads; i++) {
	    FILE *part = fopen(decode_threads[i].output_path, "rb");
	    while ((bytes_read = fread(buffer, 1, sizeof(buffer), part)) > 0) {
	        fwrite(buffer, 1, bytes_read, f_dec);
	    }
	    fclose(part);
	}
	fclose(f_dec);

	// Clock stop
	clock_gettime(CLOCK_MONOTONIC, &end);

	double time_taken = (end.tv_sec - start.tv_sec) +
	                     (end.tv_nsec - start.tv_nsec) / 1e9;

	printf("Total time: %.6f seconds\n", time_taken);

	// Delete part files
	for (int i = 0; i < num_threads; i++) {
	    remove(encode_threads[i].output_path);
		remove(decode_threads[i].output_path);
	    free(encode_threads[i].output_path);
	    free(decode_threads[i].output_path);
	}
	free(encode_threads);
	free(decode_threads);

	free_tree(nodes[0]);
	for (int i = 0; i < char_count; i++) {
	    free(codes[i]);
	}

	free(threads);
	free(t_ids);
	free(nodes);
	return 0;
}

