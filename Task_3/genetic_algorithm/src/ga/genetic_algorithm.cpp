#include "ga/genetic_algorithm.hpp"

#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

void ValidateProbability(double probability, const char* name) {
    if (!std::isfinite(probability) ||
        probability < 0.0 || probability > 1.0) {
        throw std::invalid_argument(
            std::string(name) + " must be finite and in [0, 1]");
    }
}

}  // namespace

namespace ga {

GeneticAlgorithm::GeneticAlgorithm(
    GAConfig config,
    std::unique_ptr<ISelection> selection,
    std::unique_ptr<ICrossover> crossover,
    std::unique_ptr<IMutation> mutation,
    std::unique_ptr<IFitness> fitness)
    : config_(config),
      selection_(std::move(selection)),
      crossover_(std::move(crossover)),
      mutation_(std::move(mutation)),
      fitness_(std::move(fitness)),
      generator_(config_.seed) {
    ValidateConfig();

    if (!selection_) {
        throw std::invalid_argument("Selection strategy is null");
    }

    if (!crossover_) {
        throw std::invalid_argument("Crossover strategy is null");
    }

    if (!mutation_) {
        throw std::invalid_argument("Mutation strategy is null");
    }

    if (!fitness_) {
        throw std::invalid_argument("Fitness strategy is null");
    }
}

void GeneticAlgorithm::ValidateConfig() const {
    if (config_.population_size < 2 ||
        config_.population_size % 2 != 0) {
        throw std::invalid_argument(
            "Population size must be even and at least 2");
    }

    ValidateProbability(
        config_.initial_alive_probability,
        "Initial alive probability");

    ValidateProbability(
        config_.crossover_probability,
        "Crossover probability");

    ValidateProbability(
        config_.mutation_probability,
        "Mutation probability");

    if (config_.max_stagnation_generations <= 0) {
        throw std::invalid_argument(
            "Stagnation limit must be positive");
    }
}

std::vector<life::Field>
GeneticAlgorithm::GenerateInitialPopulation() {
    std::vector<life::Field> genomes(
        static_cast<std::size_t>(config_.population_size));

    const double probability = config_.initial_alive_probability;

    if (probability == 0.0) {
        return genomes;
    }

    if (probability == 1.0) {
        for (auto& genome : genomes) {
            genome.set();
        }

        return genomes;
    }

    std::bernoulli_distribution alive(probability);

    for (auto& genome : genomes) {
        for (std::size_t i = 0; i < genome.size(); ++i) {
            genome[i] = alive(generator_);
        }
    }

    return genomes;
}

std::vector<Individual> GeneticAlgorithm::EvaluatePopulation(
    const std::vector<life::Field>& genomes,
    std::size_t& evaluations) const {
    std::vector<Individual> population;
    population.reserve(genomes.size());

    for (const auto& genome : genomes) {
        const auto evaluation = fitness_->Evaluate(genome);
        ++evaluations;

        population.push_back({genome, evaluation});
    }

    return population;
}

std::vector<life::Field> GeneticAlgorithm::GenerateOffspring(
    const std::vector<Individual>& population) {
    const auto parents = selection_->Select(population, generator_);

    if (parents.size() != population.size()) {
        throw std::logic_error("Invalid parent pool size");
    }

    for (std::size_t index : parents) {
        if (index >= population.size()) {
            throw std::logic_error("Invalid parent index");
        }
    }

    std::vector<life::Field> offspring;
    offspring.reserve(population.size());

    const double probability = config_.crossover_probability;
    std::bernoulli_distribution should_cross(probability);

    for (std::size_t i = 0; i < parents.size(); i += 2) {
        const auto& first = population[parents[i]].genome;
        const auto& second = population[parents[i + 1]].genome;

        const bool cross =
            probability == 1.0 ||
            (probability > 0.0 && should_cross(generator_));

        if (cross) {
            auto children = crossover_->Cross(first, second, generator_);

            offspring.push_back(std::move(children.first));
            offspring.push_back(std::move(children.second));
        } else {
            offspring.push_back(first);
            offspring.push_back(second);
        }
    }

    return offspring;
}

void GeneticAlgorithm::MutatePopulation(
    std::vector<life::Field>& genomes) {
    for (auto& genome : genomes) {
        mutation_->Mutate(
            genome, config_.mutation_probability, generator_);
    }
}

bool GeneticAlgorithm::UpdateBest(
    const std::vector<Individual>& population,
    std::optional<Individual>& best_individual) {
    bool improved = false;

    for (const auto& individual : population) {
        if (!individual.evaluation.valid) {
            continue;
        }

        if (!best_individual ||
            individual.evaluation.criterion <
                best_individual->evaluation.criterion) {
            best_individual = individual;
            improved = true;
        }
    }

    return improved;
}

GAResult GeneticAlgorithm::Run() {
    generator_.seed(config_.seed);

    std::size_t generations = 0;
    std::size_t evaluations = 0;
    std::size_t generations_without_improvement = 0;

    std::optional<Individual> best_individual;

    auto population = EvaluatePopulation(
        GenerateInitialPopulation(), evaluations);

    UpdateBest(population, best_individual);

    const auto stagnation_limit =
        static_cast<std::size_t>(config_.max_stagnation_generations);

    while (generations_without_improvement < stagnation_limit) {
        auto offspring = GenerateOffspring(population);

        MutatePopulation(offspring);

        population = EvaluatePopulation(offspring, evaluations);
        ++generations;

        if (UpdateBest(population, best_individual)) {
            generations_without_improvement = 0;
        } else {
            ++generations_without_improvement;
        }
    }

    if (!best_individual) {
        throw std::runtime_error("No valid solution found");
    }

    return {*best_individual, generations, evaluations};
}

}  // namespace ga
