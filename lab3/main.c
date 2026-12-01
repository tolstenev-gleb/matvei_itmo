#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define PROGRAM_NAME "prg3mamN3149"
#define ANSI_CYAN "\033[36m"
#define ANSI_RESET "\033[0m"
#define MAX_PHONE_LENGTH 17u
#define PENDING_CAPACITY (MAX_PHONE_LENGTH + 1u)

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

bool parse_options(int argc, char **argv, Options *options, bool *version) {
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
    return ch >= '0' && ch <= '9';
}

bool is_word_char(unsigned char ch) {
    return (ch >= 'a' && ch <= 'z') ||
           (ch >= 'A' && ch <= 'Z') ||
           is_digit(ch) || ch == '_';
}

typedef enum {
    PHONE_INVALID,
    PHONE_NEEDS_MORE,
    PHONE_MATCH
} PhoneStatus;

static PhoneStatus take_digits(const unsigned char *text, size_t length,
                               size_t *position, size_t count, bool eof) {
    for (size_t i = 0u; i < count; i++) {
        if (*position + i >= length) {
            return eof ? PHONE_INVALID : PHONE_NEEDS_MORE;
        }
        if (!is_digit(text[*position + i])) {
            return PHONE_INVALID;
        }
    }
    *position += count;
    return PHONE_MATCH;
}

static PhoneStatus phone_end(const unsigned char *text, size_t length,
                             bool eof, size_t *end) {
    size_t position = 0u;
    bool has_open_parenthesis = false;
    PhoneStatus status;

    if (length == 0u) {
        return eof ? PHONE_INVALID : PHONE_NEEDS_MORE;
    }
    if (text[0] == '+') {
        if (length < 2u) {
            return eof ? PHONE_INVALID : PHONE_NEEDS_MORE;
        }
        if (text[1] != '7') {
            return PHONE_INVALID;
        }
        position = 2u;
    } else if (text[0] == '8') {
        position = 1u;
    } else {
        return PHONE_INVALID;
    }

    if (position >= length) {
        return eof ? PHONE_INVALID : PHONE_NEEDS_MORE;
    }
    if (text[position] == '(') {
        has_open_parenthesis = true;
        position++;
    }
    status = take_digits(text, length, &position, 3u, eof);
    if (status != PHONE_MATCH) {
        return status;
    }
    if (has_open_parenthesis) {
        if (position >= length) {
            return eof ? PHONE_INVALID : PHONE_NEEDS_MORE;
        }
        if (text[position] != ')') {
            return PHONE_INVALID;
        }
        position++;
    }

    status = take_digits(text, length, &position, 3u, eof);
    if (status != PHONE_MATCH) {
        return status;
    }
    if (position >= length) {
        return eof ? PHONE_INVALID : PHONE_NEEDS_MORE;
    }
    if (text[position] == '-') {
        position++;
    }
    status = take_digits(text, length, &position, 2u, eof);
    if (status != PHONE_MATCH) {
        return status;
    }
    if (position >= length) {
        return eof ? PHONE_INVALID : PHONE_NEEDS_MORE;
    }
    if (text[position] == '-') {
        position++;
    }
    status = take_digits(text, length, &position, 2u, eof);
    if (status != PHONE_MATCH) {
        return status;
    }

    if (position == length) {
        if (!eof) {
            return PHONE_NEEDS_MORE;
        }
    } else if (is_word_char(text[position]) || text[position] == '+') {
        return PHONE_INVALID;
    }
    *end = position;
    return PHONE_MATCH;
}

static bool put_char(FILE *output, unsigned char ch) {
    return fputc((int)ch, output) != EOF;
}

static bool write_pending(FILE *output, const unsigned char *pending,
                          size_t length) {
    for (size_t i = 0u; i < length; i++) {
        if (!put_char(output, pending[i])) {
            return false;
        }
    }
    return true;
}

static void remove_pending(unsigned char *pending, size_t *length,
                           size_t count) {
    *length -= count;
    for (size_t i = 0u; i < *length; i++) {
        pending[i] = pending[i + count];
    }
}

static bool transform(FILE *input, FILE *output, const Options *options) {
    unsigned char pending[PENDING_CAPACITY];
    size_t pending_length = 0u;
    size_t match_number = 0u;
    int previous_char = EOF;
    bool eof = false;

    while (!eof || pending_length > 0u) {
        bool wait_for_input = false;
        while (pending_length > 0u && !wait_for_input) {
            bool candidate_start = pending[0] == '+' ||
                                   pending[0] == '8';
            bool previous_is_word = previous_char != EOF &&
                (is_word_char(previous_char) || previous_char == '+');
            if (!candidate_start || previous_is_word) {
                if (!put_char(output, pending[0])) {
                    return false;
                }
                previous_char = (int)pending[0];
                remove_pending(pending, &pending_length, 1u);
                continue;
            }

            size_t end = 0u;
            PhoneStatus status = phone_end(pending, pending_length, eof, &end);
            if (status == PHONE_NEEDS_MORE) {
                wait_for_input = true;
            } else if (status == PHONE_INVALID) {
                if (!put_char(output, pending[0])) {
                    return false;
                }
                previous_char = (int)pending[0];
                remove_pending(pending, &pending_length, 1u);
            } else {
                if (match_number == SIZE_MAX) {
                    (void)fprintf(stderr, "Ошибка: слишком много совпадений.\n");
                    return false;
                }
                match_number++;
                bool selected = match_number >= options->first &&
                                match_number <= options->last;
                if (selected &&
                    fputs(options->color ? ANSI_CYAN : "**", output) == EOF) {
                    return false;
                }
                if (!write_pending(output, pending, end)) {
                    return false;
                }
                if (selected &&
                    fputs(options->color ? ANSI_RESET : "**", output) == EOF) {
                    return false;
                }
                previous_char = (int)pending[end - 1u];
                remove_pending(pending, &pending_length, end);
            }
        }

        if (!eof && (wait_for_input || pending_length < PENDING_CAPACITY)) {
            int ch = fgetc(input);
            if (ch == EOF) {
                if (ferror(input)) {
                    return false;
                }
                eof = true;
            } else {
                pending[pending_length++] = ch;
            }
        } else if (!eof && pending_length == PENDING_CAPACITY) {
            (void)fprintf(stderr, "Ошибка: переполнение внутреннего буфера.\n");
            return false;
        }
    }
    (void)options->same_line; /* Phone syntax contains no line breaks. */
    return true;
}

static bool output_is_input(FILE *input, const char *output_path) {
    struct stat input_info;
    struct stat output_info;

    if (fstat(fileno(input), &input_info) != 0 ||
        stat(output_path, &output_info) != 0) {
        return false;
    }
    return input_info.st_dev == output_info.st_dev &&
           input_info.st_ino == output_info.st_ino;
}

int main(int argc, char **argv) {
    Options options;
    bool version;
    FILE *input = stdin;
    FILE *output = stdout;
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
        input = fopen(options.input_path, "rb");
        if (input == NULL) {
            fprintf(stderr, "Ошибка: не удалось открыть файл %s: %s\n", options.input_path, strerror(errno));
            return 2;
        }
    }
    if (options.output_path != NULL) {
        if (output_is_input(input, options.output_path)) {
            fprintf(stderr, "Ошибка: входной и выходной файлы совпадают.\n");
            if (input != stdin) {
                (void)fclose(input);
            }
            return 2;
        }
        output = fopen(options.output_path, "wb");
        if (output == NULL) {
            fprintf(stderr, "Ошибка: не удалось открыть файл %s: %s\n", options.output_path, strerror(errno));
            if (input != stdin) {
                (void)fclose(input);
            }
            return 2;
        }
    }

    success = transform(input, output, &options);
    if (input != stdin && fclose(input) != 0) {
        fprintf(stderr, "Ошибка: не удалось закрыть входной файл: %s\n", strerror(errno));
        success = false;
    }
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
