#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <random>
#include <vector>

#include "ga/config.hpp"
#include "ga/crossover.hpp"
#include "ga/fitness.hpp"
#include "ga/individual.hpp"
#include "ga/mutation.hpp"
#include "ga/result.hpp"
#include "ga/selection.hpp"

namespace ga {

// Головной класс генетического алгоритма
class GeneticAlgorithm {
public:
    // Создание алгоритма с передачей владения стратегиями
    GeneticAlgorithm(GAConfig config,
                     std::unique_ptr<ISelection> selection,
                     std::unique_ptr<ICrossover> crossover,
                     std::unique_ptr<IMutation> mutation,
                     std::unique_ptr<IFitness> fitness);

    // Запрет копирования и перемещения алгоритма
    GeneticAlgorithm(const GeneticAlgorithm&) = delete;
    GeneticAlgorithm& operator=(const GeneticAlgorithm&) = delete;

    GeneticAlgorithm(GeneticAlgorithm&&) = delete;
    GeneticAlgorithm& operator=(GeneticAlgorithm&&) = delete;

    ~GeneticAlgorithm() = default;

    // Выполнение одного полного запуска генетического алгоритма
    [[nodiscard]] GAResult Run();

private:
    // Конфигурация и стратегии алгоритма
    GAConfig config_;
    std::unique_ptr<ISelection> selection_;
    std::unique_ptr<ICrossover> crossover_;
    std::unique_ptr<IMutation> mutation_;
    std::unique_ptr<IFitness> fitness_;

    // Общий генератор случайных чисел
    std::mt19937 generator_;

    // Проверка параметров конфигурации
    void ValidateConfig() const;

    // Генерация начальных хромосом
    [[nodiscard]] std::vector<life::Field>
    GenerateInitialPopulation();

    // Оценка хромосом и формирование популяции
    [[nodiscard]] std::vector<Individual> EvaluatePopulation(
        const std::vector<life::Field>& genomes,
        std::size_t& evaluations) const;

    // Селекция родителей и формирование потомков
    [[nodiscard]] std::vector<life::Field> GenerateOffspring(
        const std::vector<Individual>& population);

    // Мутация всех полученных потомков
    void MutatePopulation(std::vector<life::Field>& genomes);

    // Обновление глобального лучшего допустимого решения
    static bool UpdateBest(
        const std::vector<Individual>& population,
        std::optional<Individual>& best_individual);
};

}  // namespace ga
