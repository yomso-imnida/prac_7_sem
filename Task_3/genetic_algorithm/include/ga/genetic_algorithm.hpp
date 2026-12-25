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

class GeneticAlgorithm {
public:
    GeneticAlgorithm(GAConfig config,
                     std::unique_ptr<ISelection> selection,
                     std::unique_ptr<ICrossover> crossover,
                     std::unique_ptr<IMutation> mutation,
                     std::unique_ptr<IFitness> fitness);

    GeneticAlgorithm(const GeneticAlgorithm&) = delete;
    GeneticAlgorithm& operator=(const GeneticAlgorithm&) = delete;

    GeneticAlgorithm(GeneticAlgorithm&&) = delete;
    GeneticAlgorithm& operator=(GeneticAlgorithm&&) = delete;

    ~GeneticAlgorithm() = default;

    [[nodiscard]] GAResult Run();

private:
    GAConfig config_;
    std::unique_ptr<ISelection> selection_;
    std::unique_ptr<ICrossover> crossover_;
    std::unique_ptr<IMutation> mutation_;
    std::unique_ptr<IFitness> fitness_;
    std::mt19937 generator_;

    void ValidateConfig() const;

    [[nodiscard]] std::vector<life::Field>
    GenerateInitialPopulation();

    [[nodiscard]] std::vector<Individual> EvaluatePopulation(
        const std::vector<life::Field>& genomes,
        std::size_t& evaluations) const;

    [[nodiscard]] std::vector<life::Field> GenerateOffspring(
        const std::vector<Individual>& population);

    void MutatePopulation(std::vector<life::Field>& genomes);

    static bool UpdateBest(
        const std::vector<Individual>& population,
        std::optional<Individual>& best_individual);
};

}  // namespace ga
