//
// Created by zz on 5.6.24.
//
#include "tests.h"

namespace tests {
    bool development_tests() {
        bool result = false;


        result = operational_tests();
        result = result && storage_do_destructive_tests();
        result = result && storage_full_capacity_test();

        return result;
    }
    bool operational_tests() {
        bool result = true;

        // low-level memory tests
        result = test_FRAM_rw_count();
        result = result && test_FLASH_rw_count();

        result = result && storage_read_write_test();
        result = result && storage_read_write_offset_test();

        return result;
    }
}