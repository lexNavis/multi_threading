#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "huffman.h"

#define ALL_CHAR_COUNT 256

void get_huffman_codes(
		Node *root,
		int depth,
		char *code,
		CharCode **codes,
		int *i
) {
	if (!root) return;

	// If we have leaf - save result
	if (!root->left && !root->right) {
	        code[depth] = '\0';
	        codes[*i] = malloc(sizeof(CharCode));
	        codes[*i]->chr = root->chr;
	        strcpy(codes[*i]->code, code);
	        (*i)++;
	        return;
	    }
	code[depth] = '0';
	get_huffman_codes(root->left, depth + 1, code, codes, i);

	code[depth] = '1';
	get_huffman_codes(root->right, depth + 1, code, codes, i);
}

Node* createNode(
		unsigned char chr,
		int freq
) {
	Node* newNode = malloc(sizeof(Node));
    if (!newNode) {
        fprintf(stderr, "Memory allocation failed for Node!\n");
        exit(1);
    }
	newNode->chr = chr;
	newNode->freq = freq;
	newNode->left = newNode->right = NULL;
	return newNode;
}

void swap(Node **a, Node **b) {
	Node *t = *a;
	*a = *b;
	*b = t;
}

void heapify_up(
		Node **nodes,
		int child
) {
	if (child == 0) return;

	int parent = (child - 1) / 2;
	if (nodes[child]->freq < nodes[parent]->freq) {
		swap(&nodes[parent], &nodes[child]);
		heapify_up(nodes, parent);
	}
}

// Recursive algorithm for ordering all elems in heap
void heapify_down(
		Node **nodes,
		int size,
		int parent
) {
	// Get index of left, right child and parent
	int left = 2 * parent + 1;
	int right = 2 * parent + 2;
	// What next node were are working with
	int cur_target = parent;

	// Find out, if the heap is unordered
	// If parent is more than one of children (and this child exists)
	// Then swap them and repeat for new position of parent
	// If not, exit (remaining part is OK)

	if (left < size && (nodes[cur_target]->freq > nodes[left]->freq)) cur_target = left;
	// If right node is less than left one
	if (right < size && (nodes[cur_target]->freq > nodes[right]->freq)) cur_target = right;
	// No swapping - leave recursion
	if (cur_target == parent) return;

	swap(&nodes[parent], &nodes[cur_target]);
	heapify_down(nodes, size, cur_target);
}

void make_heap(
		Node **nodes,
		int size
) {
	// size/2 - 1 start from last level - 1
	for (int i = (size/2) - 1; i >= 0; i--) {
		heapify_down(nodes, size, i);
	}
}

void build_huffman_tree(
		Node **nodes,
		int size
){
	make_heap(nodes, size);

	// While we have at least 2 unsorted elems
	while (size > 1) {

		Node *min1 = nodes[0];
		nodes[0] = nodes[--size];
		heapify_down(nodes, size, 0);

		Node *min2 = nodes[0];
		nodes[0] = nodes[--size];
		heapify_down(nodes, size, 0);

		// Create a parent with min1 min2 as children
		Node *parent = malloc(sizeof(Node));
		// 0 as default val
		parent->chr = 0;
		parent->freq = min1->freq + min2->freq;
		parent->left = min1;
		parent->right = min2;

		// Insert node in heap
		nodes[size] = parent;
		// Fix it
		heapify_up(nodes, size++);

	}
}

Node** char_freq_count(char* path, int *char_count) {
	// Stores frequencies of symbols
	// chars[i] -> freq of char i

	FILE *f = fopen(path, "rb");
	size_t bytes_read = 0;

	if(!f) {
		perror("fopen failed!");
		exit(1);
	}

	// We will read the file byte by byte, incrementing i elem of chars array
	// If we find new char, inc char count
	int *all_chars = malloc(ALL_CHAR_COUNT * sizeof(int));
	unsigned char cur_char = 0;

	while ((bytes_read = (fread(&cur_char, 1, 1, f))) == 1) {
		// If we find a new char
		if (all_chars[cur_char] == 0) (*char_count)++;
		all_chars[cur_char]++;
	}

	// Now we have to move non-zero chars to array of nodes
	// It will be input data for min-heap maker
	Node **nodes = malloc((*char_count) * sizeof(Node*));

	// Current position in array
	int cur_pos = 0;
	for (int i = 0; i < ALL_CHAR_COUNT; i++) {
		if (all_chars[i] > 0) {
			// Store symbol and frequency
			nodes[cur_pos++] = createNode(i, all_chars[i]);
		}
	}

	fclose(f);
	free(all_chars);
	return nodes;
}

void* char_freq_count_parallel(void *arg) {
	FreqThreadData *data = (FreqThreadData *)arg;
	FILE *f = fopen(data->path, "rb");
	size_t bytes_read = 0;

	if(!f) {
		perror("fopen failed!");
		exit(1);
	}

	int *all_chars = calloc(ALL_CHAR_COUNT, sizeof(int));
	unsigned char cur_char = 0;

	// Move to start position
	fseek(f, data->start, SEEK_SET);

	// Read until end position
	while ((bytes_read = (fread(&cur_char, 1, 1, f))) == 1 && ftell(f) <= data->end) {
		all_chars[cur_char]++;
	}
	return (void*)all_chars;
}
