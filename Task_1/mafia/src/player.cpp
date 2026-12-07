#include "../include/game/player.hpp"

#include <algorithm>
#include <iostream>
#include <limits>
#include <random>
#include <utility>

Player::Player(PlayerId id, std::string name)
    : id_(id),
      name_(std::move(name)),
      alive_(true),
      is_human_(false)
{
}

PlayerId Player::id() const noexcept
{
    return id_;
}

const std::string& Player::name() const noexcept
{
    return name_;
}

bool Player::is_alive() const noexcept
{
    return alive_;
}

void Player::kill() noexcept
{
    alive_ = false;
}

bool Player::is_human() const noexcept
{
    return is_human_;
}

void Player::set_human(bool value) noexcept
{
    is_human_ = value;
}

std::optional<PlayerId> Player::choose_target_from_console(
    const std::vector<PlayerId>& possible_targets,
    const std::string& message
) const
{
    if (possible_targets.empty()) {
        return std::nullopt;
    }

    while (true) {
        std::cout << name() << ":\n";
        std::cout << message << "\n";
        std::cout << "Possible targets: ";

        for (PlayerId target : possible_targets) {
            std::cout << target << " ";
        }

        std::cout << "\nEnter player id: ";

        PlayerId target;

        if (std::cin >> target) {
            const bool valid =
                std::find(
                    possible_targets.begin(),
                    possible_targets.end(),
                    target
                ) != possible_targets.end();

            if (valid) {
                return target;
            }

            std::cout << "Invalid player id. Try again.\n";
        }
        else {
            std::cin.clear();

            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(),
                '\n'
            );

            std::cout
                << "Invalid input. Enter a player id.\n";
        }
    }
}

std::optional<PlayerId> Player::choose_vote_target(
    const std::vector<PlayerId>& possible_targets
) const
{
    if (!is_alive()) {
        return std::nullopt;
    }

    if (possible_targets.empty()) {
        return std::nullopt;
    }

    if (is_human()) {
        return choose_target_from_console(
            possible_targets,
            "Choose a player to vote against:"
        );
    }

    thread_local std::mt19937 generator(
        std::random_device{}()
    );

    std::uniform_int_distribution<std::size_t> distribution(
        0,
        possible_targets.size() - 1
    );

    return possible_targets[
        distribution(generator)
    ];
}
