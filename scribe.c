#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

void print_usage_instructions() { 
	printf("Usage: scribe [FLAG][VALUE] ... [FLAG][VALUE]\n\n");
	printf("Flags include:\n");
	printf("\t--input, -i     \tthe Markdown files to be read and transpiled.\n");
	printf("\t--output, -o    \tthe names of the HTML files to be created\n");
	printf("\t                \tfrom those files specified by \"--input\".\n");
	printf("\t--stylesheet, -s\t(optional) the stylesheet to be linked in the\n");
	printf("\t                \thead section of the output files.\n\n");
	printf("Dave 2025\n");
}

enum ScribeCode {
	SCRIBE_NONE,
	SCRIBE_OK,
	SCRIBE_NULL_POINTER,
	SCRIBE_BAD_TOKEN,
	SCRIBE_UNKNOWN_ARGUMENT,
	SCRIBE_HELP_FLAG,
	SCRIBE_MALLOC_FAILURE,
	SCRIBE_REALLOC_FAILURE,
	SCRIBE_IMPOSSIBLE_STATE,
	SCRIBE_PARAMETER_VALUE_BEFORE_PARAMETER_SPECIFIED
};

#define DEFINED_RUNTIME_ARGUMENTS 3
enum RuntimeArgumentType { 
	RUNTIME_ARGUMENT_INPUT_FILES,	// runtime_arguments[0]
	RUNTIME_ARGUMENT_OUTPUT_FILES,
	RUNTIME_ARGUMENT_CSS_STYLESHEET,
	RUNTIME_ARGUMENT_NONE
}; 

struct RuntimeArgument {
	void *data;			// 8 byte aligned
	enum RuntimeArgumentType type;	// 4 bytes, most likely 
	unsigned short length;		// 2 byte aligned
	unsigned short capacity;	// 2 bytes
};

// Use just 2 tags (previous, current) at a time to keep track of context. 
// If more are needed, then use a stack.
enum TagType {   
	TAG_NONE,
	TAG_PARAGRAPH,          TAG_PARAGRAPH_CLOSE,
	TAG_A,                  TAG_A_CLOSE,
	TAG_UNORDERED_LIST,     TAG_UNORDERED_LIST_CLOSE,
	TAG_ORDERED_LIST,       TAG_ORDERED_LIST_CLOSE,
	TAG_LIST_ITEM,          TAG_LIST_ITEM_CLOSE,
	TAG_DEFLIST,            TAG_DEFLIST_CLOSE,
	TAG_DEFLIST_TERM,       TAG_DEFLIST_TERM_CLOSE,
	TAG_DEFLIST_DEFINITION, TAG_DEFLIST_DEFINITION_CLOSE,
	TAG_IMG,                TAG_IMG_CLOSE,
	TAG_ITALIC,             TAG_ITALIC_CLOSE,
	TAG_BOLD,               TAG_BOLD_CLOSE,
	TAG_UNDERLINE,          TAG_UNDERLINE_CLOSE,
	TAG_TABLE,              TAG_TABLE_CLOSE,
	TAG_TABLE_ROW,          TAG_TABLE_ROW_CLOSE,
	TAG_TABLE_DETAIL,       TAG_TABLE_DETAIL_CLOSE,
	TAG_TABLE_HEADER,       TAG_TABLE_HEADER_CLOSE,
	TAG_BREAK,
	TAG_HORIZONTAL_RULE
}; 

enum ScribeCode runtime_argument_init(struct RuntimeArgument *arguments, unsigned char length) { 
	if (arguments == NULL) return SCRIBE_NULL_POINTER; 

	for (unsigned char i = 0; i < length; i++) {
		arguments[i].length = 0;
		arguments[i].capacity = 5; 
		arguments[i].type = i; 
		switch (i) {
			case RUNTIME_ARGUMENT_INPUT_FILES:
				arguments[i].data = malloc(arguments[i].capacity * sizeof(char*));
				if (arguments[i].data == NULL) {
					fprintf(stderr, "[runtime_argument_init] Failed to allocate %zu bytes for the initial length of the data buffer for the input files.\n", arguments[i].capacity * sizeof(char*));
					return SCRIBE_MALLOC_FAILURE;
				}
				break; 
			
			case RUNTIME_ARGUMENT_OUTPUT_FILES:
				arguments[i].data = malloc(arguments[i].capacity * sizeof(char*));
				if (arguments[i].data == NULL) {
					fprintf(stderr, "[runtime_argument_init] Failed to allocate %zu bytes for the initial length of the data buffer for the output files.\n", arguments[i].capacity * sizeof(char*));
					return SCRIBE_MALLOC_FAILURE;
				}
				break;

			case RUNTIME_ARGUMENT_CSS_STYLESHEET:
				arguments[i].data = malloc(arguments[i].capacity * sizeof(char*));
				if (arguments[i].data == NULL) {
					fprintf(stderr, "[runtime_argument_init] Failed to allocate %zu bytes for the initial length of the data buffer for the stylesheets.\n", arguments[i].capacity * sizeof(char*));
					return SCRIBE_MALLOC_FAILURE;
				}

				break; 

			default:
				fprintf(stderr, "[runtime_argument_init] Impossible state entered.\n");
				return SCRIBE_IMPOSSIBLE_STATE;
				break;
		}
	}
	
	return SCRIBE_OK;
}

enum ScribeCode parse_runtime_arguments(struct RuntimeArgument *arguments, char **argv, int argc) {
	if (arguments == NULL) {
		fprintf(stderr, "[parse_runtime_arguments] Cannot use a RuntimeArgument pointer that points to NULL.\n");
		return SCRIBE_NULL_POINTER;
	}
	
	char c = 0;
	unsigned char hyphens = 0; 
	char *current_token = NULL;
	size_t current_token_length = 0;
	struct RuntimeArgument *current_argument = &(arguments[0]);
	enum RuntimeArgumentType current_argument_type = RUNTIME_ARGUMENT_NONE;
	void *realloc_ptr = NULL;
	for (unsigned char i = 1; i < argc; i++) {
		current_token = argv[i];
		hyphens = 0; 
		// Count the number of hyphens that prefix the token to ascertain whether or not it
		// is a flag or a value for a flag.
		while(current_token[hyphens] == '-') {
			hyphens++; 
			if (hyphens >= 3) {
				fprintf(stderr, "[parse_runtime_arguments] Command line tokens may not begin with more than 2 consecutive hyphens. The token \"%s\" is invalid.\n", current_token);
				return SCRIBE_BAD_TOKEN;
			}
		}

		switch (hyphens) { 
			// Case: token is a value to which a flag should be set
			case 0:
				printf("DEBUG: entered case 0 for hyphens.\n");
				// Case: Accumulating pointers within argv for names of input/output/stylesheet files. 
				if (current_argument_type == RUNTIME_ARGUMENT_INPUT_FILES  ||
				    current_argument_type == RUNTIME_ARGUMENT_OUTPUT_FILES || 
				    current_argument_type == RUNTIME_ARGUMENT_CSS_STYLESHEET) {
					// Ensure sufficient space to continue indexing
					if (current_argument->length >= current_argument->capacity) {
						// Reallocate memory 
						current_argument->capacity *= 2; 
						realloc_ptr = realloc(current_argument->data, current_argument->capacity * sizeof(char*));
						if (realloc_ptr == NULL) { 
							fprintf(stderr, "[parse_command_line_arguments] Failed to reallocate memory to accomodate the specified input files. Maybe the system is low on memory?\n");
							return SCRIBE_REALLOC_FAILURE; 
						}

						// Update pointers
						current_argument->data = realloc_ptr;
					}

					// Add item to index
					memcpy(current_argument->data + (current_argument->length * sizeof(char*)), &(argv[i]), sizeof(char*));
					current_argument->length++;
				}

				// Case: A value that is assignable to a parameter is specified before the parameter to which it belongs is specified. 
				//       If it has a certain file extension, it can be inferred the parameter to which it belongs.
				else if (current_argument_type == RUNTIME_ARGUMENT_NONE) { 
					printf("DEBUG: current_argument_type is RUNTIME_ARGUMENT_NONE, trying to perform inference.\n");
					current_token_length = strlen(current_token);
					if (current_token_length < 4) {
						fprintf(stderr, "[parse_command_line_arguments] The token \"%s\" was provided before the specification of the parameter to which it belongs. Whether or not this token is an input file, output file, or a stylesheet cannot be inferred because it is too short to possibly store a filename ending with \".md\", \".html\", or \".css\".\n", current_token);
						return SCRIBE_PARAMETER_VALUE_BEFORE_PARAMETER_SPECIFIED;
					}
					
					// Inference: this is an input file
					if (strcmp(current_token + (current_token_length - 3), ".md") == 0) { 
						printf("DEBUG: inferred that \"%s\" is an input file (.md)\n", current_token);
						// Set current_argument pointer to the relevant struct
						current_argument = &(arguments[RUNTIME_ARGUMENT_INPUT_FILES]); 

						// Ensure sufficient space to continue indexing
						if (current_argument->length >= current_argument->capacity) {
							printf("DEBUG: there is insufficient memory and realloc must be called. Capacity is %hu and length is %hu.\n", current_argument->capacity, current_argument->length);
							// Reallocate memory 
							current_argument->capacity *= 2; 
							realloc_ptr = realloc(current_argument->data, current_argument->capacity * sizeof(char*));
							if (realloc_ptr == NULL) { 
								fprintf(stderr, "[parse_command_line_arguments] Failed to reallocate memory to accomodate the specified input files. Maybe the system is low on memory?\n");
								return SCRIBE_REALLOC_FAILURE; 
							}
							// Update pointers
							current_argument->data = realloc_ptr;
						}
		
						// Add item to index
						printf("DEBUG: trying to call memcpy.\n");
						memcpy(current_argument->data + (current_argument->length * sizeof(char*)), &(argv[i]), sizeof(char*));
						printf("DEBUG: call to memcpy succeeded.\n");
						current_argument->length++;	
					} 

					// Inference: this is a stylesheet 
					else if (current_token_length >= 5 && strcmp(current_token + (current_token_length - 4), ".css") == 0) { 
						printf("DEBUG: inferred that \"%s\" is a CSS file (.css)\n", current_token);
						// Set current_argument pointer to the relevant struct
						current_argument = &(arguments[RUNTIME_ARGUMENT_CSS_STYLESHEET]); 

						// Ensure sufficient space to continue indexing
						if (current_argument->length >= current_argument->capacity) {
							// Reallocate memory 
							current_argument->capacity *= 2; 
							realloc_ptr = realloc(current_argument->data, current_argument->capacity * sizeof(char*));
							if (realloc_ptr == NULL) { 
								fprintf(stderr, "[parse_command_line_arguments] Failed to reallocate memory to accomodate the specified input files. Maybe the system is low on memory?\n");
								return SCRIBE_REALLOC_FAILURE; 
							}

							// Update pointers
							current_argument->data = realloc_ptr;
						}
	
						// Add item to index
						memcpy(current_argument->data + (current_argument->length * sizeof(char*)), &(argv[i]), sizeof(char*));
						current_argument->length++;	
					}

					// Inference: this is an output file
					else if (current_token_length >= 6 && strcmp(current_token + (current_token_length - 5), ".html") == 0) {  
						printf("DEBUG: inferred that \"%s\" is an output file (.html)\n", current_token);
						// Set current_argument pointer to the relevant struct
						current_argument = &(arguments[RUNTIME_ARGUMENT_OUTPUT_FILES]); 

						// Ensure sufficient space to continue indexing
						if (current_argument->length >= current_argument->capacity) {
							// Reallocate memory 
							current_argument->capacity *= 2; 
							realloc_ptr = realloc(current_argument->data, current_argument->capacity * sizeof(char*));
							if (realloc_ptr == NULL) { 
								fprintf(stderr, "[parse_command_line_arguments] Failed to reallocate memory to accomodate the specified input files. Maybe the system is low on memory?\n");
								return SCRIBE_REALLOC_FAILURE; 
							} 
							// Update pointers
							current_argument->data = realloc_ptr;
						}

						// Add item to index
						memcpy(current_argument->data + (current_argument->length * sizeof(char*)), &(argv[i]), sizeof(char*));
						current_argument->length++;	
					}

					// No inference can be made !
					else {
						fprintf(stderr, "[parse_command_line_arguments] The token \"%s\" was provided before the parameter to which it is assignable was specified. The program tried to infer to which this parameter this value belongs; however, inference failed, because the file does not end with \".md\", \".html\", or \".css\".\n", current_token);
						return SCRIBE_PARAMETER_VALUE_BEFORE_PARAMETER_SPECIFIED;
					}
				} 
				
				// Case: unimplemented type code
				else { 
					fprintf(stderr, "[parse_command_line_arguments] Type %d is unimplemented or unknown for the current parameter. The value \"%s\" cannot be assigned to any runtime argument, because the parameter to which it belongs is unimplemented or unknown.\n", current_argument_type, current_token);
					return SCRIBE_UNKNOWN_ARGUMENT;
				}

				break;
				
			// Case: token is a short-form flag identifier (e.g. "-i")
			case 1:
				current_token_length = strlen(current_token);
				if (current_token_length != 2) { 
					fprintf(stderr, "[parse_command_line_arguments] Short-form flag identifiers must be exactly 2 characters long. Short-form flag identifier \"%s\" is invalid.\n", current_token);
					return SCRIBE_BAD_TOKEN;
				}

				switch(current_token[1]) { 
					case 'i':
						current_argument = &(arguments[RUNTIME_ARGUMENT_INPUT_FILES]);
						current_argument_type = RUNTIME_ARGUMENT_INPUT_FILES;
						break;

					case 'o':
						current_argument = &(arguments[RUNTIME_ARGUMENT_OUTPUT_FILES]);
						current_argument_type = RUNTIME_ARGUMENT_OUTPUT_FILES;
						break; 

					case 's':
						current_argument = &(arguments[RUNTIME_ARGUMENT_CSS_STYLESHEET]);
						current_argument_type = RUNTIME_ARGUMENT_CSS_STYLESHEET;
						break; 

					case 'h': 
						print_usage_instructions();
						return SCRIBE_HELP_FLAG;
						break;

					default:
						fprintf(stderr, "[parse_command_line_arguments] Short-form flag identifier \"%c\" is either unimplemented or undefined. Use \"scribe --help\" or \"scribe -h\" to get a list of defined parameters.\n", current_token[1]);
						return SCRIBE_UNKNOWN_ARGUMENT;			
						break;
				}
				break; 
			
			// Case: token is a long-form flag identifier (e.g. "--input")
			case 2:
				current_token += 2;	// dial pointer forward 2 bytes to skip hyphens in string comparison
				if (strcmp(current_token, "input") == 0) {
					current_argument = &(arguments[RUNTIME_ARGUMENT_INPUT_FILES]); 
					current_argument_type = RUNTIME_ARGUMENT_INPUT_FILES;						
					break;
				}
				else if (strcmp(current_token, "output") == 0) {
					current_argument = &(arguments[RUNTIME_ARGUMENT_OUTPUT_FILES]);
					current_argument_type = RUNTIME_ARGUMENT_OUTPUT_FILES;
					break; 
				}
				else if (strcmp(current_token, "stylesheet") == 0) {
					current_argument = &(arguments[RUNTIME_ARGUMENT_CSS_STYLESHEET]);
					current_argument_type = RUNTIME_ARGUMENT_CSS_STYLESHEET;
					break;
				}
				else if (strcmp(current_token, "help") == 0) { 
					print_usage_instructions();
					return SCRIBE_HELP_FLAG;
				}
				else {
					fprintf(stderr, "[parse_command_line_arguments] Unknown long-form identifier \"%s\". Use \"scribe --help\" or \"scribe -h\" to get a list of parameters.\n", current_token);
					return SCRIBE_UNKNOWN_ARGUMENT;
				}

				break;
			
			// Case: something other than what is expected has happened. This is an erroneous state.
			default:
				fprintf(stderr, "[parse_command_line_arguments] Command line tokens may only have 0, 1, or 2 hyphens prefixing them. The token \"%s\" is invalid as it has more.\n", current_token);
				return SCRIBE_BAD_TOKEN;
				break;
		}
	}

	return SCRIBE_OK;

}

int main(int argc, char **argv) {  
	printf("The size of the RuntimeArgumentType enum is %zu bytes.\n", sizeof(enum RuntimeArgumentType));
	printf("argc is %d.\n", argc);
	if (argc < 4) { 
		print_usage_instructions();
		return 1;
	}
	
	// Ensure memory is properly initialized
	enum ScribeCode return_code = SCRIBE_NONE;
	struct RuntimeArgument runtime_arguments[DEFINED_RUNTIME_ARGUMENTS]; 
	if (runtime_argument_init(runtime_arguments, DEFINED_RUNTIME_ARGUMENTS) != SCRIBE_OK) { 
		// Free dynamically allocated memory if something went wrong.
		for (unsigned char i = 0; i < DEFINED_RUNTIME_ARGUMENTS; i++) {
			if (runtime_arguments[i].data == NULL) 
				continue;

			free(runtime_arguments[i].data);
		} 
		return 1;
	}
		
	// Parse command line arguments
	return_code = parse_runtime_arguments(runtime_arguments, argv, argc);
	if (return_code != SCRIBE_OK) {
		// Free dynamically allocated memory
		for (unsigned char i = 0; i < DEFINED_RUNTIME_ARGUMENTS; i++) { 
			if (runtime_arguments[i].data == NULL)
				continue;
			
			free(runtime_arguments[i].data);
		}

		// Do not display additional error information if the user asked for the usage help.
		if (return_code == SCRIBE_HELP_FLAG)
			return 1;

		fprintf(stderr, "The command line arguments provided are erroneous or presented in a manner that cannot be parsed.\n");
		return 1;
	}
	
	// Preview that correct results were gathered for parsing
	for (unsigned char i = 0; i < DEFINED_RUNTIME_ARGUMENTS; i++) { 
		switch (i) {
			case RUNTIME_ARGUMENT_INPUT_FILES:
				printf("Input files:\n");
				break;

			case RUNTIME_ARGUMENT_OUTPUT_FILES:
				printf("Output files:\n");
				break; 

			case RUNTIME_ARGUMENT_CSS_STYLESHEET: 
				printf("Stylesheets:\n");
				break;

			default:
				fprintf(stderr, "Impossible state reached.\n"); 
				break;
		}

		if (i == RUNTIME_ARGUMENT_INPUT_FILES || i == RUNTIME_ARGUMENT_OUTPUT_FILES || i == RUNTIME_ARGUMENT_CSS_STYLESHEET) {
			char **indexable_data_buffer = (char**) runtime_arguments[i].data;
			for (unsigned char j = 0; j < runtime_arguments[i].length; j++) 
				printf("\t%d. %s\n", (int) j + 1, indexable_data_buffer[j]);
		}
	}
	
	// Free dynamically allocated memory for arguments
	for (unsigned char i = 0; i < DEFINED_RUNTIME_ARGUMENTS; i++) {
		if (runtime_arguments[i].data == NULL)
			continue; 

		free(runtime_arguments[i].data);
	}
	return 0;
}
