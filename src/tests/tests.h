//
// Created by zz on 30.5.24.
//

#ifndef FW_DT_TESTS_H
#define FW_DT_TESTS_H

namespace tests {

    // --- set of tests ---
    bool development_tests();
    bool operational_tests();

    //  --- specific tests ---

    // interfaces
    bool test_usart_485();

    // low-level memory tests
    bool test_FRAM_rw_count();
    bool test_FLASH_rw_count();

    //storage tests
    bool storage_do_destructive_tests();
    bool storage_read_write_test();
    bool storage_read_write_test(const char *filepath, uint32_t arr_size, bool print_speeds);
    bool storage_read_write_offset_test();
    bool storage_read_write_offset_test(const char *filepath, uint32_t arr_size, uint32_t max_offset, bool create_first);
    bool storage_full_capacity_test();
    bool storage_full_capacity_test(const char * files_path, const char * suffix);

    // sqlite
    bool test_sqlite();
}
#endif //FW_DT_TESTS_H
