#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

using PlayerId = std::size_t;

enum class Team {
    Civilian,
    Mafia,
    Neutral
};

enum class Role {
    Civilian,
    Mafia,
    Commissioner,
    Doctor,
    Maniac
};

class Player {
private:
    PlayerId id_;
    std::string name_;
    bool alive_;
    bool is_human_;

protected:
    std::optional<PlayerId> choose_target_from_console(
        const std::vector<PlayerId>& possible_targets,
        const std::string& message
    ) const;

public:
    Player(PlayerId id, std::string name);
    virtual ~Player() = default;

    PlayerId id() const noexcept;
    const std::string& name() const noexcept;

    bool is_alive() const noexcept;
    void kill() noexcept;

    bool is_human() const noexcept;
    void set_human(bool value) noexcept;

    virtual Role role() const noexcept = 0;
    virtual Team team() const noexcept = 0;

    virtual std::optional<PlayerId> choose_vote_target(
        const std::vector<PlayerId>& possible_targets
    ) const;
};
