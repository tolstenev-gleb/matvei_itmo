#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <stdbool.h>

bool parse_uint(const char *text, unsigned int *ptr_value) {
    unsigned long long int parsed_number = 0u; // задаём 0 как unsigned (беззнаковый)

    errno = 0;
    int r = sscanf(text, "%llu", &parsed_number);
    if (r == 0 || errno == ERANGE){
        return false;
    }

    if (parsed_number > (unsigned int)-1) { // (unsigned int)-1 - максимально возможное число (все биты в единице)
        return false;
    }

    *ptr_value = (unsigned int)parsed_number;
    return true;
}

int main(int argc, char *argv[]) {
    char symbol;
    bool input_status = false;
    // bool input_status = true;
    bool output_status = true;
    char *input_file;
    char *output_file;
    bool flag_c = false;
    bool flag_n = false;
    bool flag_v = false;
    bool flag_f = false;
    bool flag_t = false;
    unsigned int f_value = 0;
    unsigned int t_value = 0;
    char numbers[32] = {0};
    // Определить опции и файлы
    for (int counter = 1; argc > counter; counter++){
        // -с раскраска цветом
        if (strcmp(argv[counter], "-c") == 0) {
            flag_c = true;
        }
        // -n обрабатываем номера только в пределах одной строки
        else if (strcmp(argv[counter], "-n") == 0) {
            flag_n = true;
        }
        // -v печать ФИО, группа и вариант
        else if (strcmp(argv[counter], "-v") == 0) {
            flag_v = true;
        }
        // -f=N начиная с N-ого номера
        else if (strncmp(argv[counter], "-f=", 3) == 0) {
            flag_f = true;
            // извлечь число
            bool status = parse_uint(argv[counter] + 3, &f_value);
            if (status == false)
            {
                fprintf(stderr, "Ошибка: '%s' не является числом.\n", argv[counter] + 3);
                return EXIT_FAILURE;
            }
        }
        // -t=N заканчивая N-ым номером
        else if (strncmp(argv[counter], "-t=", 3) == 0) {
            flag_t = true;
            // извлечь число
            bool status = parse_uint(argv[counter] + 3, &t_value);
            if (status == false)
            {
                fprintf(stderr, "Ошибка: '%s' не является числом.\n", argv[counter] + 3);
                return EXIT_FAILURE;
            }
        }
        //else if (argv[counter][0] == '-'){
        //    fprintf(stderr, "Ошибка: опция отсутствует"); // если выше не нашли конкретную опцию, то аргумент, начинающийся со знака минус некоректная опция
        //}
        else {

// --------------------------------------- DEBUG COMMENT -------------------------------------


            // if (output_status == false){
            //     fprintf(stderr, "Ошибка: слишком много файлов\n");
            //     return EXIT_FAILURE;
            // }
            // if (input_status == false) {
            //     output_file = argv[counter];
            //     output_status = false;

            // }
            // if (input_status == true){
            //     input_file = argv[counter];
            //     input_status = false;
            // }
        }

// --------------------------------------- DEBUG COMMENT -------------------------------------


    }
    if (t_value < f_value) {
        fprintf(stderr, "Ошибка: опция f больше опции t");
        return EXIT_FAILURE;
    }

    if (input_status == false && output_status == false && strcmp(input_file, output_file) == 0 ){
        fprintf(stderr, "Ошибка: использовать в качестве выходящего файла входящий\n");
        return EXIT_FAILURE;
    }
    
    if (flag_v == true) {
        printf("Матвей Андреевич Мартынов, гр. N3149\nВариант: 11-2-2-6\n");
        return EXIT_SUCCESS;
    }
    
    // Если есть один, то из него читаем
    FILE *in;
    
// --------------------------------------- DEBUG COMMENT -------------------------------------

input_file = "test_n.txt";
// input_file = "test.txt";

// --------------------------------------- DEBUG COMMENT -------------------------------------


    if (input_status == false) {
        in = fopen(input_file, "r"); // открытие файла в режиме r (чтение)
        if (in == NULL) {
            fprintf(stderr, "Ошибка открытия входного файла %s\n", input_file);
            return EXIT_FAILURE;
        }
    }
    else {
        in = stdin;
    }

    FILE *out;
    if (output_status == false) {
        out = fopen(output_file, "w"); // открытие файла в режиме w (записывание)
    }
    else {
        out = stdout;
    }

    int r;
    char first_symbol;
    int i = 0;
    bool plus_i = false;
    int len_number = 11;
    int first_symbol_position = 0;
    bool open_bracket_status = false; // скобочки
    bool close_bracket_status = false;
    int open_bracket_position = 1;
    int close_bracket_position = 5;
    bool correct_brackets = true;
    bool correct_dash = true;
    bool dash_status_one = false;
    bool dash_status_two = false;
    int dash_counter = 0;
    int first_dash_position = 7;
    bool second_symbol = true;
    do {
        r = fscanf(in, "%c", &symbol); // если он верно считает файл, то r будет равен 1
        if (r != EOF) { // EOF - END OF FILE - символ конца файла
            // если символ начинается на 7 или 8 и plus_i == false
            if ((symbol == '+' || symbol == '8') && plus_i == false) {
                numbers[i] = symbol;
                first_symbol = symbol;
                if (first_symbol == '+'){
                    len_number++;
                    first_dash_position++;
                    first_symbol_position++;
                    open_bracket_position++;
                    close_bracket_position++;
                }
                i++;
                plus_i = true;
            }

            else if (symbol == '\n' && plus_i == true) {
                numbers[i] = symbol;
                i++;
                len_number++;
                first_dash_position++;
                first_symbol_position++;
                open_bracket_position++;
                close_bracket_position++;
            }

            else if ('0' <= symbol && symbol <= '9' && plus_i == true) {
                numbers[i] = symbol;
                if (open_bracket_status == true && i == close_bracket_position) {
                    correct_brackets = false;
                }
                if (first_symbol == '+' && i == first_symbol_position && symbol != '7') {
                    second_symbol = false;
                }
                i++;
            }

            else if (symbol == '(' && plus_i == true) {  // неоптимальная логика
                if ((first_symbol == '8' && i == open_bracket_position) || (first_symbol == '+' && i == open_bracket_position)) {
                    open_bracket_status = true;
                } else {
                    correct_brackets = false;
                }
                len_number = len_number + 2;
                numbers[i] = symbol;
                i++;
                open_bracket_position = i;
            }

            else if (symbol == ')' && plus_i == true) {
                numbers[i] = symbol;
                if (i == close_bracket_position) {
                    close_bracket_status = true;
                    first_dash_position = first_dash_position + 2;
                }
                i++;
            }

            else if (symbol == '-' && plus_i == true) {
                numbers[i] = symbol;
                dash_counter++;
                if (dash_counter == 1 && first_dash_position == i){
                    dash_status_one = true;
                    len_number = len_number + 2;
                    
                }
                else if (dash_counter == 1 && first_dash_position != i){
                    correct_dash = false;
                }
                if (dash_counter == 2 && first_dash_position + 3 == i && dash_status_one == true){
                    dash_status_two = true;
                    correct_dash = true;
                }
                else {
                    correct_dash = false;
                }
                if (dash_counter >= 3) {
                    correct_dash = false;
                }
                i++;
            }

            // если мы находим не цифру, и при этом i не достиг конца номера, и есть номер на рассмотрении, то останавливаем записывание в numbers
            else if (('0' > symbol || symbol > '9') && i < len_number && plus_i == true && symbol != '\n') {
                for (int j = 0; j < i; j++) {
                    fprintf(out, "%c", numbers[j]);
                    numbers[j] = 0;
                }
                // сбрасываем флаги и счётчики
                i = 0;
                plus_i = false;
                len_number = 11;
                first_symbol_position = 0;
                open_bracket_status = false;
                close_bracket_status = false;
                open_bracket_position = 1;
                close_bracket_position = 5;
                correct_brackets = true;
                correct_dash = true;
                dash_status_one = false;
                dash_status_two = false;
                dash_counter = 0;
                first_dash_position = 7;
                second_symbol = true;
                fprintf(out, "%c", symbol);
            }
            // иначе 
            else if (plus_i == false){
                // выводим символ
                fprintf(out, "%c", symbol);
            }
            // если есть необходимое количество цифр
            if (i == len_number) {
                if ((open_bracket_status ^ close_bracket_status && correct_brackets == false) /* ^ - исключающее или (xor, истина если статусы разные) */
                || (dash_status_one ^ dash_status_two || correct_dash == false)
                || second_symbol == false) { 
                    for (int g = 0; g < len_number; g++){
                        fprintf(out, "%c", numbers[g]);
                    }
                    printf("  |%d|", len_number);
                }
                else {
                    // то ставим две *
                    if (flag_c == true) {
                        printf("\033[36m");
                    }
                    else {
                        fprintf(out, "**");
                    }
                    // ставим номер
                    for (int g = 0; g < len_number; g++){
                        fprintf(out, "%c", numbers[g]);
                    }
                    // ставим ещё две **
                    if (flag_c == true) {
                        printf("\033[0m");
                    }
                    else {
                        fprintf(out, "**");
                    }
                }
                // сбрасываем флаги и счётчики
                i = 0;
                plus_i = false;
                len_number = 11;
                first_symbol_position = 0;
                open_bracket_status = false;
                close_bracket_status = false;
                open_bracket_position = 1;
                close_bracket_position = 5;
                correct_brackets = true;
                correct_dash = true;
                dash_status_one = false;
                dash_status_two = false;
                dash_counter = 0;
                first_dash_position = 7;
                second_symbol = true;
            }
            
        }
        // если мы конец файла наступил: выводим всё что осталось в буфере
        else {
            for (int j = 0; j < i; j++) {
                fprintf(out, "%c", numbers[j]);
            }
        }
    }
    while (r != EOF); 
    fprintf(out, "\n");

    fclose(in);
    if (output_status == false) {
        fclose(out);
    }

    return 0;
}