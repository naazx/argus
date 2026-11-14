#include <exception>
#include <iostream>
#include <string>

#include "argus/dataset_writer.h"
#include "argus/default_generator.h"
#include "argus/errors.h"

int main(int argc, char* argv[])
{
    if (argc < 2 || argc > 3) {
        std::cerr << "Використання: " << argv[0] << " <папка> [зерно]\n";
        return 2;
    }

    try {
        const unsigned seed = argc == 3 ? static_cast<unsigned>(std::stoul(argv[2])) : 42;
        const argus::GeneratedData generated = argus::makeDefaultGenerator(seed).generate();
        argus::DatasetWriter().write(argv[1], generated.data, generated.labels);

        std::cout << "Записано в " << argv[1] << ": рахунків " << generated.data.accounts().size()
                  << ", транзакцій " << generated.data.transactionCount() << ", з них шахрайських "
                  << generated.labels.count() << " (зерно " << seed << ")\n";
        return 0;
    } catch (const argus::ArgusError& error) {
        std::cerr << "Помилка: " << error.what() << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Некоректне зерно або неочікувана помилка: " << error.what() << '\n';
    }
    return 1;
}
