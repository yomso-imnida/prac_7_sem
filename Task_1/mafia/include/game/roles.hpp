#pragma once

#include "player.hpp"

#include <optional>
#include <string>
#include <vector>

struct KillAction {
    PlayerId target;
};

struct HealAction {
    PlayerId target;
};

struct CheckAction {
    PlayerId target;
};

enum class CommissionerAction {
    Check,
    Shoot
};

class Civilian : public Player {
public:
    Civilian(PlayerId id, std::string name);

    Role role() const noexcept override;
    Team team() const noexcept override;
};

class Mafia : public Player {
public:
    Mafia(PlayerId id, std::string name);

    Role role() const noexcept override;
    Team team() const noexcept override;

    virtual std::optional<PlayerId> choose_kill_target(
        const std::vector<PlayerId>& possible_targets
    ) const;

    KillAction kill(PlayerId target) const noexcept;
};

class Commissioner : public Player {
public:
    Commissioner(PlayerId id, std::string name);

    Role role() const noexcept override;
    Team team() const noexcept override;

    virtual CommissionerAction choose_action() const;

    virtual std::optional<PlayerId> choose_target(
        const std::vector<PlayerId>& possible_targets
    ) const;

    CheckAction check(PlayerId target) const noexcept;
    KillAction shoot(PlayerId target) const noexcept;
};

class Doctor : public Player {
private:
    std::optional<PlayerId> last_healed_;

public:
    Doctor(PlayerId id, std::string name);

    Role role() const noexcept override;
    Team team() const noexcept override;

    virtual std::optional<PlayerId> choose_heal_target(
        const std::vector<PlayerId>& possible_targets
    ) const;

    bool can_heal(PlayerId target) const noexcept;

    std::optional<HealAction> heal(
        PlayerId target
    );

    std::optional<PlayerId> last_healed() const noexcept;
};

class Maniac : public Player {
public:
    Maniac(PlayerId id, std::string name);

    Role role() const noexcept override;
    Team team() const noexcept override;

    virtual std::optional<PlayerId> choose_kill_target(
        const std::vector<PlayerId>& possible_targets
    ) const;

    KillAction kill(PlayerId target) const noexcept;
};
