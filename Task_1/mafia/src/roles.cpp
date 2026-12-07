#include "../include/game/roles.hpp"

#include <iostream>
#include <limits>
#include <random>
#include <utility>

namespace {

std::optional<PlayerId> choose_random_target(
    const std::vector<PlayerId>& targets
)
{
    if (targets.empty()) {
        return std::nullopt;
    }

    thread_local std::mt19937 generator(
        std::random_device{}()
    );

    std::uniform_int_distribution<std::size_t> distribution(
        0,
        targets.size() - 1
    );

    return targets[
        distribution(generator)
    ];
}

}

Civilian::Civilian(PlayerId id, std::string name)
    : Player(id, std::move(name))
{
}

Role Civilian::role() const noexcept
{
    return Role::Civilian;
}

Team Civilian::team() const noexcept
{
    return Team::Civilian;
}

Mafia::Mafia(PlayerId id, std::string name)
    : Player(id, std::move(name))
{
}

Role Mafia::role() const noexcept
{
    return Role::Mafia;
}

Team Mafia::team() const noexcept
{
    return Team::Mafia;
}

std::optional<PlayerId> Mafia::choose_kill_target(
    const std::vector<PlayerId>& possible_targets
) const
{
    if (is_human()) {
        return choose_target_from_console(
            possible_targets,
            "Choose a player for Mafia to kill:"
        );
    }

    return choose_random_target(
        possible_targets
    );
}

KillAction Mafia::kill(
    PlayerId target
) const noexcept
{
    return KillAction{target};
}

Commissioner::Commissioner(
    PlayerId id,
    std::string name
)
    : Player(id, std::move(name))
{
}

Role Commissioner::role() const noexcept
{
    return Role::Commissioner;
}

Team Commissioner::team() const noexcept
{
    return Team::Civilian;
}

CommissionerAction Commissioner::choose_action() const
{
    if (is_human()) {
        while (true) {
            std::cout << "\nCommissioner action:\n";
            std::cout << "1 - Check player\n";
            std::cout << "2 - Shoot player\n";
            std::cout << "Choose action: ";

            int choice;

            if (std::cin >> choice) {
                if (choice == 1) {
                    return CommissionerAction::Check;
                }

                if (choice == 2) {
                    return CommissionerAction::Shoot;
                }

                std::cout
                    << "Invalid action. Try again.\n";
            }
            else {
                std::cin.clear();

                std::cin.ignore(
                    std::numeric_limits<std::streamsize>::max(),
                    '\n'
                );

                std::cout
                    << "Invalid input. Enter 1 or 2.\n";
            }
        }
    }

    thread_local std::mt19937 generator(
        std::random_device{}()
    );

    std::uniform_int_distribution<int> distribution(
        0,
        1
    );

    if (distribution(generator) == 0) {
        return CommissionerAction::Check;
    }

    return CommissionerAction::Shoot;
}

std::optional<PlayerId> Commissioner::choose_target(
    const std::vector<PlayerId>& possible_targets
) const
{
    if (is_human()) {
        return choose_target_from_console(
            possible_targets,
            "Choose Commissioner target:"
        );
    }

    return choose_random_target(
        possible_targets
    );
}

CheckAction Commissioner::check(
    PlayerId target
) const noexcept
{
    return CheckAction{target};
}

KillAction Commissioner::shoot(
    PlayerId target
) const noexcept
{
    return KillAction{target};
}

Doctor::Doctor(
    PlayerId id,
    std::string name
)
    : Player(id, std::move(name)),
      last_healed_(std::nullopt)
{
}

Role Doctor::role() const noexcept
{
    return Role::Doctor;
}

Team Doctor::team() const noexcept
{
    return Team::Civilian;
}

bool Doctor::can_heal(
    PlayerId target
) const noexcept
{
    return !last_healed_.has_value()
        || last_healed_.value() != target;
}

std::optional<PlayerId> Doctor::choose_heal_target(
    const std::vector<PlayerId>& possible_targets
) const
{
    std::vector<PlayerId> allowed_targets;

    for (PlayerId target : possible_targets) {
        if (can_heal(target)) {
            allowed_targets.push_back(target);
        }
    }

    if (is_human()) {
        return choose_target_from_console(
            allowed_targets,
            "Choose a player to heal:"
        );
    }

    return choose_random_target(
        allowed_targets
    );
}

std::optional<HealAction> Doctor::heal(
    PlayerId target
)
{
    if (!can_heal(target)) {
        return std::nullopt;
    }

    last_healed_ = target;

    return HealAction{target};
}

std::optional<PlayerId> Doctor::last_healed() const noexcept
{
    return last_healed_;
}

Maniac::Maniac(
    PlayerId id,
    std::string name
)
    : Player(id, std::move(name))
{
}

Role Maniac::role() const noexcept
{
    return Role::Maniac;
}

Team Maniac::team() const noexcept
{
    return Team::Neutral;
}

std::optional<PlayerId> Maniac::choose_kill_target(
    const std::vector<PlayerId>& possible_targets
) const
{
    if (is_human()) {
        return choose_target_from_console(
            possible_targets,
            "Choose a player to kill:"
        );
    }

    return choose_random_target(
        possible_targets
    );
}

KillAction Maniac::kill(
    PlayerId target
) const noexcept
{
    return KillAction{target};
}
