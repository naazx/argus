#include <exception>
#include <iostream>
#include <string>

#include "argus/dataset_writer.h"
#include "argus/default_generator.h"
#include "argus/errors.h"

int main(int argc, char* argv[])
{
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: " << argv[0] << " <folder> [seed]\n";
        return 2;
    }

    try {
        const unsigned seed = argc == 3 ? static_cast<unsigned>(std::stoul(argv[2])) : 42;
        const argus::GeneratedData generated = argus::makeDefaultGenerator(seed).generate();
        argus::DatasetWriter().write(argv[1], generated.data, generated.labels);

        std::cout << "Written to " << argv[1] << ": " << generated.data.accounts().size()
                  << " accounts, " << generated.data.transactionCount() << " transactions, "
                  << generated.labels.count() << " fraudulent (seed " << seed << ")\n";
        return 0;
    } catch (const argus::ArgusError& error) {
        std::cerr << "Error: " << error.what() << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Invalid seed or unexpected error: " << error.what() << '\n';
    }
    return 1;
}
