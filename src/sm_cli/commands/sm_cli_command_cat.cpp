//
// Created by zz on 11.6.24.
//

#include "sm_cli_commands.h"
#include "task_sm_cli.h"
#include <stdio.h>
#include "argtable3.h"
#include "tests.h"
#include "storage.h"

namespace sm_cli {
    static const char *COMMAND_NAME = "cat";

// checks if the char is printable
// if argument print_spec_chr_as_hex is True it prints CR,LF or tab as normal char (allows linebreak)
    bool is_printable_char(char chr, bool print_spec_chr_as_hex) {
        bool result = false;
        if ((chr == 0x0A || chr == 0x0D || chr == 0x09) && !print_spec_chr_as_hex) {
            result = true;
        } else {
            if (chr < 0x20 || chr >= 0x7F) {
                result = false;
            } else {
                result = true;
            }
        }
        return result;
    }


    bool print_as_hex_dump(uint8_t* buffer, uint32_t addr_offset, uint32_t buff_size, uint8_t n_of_octets_per_group, uint8_t octets_per_line,
                           void (*sm_cli_tx_cb)(const char *format, ...)){
        bool result = true;
        if(octets_per_line<1U || octets_per_line > 32U || n_of_octets_per_group<1U || n_of_octets_per_group>4U){
            result = false;
        }
        if(result) {
            static const int max_line_len = 200;
            char one_line[max_line_len];
            int caret = 0;
            uint32_t addr = addr_offset;
            uint32_t idx = 0U;
            uint32_t line_start_idx = 0U;
            while (idx < buff_size) {
                if (idx % octets_per_line == 0U) { // new line
                    // print address on each new line
                    caret = snprintf(one_line, static_cast<size_t>(max_line_len), "%08lx: ", addr);
                    addr += octets_per_line;
                    line_start_idx = idx;
                }
                uint8_t octet_on_line = octets_per_line;
                while(octet_on_line>0U) { // print individual octets

                    uint8_t act_octet_in_grp = n_of_octets_per_group;
                    do {
                        if(idx != buff_size) {
                            caret += snprintf(&one_line[caret], static_cast<size_t>(max_line_len - caret), "%02x",
                                              static_cast<int>(buffer[idx]));
                            idx++;
                        }else{//print blank spaces as if there was octet
                            caret += snprintf(&one_line[caret], static_cast<size_t>(max_line_len - caret), "  ");
                        }
                        octet_on_line--;
                        if (octet_on_line == 0U) {
                            break; // end if we are last octet in buffer or we print last octet on line
                        }
                    } while (--act_octet_in_grp > 0U);
                    //make space between groups
                    caret += snprintf(&one_line[caret], static_cast<size_t>(max_line_len - caret), " ");
                    if (octet_on_line == 0U) { // we just wrote last octet on line, append text representation
                        char str_representation[max_line_len/2];

                        for(uint32_t i=0U; i<idx - line_start_idx;i++) {
                            char c = buffer[i+line_start_idx];
                            if(c < 0x20U || c>0x7eU){
                                str_representation[i] = '.';
                            }else{
                                str_representation[i] = c;
                            }
                        }
                        str_representation[idx - line_start_idx] = '\0';
                        sm_cli_tx_cb("%s %s", one_line, str_representation);
                        vTaskDelay(pdMS_TO_TICKS(10U)); // delay to prevent overwhelming dataflow to UART
                    }
                }
            }
        }
        return result;
    }

    bool print_as_string(uint8_t* buffer, uint32_t buff_size,
                         void (*sm_cli_tx_cb)(const char *format, ...), bool print_spec_chr_as_hex,
                         bool print_lf_as_cr_lf) {
        uint32_t real_print_length = 0U;
        //calculate expected print length
        for (uint32_t i = 0U; i < buff_size; i++) {
            if (is_printable_char(buffer[i], print_spec_chr_as_hex)) {
                if(print_lf_as_cr_lf && buffer[i] == 0x0A) {
                    real_print_length += 2U; // LF as CRLF
                }else{
                    real_print_length += 1U; // just one char
                }
            } else {
                real_print_length += 4U; // special chars needs 4 chars -e.g. LF is {0A}
            }
        }
        //print as readable - special chars print in hex e.g. {13}
        auto out_buffer = static_cast<char *>(pvPortMalloc(sizeof(uint8_t) * real_print_length + 1));
        if (out_buffer != nullptr) {

            char symbol;
            uint32_t caret = 0U;
            for (uint32_t i = 0U; i < buff_size; i++) {
                symbol = buffer[i];
                if (!is_printable_char(symbol, print_spec_chr_as_hex)) {
                    if (caret + 4U <= real_print_length) {
                        sprintf(&out_buffer[caret], "{%02x}", symbol);
                        caret += 4U;
                    } else {
                        break;
                    }
                } else {
                    if(print_lf_as_cr_lf && symbol == 0x0A){ // print LF as CRLF if requested
                        out_buffer[caret] = 0x0D;
                        if (++caret >= real_print_length) {
                            break;
                        }
                        out_buffer[caret] = 0x0A;
                        if (++caret >= real_print_length) {
                            break;
                        }
                    }else {
                        out_buffer[caret] = symbol;
                        if (++caret >= real_print_length) {
                            break;
                        }
                    }
                }
            }
            out_buffer[caret] = '\0';
            sm_cli_tx_cb("%s", out_buffer);
            vPortFree(out_buffer);
        }
        return true;
    }

    void
    sm_cli_cat_execute(bool only_print_help, bool verbose_help, int argc, char **argv,
                       void (*sm_cli_tx_cb)(const char *format, ...)) {

        static const char *description = "Command for printing files on screen";
        struct arg_str *arg_filename = arg_str1(nullptr, nullptr, "filename", "Filename to print, including path");
        struct arg_lit *arg_cr_lf = arg_lit0("s", nullptr, "Special symbols (CR, LF, tab...) are printed as hex");
        struct arg_lit *arg_hexprint = arg_lit0("x", nullptr, "Print as hex sheet");
        struct arg_lit *arg_print_lf_as_cr_lf = arg_lit0("f", nullptr, "Print LF as CRLF");
        struct arg_int *arg_offset = arg_int0("o", nullptr,"bytes", "Offset of print start (in bytes)");
        struct arg_int *arg_size = arg_int0("n", nullptr,"bytes", "Number of bytes to print (defaults to 1000)");
        struct arg_int *arg_octets_per_line = arg_int0("l", nullptr,"", "Number of octets per line (defaults to 16)");
        struct arg_int *arg_octets_per_gr = arg_int0("g", nullptr,"", "Number of octets per group (defaults to 1)");

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_filename, arg_hexprint, arg_offset, arg_size, arg_octets_per_line, arg_octets_per_gr,
                            arg_cr_lf, arg_print_lf_as_cr_lf, end};

        int nerrors;

        /* verify the argtable[] entries were allocated sucessfully */
        if (arg_nullcheck(argtable) != 0) {
            /* NULL entries were detected, some allocations must have failed */
            sm_cli_tx_cb("insufficient memory\r\n");
        } else {

            if (only_print_help) {
                print_command_help(COMMAND_NAME, verbose_help, description, argtable, sm_cli_tx_cb);
            } else {
                /* Parse the command line as defined by argtable[] */
                nerrors = arg_parse(argc, argv, argtable);
                /* If the parser returned any errors then display them and exit */
                if (nerrors > 0) {
                    const uint32_t out_buffer_size = 500U;
                    char out_buffer[out_buffer_size];
                    /* Display the error details contained in the arg_end struct.*/
                    arg_print_errors_to_buf(out_buffer, out_buffer_size, end, COMMAND_NAME);
                    sm_cli_tx_cb("%s", out_buffer);
                } else if (arg_filename->count > 0) {

                    bool print_spec_chr_as_hex = arg_cr_lf->count > 0;
                    bool print_lf_as_cr_lf = arg_print_lf_as_cr_lf->count > 0;

                    uint8_t *buffer = nullptr;
                    uint32_t print_size = 0U;

                    uint32_t offset = 0U;
                    if(arg_offset->count>0){
                        offset = static_cast<uint32_t>(arg_offset->ival[0]);
                    }
                    uint32_t max_len = 0U;
                    if(arg_size->count>0){
                        max_len = static_cast<uint32_t>(arg_size->ival[0]);
                    }
                    char *path = get_absolute_path(arg_filename->sval[0]);
                    if (storage::file_read(path, &buffer, &print_size, offset, max_len)) {

                        sm_cli_tx_cb("--Printing bytes starting from %ld with size %lu B--", offset, print_size);
                        if(arg_hexprint->count>0) {
                            uint32_t octets_per_line = 16U;
                            if(arg_octets_per_line->count>0){
                                octets_per_line = arg_octets_per_line->ival[0];
                            }
                            uint32_t octets_per_group = 1U;
                            if(arg_octets_per_gr->count>0){
                                octets_per_group = arg_octets_per_gr->ival[0];
                            }
                            if(!print_as_hex_dump(buffer, offset, print_size, octets_per_group, octets_per_line,
                                                  sm_cli_tx_cb)){
                                sm_cli_tx_cb("Failed to hexprint!");
                            }
                        }else{
                            if(!print_as_string(buffer, print_size, sm_cli_tx_cb, print_spec_chr_as_hex, print_lf_as_cr_lf)){
                                sm_cli_tx_cb("Failed to print!");
                            }
                        }

                        if(buffer!=nullptr){ // release buffer, it was allocated inside file_read
                            vPortFree(buffer);
                        }
                    } else {
                        sm_cli_tx_cb("Unable to read the file '%s'", path);
                    }
                    vPortFree(path);
                }
            }
        }

        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}