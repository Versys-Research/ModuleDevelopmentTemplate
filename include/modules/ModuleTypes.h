#ifndef MODULE_TYPES_H
#define MODULE_TYPES_H

#include <cstdint>
#include <iostream>

struct SimpleResource {
    std::int32_t a{0};
    std::int32_t b{0};
    void input() {
        std::cout << "Enter two integers (a and b): ";
        std::cin >> a >> b;
    }
};

#endif // MODULE_TYPES_H

