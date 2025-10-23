/*
 * huffman.h
 *
 *  Created on: 14 окт. 2025 г.
 *      Author: administrator
 */

#ifndef HUFFMAN_H_
#define HUFFMAN_H_

#define MAX_CODE_SIZE 256

struct ThreadArgs {
	int *array;
	int start_index;
	int end_index;
	int local_max;
};

typedef struct Node {
	unsigned char chr;
	int freq;
	struct Node *left;
	struct Node *right;
}Node;

typedef struct CharCode {
	unsigned char chr;
	char code[MAX_CODE_SIZE];
}CharCode;

// Parallel structures

typedef struct {
    char *path;
    long start;         // start position
    long end;           // end position
} FreqThreadData;

typedef struct {
    char *input_path;   // входной файл
    long start;         // начало блока
    long end;           // конец блока
    char *output_path;  // выходной файл
    CharCode **codes;   // таблица кодов Хаффмана
    int char_count;     // размер таблицы
} EncodeThreadData;

typedef struct {
    char *input_path;
    char *output_path;
    long encoded_count; // how many bytes are encoded
    long start;        	// начало в закодированном файле
    long length;       	// длина участка в байтах
    Node *root;
} DecodeThreadData;

Node* createNode(
		unsigned char chr,
		int freq
);

Node** char_freq_count(char* path, int *char_count);

void print_array(Node **array, int size);

void print_tree(
		Node *root,
		int depth
);

void make_heap(
		Node **nodes,
		int size
);

void build_huffman_tree(
		Node **nodes,
		int size
);

void get_huffman_codes(
		Node *root,
		int depth,
		char *code,
		CharCode **codes,
		int *i
);

void encode_file(
		char* path_s,
		char* path_d,
		CharCode **codes,
		int char_count
);

void decode_file(
		char *path_s,
		char *path_d,
		Node *root
);

void free_tree(Node *root);

// Parallel funcs
void* char_freq_count_parallel(void *arg);
void* encode_file_parallel(void* arg);
void* decode_file_parallel(void* arg);

#endif /* HUFFMAN_H_ */
