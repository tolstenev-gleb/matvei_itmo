#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROGRAM_NAME "prg3mamN3149"
#define ANSI_CYAN "\033[36m"
#define ANSI_RESET "\033[0m"

typedef struct {
    bool color;
    bool same_line;
    bool has_first;
    bool has_last;
    size_t first;
    size_t last;
    const char *input_path;
    const char *output_path;
} Options;

bool is_digit(unsigned char ch);

void print_usage(FILE *stream) {
    fprintf(stream,
                  "Использование: %s [-v] [-c] [-n] [-f=N] [-t=N] "
                  "[входной_файл [выходной_файл]]\n",
                  PROGRAM_NAME);
}

bool parse_positive_size(const char *text, size_t *value) {
    char *end = NULL;
    unsigned long long parsed;

    if (text == NULL || *text == '\0') {
        return false;
    }
    for (const unsigned char *digit = (const unsigned char *)text;
         *digit != '\0'; digit++) {
        if (!is_digit(*digit)) {
            return false;
        }
    }
    errno = 0;
    parsed = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || parsed == 0u ||
        parsed > (unsigned long long)SIZE_MAX) {
        return false;
    }
    *value = (size_t)parsed;
    return true;
}

bool parse_options(int argc, char **argv, Options *options,
                          bool *version) {
    int positional_count = 0;

    memset(options, 0, sizeof(*options));
    options->first = 1u;
    options->last = SIZE_MAX;
    *version = false;

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strcmp(arg, "-v") == 0) {
            if (argc != 2) {
                fprintf(stderr, "Ошибка: опция -v используется отдельно.\n");
                return false;
            }
            *version = true;
            return true;
        }
        if (strcmp(arg, "-c") == 0) {
            if (options->color) {
                fprintf(stderr, "Ошибка: опция -c указана повторно.\n");
                return false;
            }
            options->color = true;
        } else if (strcmp(arg, "-n") == 0) {
            if (options->same_line) {
                fprintf(stderr, "Ошибка: опция -n указана повторно.\n");
                return false;
            }
            options->same_line = true;
        } else if (strncmp(arg, "-f=", 3u) == 0) {
            if (options->has_first ||
                !parse_positive_size(arg + 3, &options->first)) {
                fprintf(stderr, "Ошибка: некорректное значение опции -f.\n");
                return false;
            }
            options->has_first = true;
        } else if (strncmp(arg, "-t=", 3u) == 0) {
            if (options->has_last ||
                !parse_positive_size(arg + 3, &options->last)) {
                fprintf(stderr, "Ошибка: некорректное значение опции -t.\n");
                return false;
            }
            options->has_last = true;
        } else if (arg[0] == '-') {
            fprintf(stderr, "Ошибка: неподдерживаемая опция %s.\n", arg);
            return false;
        } else {
            if (positional_count == 0) {
                options->input_path = arg;
            } else if (positional_count == 1) {
                options->output_path = arg;
            } else {
                fprintf(stderr, "Ошибка: слишком много аргументов.\n");
                return false;
            }
            positional_count++;
        }
    }

    if (options->has_first && options->has_last &&
        options->first > options->last) {
        fprintf(stderr, "Ошибка: значение -f не может быть больше -t.\n");
        return false;
    }
    return true;
}

bool is_digit(unsigned char ch) {
    return ch >= (unsigned char)'0' && ch <= (unsigned char)'9';
}

bool is_word_char(unsigned char ch) {
    return (ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
           (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z') ||
           is_digit(ch) || ch == (unsigned char)'_';
}

bool take_digits(const unsigned char *text, size_t length,
                        size_t *position, size_t count) {
    if (*position > length || length - *position < count) {
        return false;
    }
    for (size_t i = 0u; i < count; i++) {
        if (!is_digit(text[*position + i])) {
            return false;
        }
    }
    *position += count;
    return true;
}

/* Returns the end offset of a valid phone beginning at start, or 0. */
size_t phone_end(const unsigned char *text, size_t length,
                        size_t start) {
    size_t position = start;
    bool has_open_parenthesis = false;

    if (start > 0u && is_word_char(text[start - 1u])) {
        return 0u;
    }
    if (position >= length) {
        return 0u;
    }
    if (text[position] == (unsigned char)'+') {
        position++;
        if (position >= length || text[position] != (unsigned char)'7') {
            return 0u;
        }
        position++;
    } else if (text[position] == (unsigned char)'8') {
        position++;
    } else {
        return 0u;
    }

    if (position < length && text[position] == (unsigned char)'(') {
        has_open_parenthesis = true;
        position++;
    }
    if (!take_digits(text, length, &position, 3u)) {
        return 0u;
    }
    if (has_open_parenthesis) {
        if (position >= length || text[position] != (unsigned char)')') {
            return 0u;
        }
        position++;
    }

    if (!take_digits(text, length, &position, 3u)) {
        return 0u;
    }
    if (position < length && text[position] == (unsigned char)'-') {
        position++;
    }
    if (!take_digits(text, length, &position, 2u)) {
        return 0u;
    }
    if (position < length && text[position] == (unsigned char)'-') {
        position++;
    }
    if (!take_digits(text, length, &position, 2u)) {
        return 0u;
    }
    if (position < length && is_word_char(text[position])) {
        return 0u;
    }
    return position;
}

bool read_all(FILE *input, unsigned char **data, size_t *length) {
    size_t capacity = 4096u;
    size_t used = 0u;
    unsigned char *buffer = malloc(capacity);

    if (buffer == NULL) {
        return false;
    }
    for (;;) {
        size_t available = capacity - used;
        size_t count = fread(buffer + used, 1u, available, input);
        used += count;
        if (count < available) {
            if (ferror(input)) {
                free(buffer);
                return false;
            }
            break;
        }
        if (capacity > SIZE_MAX / 2u) {
            free(buffer);
            errno = EOVERFLOW;
            return false;
        }
        capacity *= 2u;
        unsigned char *larger = realloc(buffer, capacity);
        if (larger == NULL) {
            free(buffer);
            return false;
        }
        buffer = larger;
    }
    *data = buffer;
    *length = used;
    return true;
}

bool write_bytes(FILE *output, const unsigned char *data, size_t length) {
    return length == 0u || fwrite(data, 1u, length, output) == length;
}

bool stays_on_one_line(const unsigned char *text, size_t start,
                              size_t end) {
    for (size_t i = start; i < end; i++) {
        if (text[i] == (unsigned char)'\n' || text[i] == (unsigned char)'\r') {
            return false;
        }
    }
    return true;
}

bool transform(const unsigned char *input, size_t length,
                      FILE *output, const Options *options) {
    size_t cursor = 0u;
    size_t copied_until = 0u;
    size_t match_number = 0u;

    while (cursor < length) {
        size_t end = phone_end(input, length, cursor);
        if (end != 0u && options->same_line &&
            !stays_on_one_line(input, cursor, end)) {
            end = 0u;
        }
        if (end != 0u) {
            bool selected;
            if (match_number == SIZE_MAX) {
                fprintf(stderr, "Ошибка: слишком много совпадений.\n");
                return false;
            }
            match_number++;
            selected = match_number >= options->first &&
                       match_number <= options->last;
            if (selected) {
                const char *opening = options->color ? ANSI_CYAN : "**";
                const char *closing = options->color ? ANSI_RESET : "**";
                if (!write_bytes(output, input + copied_until,
                                 cursor - copied_until) ||
                    fputs(opening, output) == EOF ||
                    !write_bytes(output, input + cursor, end - cursor) ||
                    fputs(closing, output) == EOF) {
                    return false;
                }
                copied_until = end;
            }
            cursor = end;
        } else {
            cursor++;
        }
    }
    return write_bytes(output, input + copied_until, length - copied_until);
}

int main(int argc, char **argv) {
    Options options;
    bool version;
    FILE *input = stdin;
    FILE *output = stdout;
    unsigned char *data = NULL;
    size_t length = 0u;
    bool success;

    if (!parse_options(argc, argv, &options, &version)) {
        print_usage(stderr);
        return EXIT_FAILURE;
    }
    if (version) {
        printf("М.А.М., гр. N3149\nВариант: 11-2-2-6\n");
        return EXIT_SUCCESS;
    }

    if (options.input_path != NULL) {
        input = fopen(options.input_path, "rb");  // maybe only "r"
        if (input == NULL) {
            fprintf(stderr, "Ошибка: не удалось открыть файл %s: %s\n", options.input_path, strerror(errno));
            return 2;
        }
    }
    if (!read_all(input, &data, &length)) {
        fprintf(stderr, "Ошибка: не удалось прочитать входные данные: %s\n", strerror(errno));
        if (input != stdin) {
            fclose(input);
        }
        return 2;
    }
    if (input != stdin && fclose(input) != 0) {
        fprintf(stderr, "Ошибка: не удалось закрыть входной файл: %s\n", strerror(errno));
        free(data);
        return 2;
    }
    if (options.output_path != NULL) {
        output = fopen(options.output_path, "wb");
        if (output == NULL) {
            fprintf(stderr, "Ошибка: не удалось открыть файл %s: %s\n", options.output_path, strerror(errno));
            free(data);
            return 2;
        }
    }

    success = transform(data, length, output, &options);
    free(data);
    if (output != stdout && fclose(output) != 0) {
        fprintf(stderr, "Ошибка: не удалось записать выходной файл: %s\n", strerror(errno));
        return 2;
    }
    if (output == stdout && fflush(stdout) == EOF) {
        fprintf(stderr, "Ошибка: не удалось записать результат: %s\n", strerror(errno));
        return 2;
    }
    if (!success) {
        fprintf(stderr, "Ошибка: не удалось обработать или записать результат.\n");
        return 2;
    }
    return EXIT_SUCCESS;
}
