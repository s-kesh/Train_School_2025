#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

typedef struct {
    int xsize;
    int ysize;
    int zsize;
} array_size;

void print_characters_from_string(const char *str, const int len) {
    printf("First %d characters:\n", len);
    for (int i = 0; i < len; i++) {
        printf("%c", *str++);
    }
    printf("\n");
}

size_t fast_atof(char *s, double *num) {
    double result = 0.0, frac = 0.0;
    int sign = 1, exp = 0, frac_len = 0;

    char *start_cursor = s;

    // Handle sign
    if (*s == '-') {
        sign = -1;
        s++;
    }
    else if (*s == '+')
        s++;

    // Parse integer part
    while (*s >= '0' && *s <= '9')
        result = result * 10 + (*s++ - '0');

    // Parse fractional part
    if (*s == '.') {
        s++;
        while (*s >= '0' && *s <= '9') {
            frac = frac * 10 + (*s++ - '0');
            frac_len++;
        }
    }

    result += frac * pow(10.0, -frac_len);

    // Parse exponent part
    if (*s == 'e' || *s == 'E') {
        s++;
        int exp_sign = 1;
        if (*s == '-') {
            exp_sign = -1;
            s++;
        }
        else if (*s == '+')
            s++;
        while (*s >= '0' && *s <= '9')
            exp = exp * 10 + (*s++ - '0');

        result *= pow(10.0, exp*exp_sign);
    }
    *num = sign * result;
    return s - start_cursor;
}

static char* parse_complex_number(char *str, double *real, double *img) {
    // Format: '/s+(real,img)'
    // Pointer to the start of the string
    char *p = (char *)str;
    size_t length = 0;

    // Skip leading spaces
    while (*p == ' ') p++;

    if (*p != '(') return NULL;
    p++; // Skip opening parenthes

    length = fast_atof(p, real);
    if (length == 0) return NULL;
    p += length; // skip to end of real part
    if (*p != ',') return NULL;
    p++; // Skip comma

    length = fast_atof(p, img);
    if (length == 0) return NULL;
    p += length; // skip to end of imaginary part
    if (*p != ')') return NULL;
    p++; // Skip closing parenthes

    return p; // Return pointer to next character after complex number
}

int write_bin_file(const char *filename, const double *data, size_t size) {
    FILE *bin_file = fopen(filename, "wb");
    if (!bin_file) {
        fprintf(stderr, "Failed to open output file: %s\n", filename);
        return 0;
    }

    fwrite(data, sizeof(double), 2*size, bin_file);
    fclose(bin_file);
    return 1;
}

static char* parse_metadata(char *file_data, size_t file_size, const char *meta_filename, array_size *array_size) {
    FILE *meta_file = fopen(meta_filename, "w");
    if (!meta_file) {
        fprintf(stderr, "Failed to open metadata file: %s\n", meta_filename);
        return NULL;
    }

    // Parse metadata from file_data and write to meta_file
    char *cursor = file_data;
    char *line_end = NULL;
    int line_count = 0;

    for (line_count = 0; line_count < 25 && cursor < file_data + file_size; ++line_count) {
        line_end = strchr(cursor, '\n');
        if (!line_end)
            line_end = file_data + file_size;
        size_t line_len = line_end - cursor;
        // Write the line to the meta file (including newline)
        if (fwrite(cursor, 1, line_len + (line_end < file_data + file_size ? 1 : 0), meta_file) == 0) {
            printf("Failed to write to metadata file");
            fclose(meta_file);
            return NULL;
        }

        // Read xsize, ysize and zsize from line 21
        if (line_count == 21) {
            if (sscanf(cursor, "%*f\t%*f\t%*f\t%*f\t%*f\t%*f\t%d\t%d\t%d\n",
                &array_size->xsize, &array_size->ysize, &array_size->zsize) != 3) {
                printf("Failed to parse line 21");
                fclose(meta_file);
                return NULL;
            }
        }
        cursor = line_end + 1;
    }

    fclose(meta_file);

    if (line_count < 25) {
        fprintf(stderr, "Warning: Input file has fewer than 25 lines of metadata.\n");
    }
    return cursor;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input_file> <output_file>\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Open input file
    int fd = open(argv[1], O_RDONLY);
    if (fd == -1) {
        fprintf(stderr, "Failed to open input file: %s\n", argv[1]);
        return EXIT_FAILURE;
    }
    // File Size
    struct stat st;
    if (fstat(fd, &st) == -1) {
        fprintf(stderr, "Failed to get file size: %s\n", argv[1]);
        close(fd);
        return EXIT_FAILURE;
    }
    size_t filesize = st.st_size;

    // Map the file to memory
    char *file_data = mmap(NULL, filesize, PROT_READ, MAP_PRIVATE, fd, 0);
    if (file_data == MAP_FAILED) {
        fprintf(stderr, "Failed to map file to memory: %s\n", argv[1]);
        close(fd);
        return EXIT_FAILURE;
    }

    // Close the file after mapping it to memory
    close(fd);

    // Create Output Files
    char binfile[256], metafile[256];
    snprintf(binfile, sizeof(binfile), "%s.bin", argv[2]);
    snprintf(metafile, sizeof(metafile), "%s.meta", argv[2]);

    // First, need to read the metadata
    array_size asize;
    char *data_start = parse_metadata(file_data, filesize, metafile, &asize);
    if (!data_start) {
        fprintf(stderr, "Failed to parse metadata\n");
        munmap(file_data, filesize);
        return EXIT_FAILURE;
    }

    // We should have xsize*ysize*zsize elements
    size_t total_elements = (size_t)(asize.xsize * asize.ysize * asize.zsize);
    double *elements = malloc(2 * total_elements * sizeof(double));

    char *cursor = data_start;
    size_t element_index = 0;
    while (element_index < total_elements) {
        char *next_cursor = parse_complex_number(cursor,
            &elements[2 * element_index], &elements[2 * element_index + 1]);
        if (!next_cursor) {
            printf("Failed to parse complex number at index %zu\n", element_index);
            munmap(file_data, filesize);
            return EXIT_FAILURE;
        }
        cursor = next_cursor;
        element_index ++;
    }

    // Write the real and imaginary numbers to the binary file
    if (!write_bin_file(binfile, elements, total_elements)) {
        fprintf(stderr, "Error writing binary file\n");
        free(elements);
        munmap(file_data, filesize);
        return EXIT_FAILURE;
    }

    free(elements);
    munmap(file_data, filesize);
    return EXIT_SUCCESS;
}
