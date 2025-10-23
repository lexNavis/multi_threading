#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "huffman.h"

char* get_code(unsigned char chr, CharCode **codes, int char_count) {
    for (int i = 0; i < char_count; i++) {
        if (codes[i]->chr == chr) {
            return codes[i]->code;
        }
    }
    return NULL;
}

void encode_file(
		char* path_s,
		char* path_d,
		CharCode **codes,
		int char_count
) {
	FILE *f_s = fopen(path_s, "rb");	// file source
	FILE *f_d = fopen(path_d, "wb");	// file with encoded contents

	if (!f_s || !f_d) {
		perror("failed to open files!");
		exit(1);
	}

	size_t bytes_read = 0;
	unsigned char cur_chr = 0;			// current symbol for decoding
	char *code = NULL;					// code of current symbol

	unsigned char code_acc = 0; 		// code accumulator
	int bit_count = 0;			  		// active bits in code_acc

	// Get size of source file
	fseek(f_s, 0, SEEK_END);
	uint32_t source_size = ftell(f_s);
	fseek(f_s, 0, SEEK_SET);

	// And write it as header to encoded file
	fwrite(&source_size, sizeof(source_size), 1, f_d);

	// Read file byte by byte
	while((bytes_read = fread(&cur_chr, 1, 1, f_s)) == 1) {
		if ((code = get_code(cur_chr, codes, char_count)) == NULL) {
			fprintf(stderr, "Error! Symbol %c not found!\n", cur_chr);
			exit(1);
		}
		int i = 0;

		while(code[i] != '\0') {
			// free space for new bit
			code_acc = code_acc << 1;
			if (code[i] == '1') {
				// add 1 to last bit if needed
				code_acc = code_acc | 1;
			}
			i++;
			bit_count++;
			// if byte is filled, write in file
			if (bit_count == 8) {
				fwrite(&code_acc, 1, 1, f_d);
				code_acc = 0;
				bit_count = 0;
			}
		}
	}
	// add zeros, if code_acc wasn't full
	if (bit_count > 0) {
		code_acc <<= (8 - bit_count);
		fwrite(&code_acc, 1, 1, f_d);
	}

	fclose(f_s);
	fclose(f_d);
}

void* encode_file_parallel(void* arg) {
	EncodeThreadData *data = (EncodeThreadData*)arg;
	FILE *f_s = fopen(data->input_path, "rb");	// file source
	FILE *f_d = fopen(data->output_path, "wb");	// file with encoded contents

	if (!f_s || !f_d) {
		perror("failed to open files!");
		exit(1);
	}

	// Move to our part
	fseek(f_s, data->start, SEEK_SET);

	size_t bytes_read = 0;
	unsigned char cur_chr = 0;			// current symbol for decoding
	char *code = NULL;					// code of current symbol

	unsigned char code_acc = 0; 		// code accumulator
	int bit_count = 0;			  		// active bits in code_acc

	// Write header info
	// Encoded byte count
	uint32_t encoded_bytes = data->end - data->start;
	fwrite(&encoded_bytes, sizeof(uint32_t), 1, f_d);

	// Count of bytes, which store encoded bytes
	uint32_t encoded_size = 0;
	fwrite(&encoded_size, sizeof(uint32_t), 1, f_d);

	// Read file byte by byte
	while(ftell(f_s) < data->end && (bytes_read = fread(&cur_chr, 1, 1, f_s)) == 1) {
		if ((code = get_code(cur_chr, data->codes, data->char_count)) == NULL) {
			fprintf(stderr, "Error! Symbol %c not found!\n", cur_chr);
			exit(1);
		}
		int i = 0;

		while(code[i] != '\0') {
			// free space for new bit
			code_acc = code_acc << 1;
			if (code[i] == '1') {
				// add 1 to last bit if needed
				code_acc = code_acc | 1;
			}
			i++;
			bit_count++;
			// if byte is filled, write in file
			if (bit_count == 8) {
				fwrite(&code_acc, 1, 1, f_d);
				encoded_size++;
				code_acc = 0;
				bit_count = 0;
			}
		}
	}

	if (bit_count > 0) {
	    code_acc <<= (8 - bit_count);  // добиваем нулями справа
	    fwrite(&code_acc, 1, 1, f_d);
	    encoded_size++;
	}

	// Update encoded bytes size
	fseek(f_d, 4, SEEK_SET);
	fwrite(&encoded_size, sizeof(uint32_t), 1, f_d);

	fclose(f_s);
	fclose(f_d);


	return NULL;
}

void decode_file(
    char *path_s,
    char *path_d,
    Node *root
) {
    FILE *f_s = fopen(path_s, "rb");
    FILE *f_d = fopen(path_d, "wb");

    if (!f_s || !f_d) {
        perror("failed to open files!");
        exit(1);
    }

    uint32_t f_size = 0;
    if (fread(&f_size, sizeof(f_size), 1, f_s) != 1) {
        fprintf(stderr, "Failed to read file size header!\n");
        exit(1);
    }

    Node *cur_node = root;
    uint32_t decoded_chars = 0;
    unsigned char cur_char = 0;

    while (decoded_chars < f_size) {
        if (fread(&cur_char, 1, 1, f_s) != 1) {
            fprintf(stderr, "Failed to read byte!\n");
            exit(1);
        }

        for(int i = 0; i < 8 && decoded_chars < f_size; i++) {
            if (cur_node == NULL) {
                fprintf(stderr, "ERROR: Reached NULL node in tree!\n");
                exit(1);
            }

            cur_node = ((cur_char >> 7) & 1) ? cur_node->right : cur_node->left;
            cur_char <<= 1;

            if (cur_node != NULL && !cur_node->left && !cur_node->right) {
                fwrite(&cur_node->chr, 1, 1, f_d);
                cur_node = root;
                decoded_chars++;

                if (decoded_chars >= f_size) {
                    break;
                }
            }
        }
    }

    fclose(f_s);
    fclose(f_d);
}

void* decode_file_parallel(void* arg) {

	DecodeThreadData *data = (DecodeThreadData*)arg;

	FILE *f_s = fopen(data->input_path, "rb");	// encoded file
	FILE *f_d = fopen(data->output_path, "wb");	// decoded result

	if (!f_s || !f_d) {
		perror("failed to open files!");
		exit(1);
	}

	// Move to start
	fseek(f_s, data->start, SEEK_SET);

	// Save root
	Node *cur_node = data->root;

	// Count of decoded chars
	uint32_t decoded_chars = 0;

	// Current char
	unsigned char cur_char = 0;

	while (decoded_chars < data->encoded_count) {
		// Read one byte of data
		if (fread(&cur_char, 1, 1, f_s) != 1) {
			fprintf(stderr, "Failed to read byte!\n");
			exit(1);
		}
		// Walk through this byte
		for(int i = 0; i < 8 && decoded_chars < data->encoded_count; i++) {
		    if (cur_node == NULL) {
		        fprintf(stderr, "ERROR: Invalid bit sequence!\n");
		        exit(1);
		    }

		    cur_node = ((cur_char >> 7) & 1) ? cur_node->right : cur_node->left;
		    cur_char <<= 1;

		    if (cur_node && !cur_node->left && !cur_node->right) {
		        fwrite(&cur_node->chr, 1, 1, f_d);
		        cur_node = data->root;
		        decoded_chars++;
		    }
		}

	}
	fclose(f_s);
	fclose(f_d);

	return NULL;
}

