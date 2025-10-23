#include <stdio.h>
#include <stdlib.h>
#include "huffman.h"


void free_tree(Node *root) {
    if (!root) return;
    free_tree(root->left);
    free_tree(root->right);
    free(root);
}

void print_array(Node **array, int size) {
	for (int i = 0; i < size; i++) {
		printf("{%c : %d} ", array[i]->chr, array[i]->freq);
	}
	printf("\n");
}

void print_tree(
		Node *root,
		int depth
) {
	if (!root) return;
	print_tree(root->left, depth + 1);
	printf("%*s", depth * 5, "");
	if (root->left)
		printf("Level %d; Node: %d\n", depth, root->freq);
	else
		printf("Level %d; Leaf: { %c : %d }\n", depth, root->chr, root->freq);
	print_tree(root->right, depth + 1);
}

