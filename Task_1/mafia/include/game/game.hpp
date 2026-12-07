#pragma once

#include "game_state.hpp"
#include "host.hpp"

#include <cstddef>
#include <optional>
#include <vector>

enum class GameMode {
    Automatic,
    Interactive
};

enum class LogMode {
    Short,
    Full
};

enum class GameResult {
    InProgress,
    CiviliansWin,
    MafiaWin,
    ManiacWin
};

class Game {
private:
    SharedPtr<GameState> state_;
    Host host_;
    GameMode game_mode_;
    LogMode log_mode_;
    GameResult result_;

    SharedPtr<Player> find_player(
        PlayerId id
    ) const;

    std::optional<PlayerId> resolve_mafia_target(
        const std::vector<PlayerId>& proposals
    ) const;

public:
    explicit Game(
        AnnouncementMode mode,
        GameMode game_mode = GameMode::Automatic,
        LogMode log_mode = LogMode::Short
    );

    SharedPtr<GameState> state() const;

    GameMode game_mode() const noexcept;

    LogMode log_mode() const noexcept;

    GameResult result() const noexcept;

    void add_player(
        const SharedPtr<Player>& player
    );

    void create_players(
        std::size_t player_count
    );

    std::vector<DayVote> generate_day_votes() const;

    DayVoteResult process_day(
        const std::vector<DayVote>& votes,
        TiePolicy tie_policy = TiePolicy::NoElimination
    );

    NightActions generate_night_actions();

    NightResult process_night(
        const NightActions& actions
    );

    GameResult check_winner();

    GameResult run(
        TiePolicy tie_policy = TiePolicy::NoElimination
    );
};
