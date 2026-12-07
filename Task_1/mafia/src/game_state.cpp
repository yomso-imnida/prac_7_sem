#include "../include/game/game_state.hpp"


GameState::GameState()
    : round_(1),
      phase_(GamePhase::Day),
      game_over_(false)
{
}


void GameState::add_player(const SharedPtr<Player>& player)
{
    std::lock_guard<std::mutex> lock(mutex_);

    players_.push_back(player);
}


std::vector<SharedPtr<Player>> GameState::players() const
{
    std::lock_guard<std::mutex> lock(mutex_);

    return players_;
}


std::size_t GameState::round() const
{
    std::lock_guard<std::mutex> lock(mutex_);

    return round_;
}


GamePhase GameState::phase() const
{
    std::lock_guard<std::mutex> lock(mutex_);

    return phase_;
}


bool GameState::game_over() const
{
    std::lock_guard<std::mutex> lock(mutex_);

    return game_over_;
}


void GameState::next_round()
{
    std::lock_guard<std::mutex> lock(mutex_);

    ++round_;
}


void GameState::set_phase(GamePhase phase)
{
    std::lock_guard<std::mutex> lock(mutex_);

    phase_ = phase;
}


void GameState::finish_game()
{
    std::lock_guard<std::mutex> lock(mutex_);

    game_over_ = true;
}
