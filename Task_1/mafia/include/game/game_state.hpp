#pragma once

#include "player.hpp"
#include "../memory/shared_ptr.hpp"

#include <cstddef>
#include <mutex>
#include <vector>


enum class GamePhase {
    Day,
    Night
};


class GameState {
private:
    std::vector<SharedPtr<Player>> players_;

    std::size_t round_;
    GamePhase phase_;
    bool game_over_;

    mutable std::mutex mutex_;

public:
    GameState();

    void add_player(const SharedPtr<Player>& player);

    std::vector<SharedPtr<Player>> players() const;

    std::size_t round() const;

    GamePhase phase() const;

    bool game_over() const;


    void next_round();

    void set_phase(GamePhase phase);

    void finish_game();
};
