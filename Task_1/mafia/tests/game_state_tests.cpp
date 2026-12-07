#include <cassert>
#include <iostream>

#include "../include/game/game_state.hpp"
#include "../include/game/roles.hpp"


void test_initial_state()
{
    GameState state;

    assert(state.players().empty());
    assert(state.round() == 1);
    assert(state.phase() == GamePhase::Day);
    assert(state.game_over() == false);
}


void test_add_players()
{
    GameState state;

    SharedPtr<Player> player1(
        new Civilian(1, "Player1")
    );

    SharedPtr<Player> player2(
        new Mafia(2, "Player2")
    );

    state.add_player(player1);
    state.add_player(player2);

    auto players = state.players();

    assert(players.size() == 2);

    assert(players[0]->id() == 1);
    assert(players[0]->name() == "Player1");
    assert(players[0]->role() == Role::Civilian);

    assert(players[1]->id() == 2);
    assert(players[1]->name() == "Player2");
    assert(players[1]->role() == Role::Mafia);
}


void test_shared_players()
{
    GameState state;

    SharedPtr<Player> player(
        new Civilian(1, "Player1")
    );

    state.add_player(player);

    auto players = state.players();

    // GameState и переменная player должны владеть
    // одним и тем же объектом.
    assert(players[0].get() == player.get());

    player->kill();

    // Изменение видно и через указатель,
    // полученный из GameState.
    assert(players[0]->is_alive() == false);
}


void test_phase()
{
    GameState state;

    assert(state.phase() == GamePhase::Day);

    state.set_phase(GamePhase::Night);

    assert(state.phase() == GamePhase::Night);

    state.set_phase(GamePhase::Day);

    assert(state.phase() == GamePhase::Day);
}


void test_round()
{
    GameState state;

    assert(state.round() == 1);

    state.next_round();

    assert(state.round() == 2);

    state.next_round();

    assert(state.round() == 3);
}


void test_finish_game()
{
    GameState state;

    assert(state.game_over() == false);

    state.finish_game();

    assert(state.game_over() == true);
}


int main()
{
    test_initial_state();
    test_add_players();
    test_shared_players();
    test_phase();
    test_round();
    test_finish_game();

    std::cout << "All GameState tests passed!\n";

    return 0;
}
