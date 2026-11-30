#include "benchforge/cli.hpp"

#include <iostream>

int main(int argc, char* argv[]) {
    return benchforge::run_cli(argc, argv, std::cout, std::cerr);
}
