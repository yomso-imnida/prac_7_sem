#include "ga/bit_flip_mutation.hpp"
#include "ga/config.hpp"
#include "ga/genetic_algorithm.hpp"
#include "ga/life_fitness.hpp"
#include "ga/proportional_selection.hpp"
#include "ga/result.hpp"
#include "ga/two_point_crossover.hpp"
#include "io/field_io.hpp"
#include "life/life_engine.hpp"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace {

namespace fs = std::filesystem;

constexpr int kSimulationSteps = 100;

// Параметры одного экспериментального запуска
struct CommandLineOptions {
    int series = 0;
    int run = 0;
    std::uint32_t seed = 0;
    fs::path output_dir = "results/solutions";
};

// Пути для сохранения начальной и конечной конфигураций
struct SolutionPaths {
    fs::path initial;
    fs::path after100;
};

// Вывод справки по параметрам командной строки
void PrintUsage() {
    std::cout
        << "Usage: ga_solver --series <0..9> --run <1..10> "
           "--seed <0..4294967295> [--output-dir <path>]\n"
        << "       ga_solver --help\n"
        << "Default output directory: results/solutions\n";
}

// Преобразование целого числа с проверкой диапазона
std::uint32_t ParseInteger(
    std::string_view text,
    std::string_view parameter,
    std::uint32_t minimum,
    std::uint32_t maximum) {
    std::uint32_t value = 0;

    const auto result = std::from_chars(
        text.data(), text.data() + text.size(), value);

    if (result.ec != std::errc{} ||
        result.ptr != text.data() + text.size() ||
        value < minimum || value > maximum) {
        throw std::invalid_argument(
            "Invalid value for " + std::string(parameter) +
            ": " + std::string(text));
    }

    return value;
}

// Разбор и проверка аргументов командной строки
CommandLineOptions ParseArguments(int argc, char* argv[]) {
    CommandLineOptions options;

    bool has_series = false;
    bool has_run = false;
    bool has_seed = false;
    bool has_output_dir = false;

    for (int i = 1; i < argc; ++i) {
        const std::string_view parameter = argv[i];

        if (parameter == "--help") {
            throw std::invalid_argument(
                "--help must be used without other arguments");
        }

        if (parameter != "--series" &&
            parameter != "--run" &&
            parameter != "--seed" &&
            parameter != "--output-dir") {
            throw std::invalid_argument(
                "Unknown argument: " + std::string(parameter));
        }

        // Каждый параметр должен иметь отдельное значение
        if (i + 1 >= argc ||
            std::string_view(argv[i + 1]).substr(0, 2) == "--") {
            throw std::invalid_argument(
                "Missing value for " + std::string(parameter));
        }

        const std::string_view value = argv[++i];

        if (parameter == "--series") {
            if (has_series) {
                throw std::invalid_argument("Duplicate argument: --series");
            }

            options.series = static_cast<int>(
                ParseInteger(value, parameter, 0, 9));
            has_series = true;
        } else if (parameter == "--run") {
            if (has_run) {
                throw std::invalid_argument("Duplicate argument: --run");
            }

            options.run = static_cast<int>(
                ParseInteger(value, parameter, 1, 10));
            has_run = true;
        } else if (parameter == "--seed") {
            if (has_seed) {
                throw std::invalid_argument("Duplicate argument: --seed");
            }

            options.seed = ParseInteger(
                value, parameter, 0,
                std::numeric_limits<std::uint32_t>::max());
            has_seed = true;
        } else {
            if (has_output_dir) {
                throw std::invalid_argument(
                    "Duplicate argument: --output-dir");
            }

            if (value.empty()) {
                throw std::invalid_argument("Output directory is empty");
            }

            options.output_dir = std::string(value);
            has_output_dir = true;
        }
    }

    // Проверка наличия обязательных параметров
    if (!has_series) {
        throw std::invalid_argument("Missing required argument: --series");
    }

    if (!has_run) {
        throw std::invalid_argument("Missing required argument: --run");
    }

    if (!has_seed) {
        throw std::invalid_argument("Missing required argument: --seed");
    }

    return options;
}

// Формирование конфигурации для выбранной серии
ga::GAConfig CreateConfig(const CommandLineOptions& options) {
    ga::GAConfig config;

    config.mutation_probability *= std::pow(1.5, options.series);
    config.seed = options.seed;

    return config;
}

// Проверка отсутствия файлов предыдущего запуска
void CheckSolutionPaths(const SolutionPaths& paths) {
    if (fs::exists(fs::symlink_status(paths.initial))) {
        throw std::runtime_error(
            "Solution file already exists: " + paths.initial.string());
    }

    if (fs::exists(fs::symlink_status(paths.after100))) {
        throw std::runtime_error(
            "Solution file already exists: " + paths.after100.string());
    }
}

// Создание выходного каталога и формирование имён файлов
SolutionPaths PrepareOutput(const CommandLineOptions& options) {
    fs::create_directories(options.output_dir);

    if (!fs::is_directory(options.output_dir)) {
        throw std::runtime_error(
            "Output path is not a directory: " +
            options.output_dir.string());
    }

    const std::string prefix =
        "series_" + std::to_string(options.series) +
        "_run_" + std::to_string(options.run) + "_sol";

    SolutionPaths paths{
        options.output_dir / (prefix + ".txt"),
        options.output_dir / (prefix + "_after100.txt")
    };

    CheckSolutionPaths(paths);

    return paths;
}

// Моделирование и сохранение лучшего решения
void SaveSolutions(const ga::GAResult& result,
                   const SolutionPaths& paths) {
    const auto& initial = result.best_individual.genome;

    const life::LifeEngine engine;
    const auto after100 = engine.Simulate(initial, kSimulationSteps);

    // Повторная проверка перед записью
    CheckSolutionPaths(paths);

    bool initial_attempted = false;
    bool after100_attempted = false;

    try {
        initial_attempted = true;
        io::SaveField(initial, paths.initial);

        after100_attempted = true;
        io::SaveField(after100, paths.after100);
    } catch (...) {
        // Попытка удалить неполные результаты текущего запуска
        std::error_code error;

        if (initial_attempted) {
            fs::remove(paths.initial, error);
        }

        if (after100_attempted) {
            fs::remove(paths.after100, error);
        }

        throw;
    }
}

// Вывод одной строки CSV с результатом успешного запуска
void PrintResult(const CommandLineOptions& options,
                 const ga::GAConfig& config,
                 const ga::GAResult& result,
                 double cpu_time) {
    // Использование десятичной точки независимо от локали
    std::cout.imbue(std::locale::classic());

    std::cout
        << std::setprecision(std::numeric_limits<double>::max_digits10)
        << options.series << ','
        << options.run << ','
        << config.mutation_probability << ','
        << config.seed << ','
        << result.best_individual.evaluation.criterion << ','
        << cpu_time << ','
        << result.generations << ','
        << result.evaluations << ','
        << "success\n";

    std::cout.flush();

    if (!std::cout) {
        throw std::runtime_error("Failed to write CSV result");
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        // Справка выводится без запуска алгоритма
        if (argc == 2 && std::string_view(argv[1]) == "--help") {
            PrintUsage();
            return 0;
        }

        CommandLineOptions options;

        try {
            options = ParseArguments(argc, argv);
        } catch (const std::invalid_argument& error) {
            std::cerr << "Error: " << error.what() << '\n'
                      << "Use --help for usage information\n";
            return 2;
        }

        const auto config = CreateConfig(options);
        const auto paths = PrepareOutput(options);

        // Создание конкретных стратегий варианта 4
        ga::GeneticAlgorithm algorithm(
            config,
            std::make_unique<ga::ProportionalSelection>(),
            std::make_unique<ga::TwoPointCrossover>(),
            std::make_unique<ga::BitFlipMutation>(),
            std::make_unique<ga::LifeFitness>(kSimulationSteps));

        // Измерение процессорного времени непосредственно вокруг Run
        const std::clock_t start = std::clock();

        if (start == static_cast<std::clock_t>(-1)) {
            throw std::runtime_error("Failed to measure CPU time");
        }

        const auto result = algorithm.Run();
        const std::clock_t finish = std::clock();

        if (finish == static_cast<std::clock_t>(-1) || finish < start) {
            throw std::runtime_error("Failed to measure CPU time");
        }

        const double cpu_time =
            (static_cast<double>(finish) -
             static_cast<double>(start)) / CLOCKS_PER_SEC;

        // Сохранение и вывод результатов за пределами измерения
        SaveSolutions(result, paths);
        PrintResult(options, config, result, cpu_time);

        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
