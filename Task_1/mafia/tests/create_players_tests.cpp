#include <cassert>
#include <iostream>

#include "../include/game/game.hpp"
#include "../include/game/roles.hpp"

std::size_t count_role(
    const std::vector<SharedPtr<Player>>& players,
    Role role
)
{
    std::size_t count = 0;

    for (const auto& player : players) {
        if (player->role() == role) {
            ++count;
        }
    }

    return count;
}

void test_create_players_5()
{
    Game game(AnnouncementMode::Open);

    game.create_players(5);

    auto players = game.state()->players();

    assert(players.size() == 5);

    assert(count_role(players, Role::Mafia) == 1);

    assert(count_role(players, Role::Commissioner) == 1);
    assert(count_role(players, Role::Doctor) == 1);
    assert(count_role(players, Role::Maniac) == 1);

    assert(count_role(players, Role::Civilian) == 1);

    for (std::size_t i = 0; i < players.size(); ++i) {
        assert(players[i]->id() == i + 1);
    }
}

void test_create_players_10()
{
    Game game(AnnouncementMode::Open);

    game.create_players(10);

    auto players = game.state()->players();

    assert(players.size() == 10);

    assert(count_role(players, Role::Mafia) == 3);

    assert(count_role(players, Role::Commissioner) == 1);
    assert(count_role(players, Role::Doctor) == 1);
    assert(count_role(players, Role::Maniac) == 1);

    assert(count_role(players, Role::Civilian) == 4);

    for (std::size_t i = 0; i < players.size(); ++i) {
        assert(players[i]->id() == i + 1);
    }
}

void test_player_ids_and_names()
{
    Game game(AnnouncementMode::Open);

    game.create_players(10);

    auto players = game.state()->players();

    for (std::size_t i = 0; i < players.size(); ++i) {

        PlayerId expected_id = i + 1;

        assert(players[i]->id() == expected_id);

        assert(
            players[i]->name()
            == "Player" + std::to_string(expected_id)
        );
    }

    for (std::size_t i = 0; i < players.size(); ++i) {
        for (std::size_t j = i + 1; j < players.size(); ++j) {

            assert(
                players[i]->id()
                != players[j]->id()
            );
        }
    }
}

void test_create_players_6()
{
    Game game(AnnouncementMode::Open);

    game.create_players(6);

    auto players = game.state()->players();

    assert(players.size() == 6);

    assert(count_role(players, Role::Mafia) == 2);
    assert(count_role(players, Role::Commissioner) == 1);
    assert(count_role(players, Role::Doctor) == 1);
    assert(count_role(players, Role::Maniac) == 1);
    assert(count_role(players, Role::Civilian) == 1);
}

void test_automatic_mode_no_human()
{
    Game game(
        AnnouncementMode::Open,
        GameMode::Automatic
    );

    game.create_players(10);

    auto players = game.state()->players();

    assert(game.game_mode() == GameMode::Automatic);

    for (const auto& player : players) {
        assert(!player->is_human());
    }
}

void test_interactive_only_player1_human()
{
    Game game(
        AnnouncementMode::Open,
        GameMode::Interactive
    );

    game.create_players(10);

    auto players = game.state()->players();

    assert(game.game_mode() == GameMode::Interactive);

    for (const auto& player : players) {
        if (player->id() == 1) {
            assert(player->is_human());
        }
        else {
            assert(!player->is_human());
        }
    }
}

int main()
{
    test_create_players_5();
    test_create_players_6();
    test_create_players_10();

    test_player_ids_and_names();

    test_automatic_mode_no_human();
    test_interactive_only_player1_human();

    std::cout
        << "All create_players tests passed!\n";

    return 0;
}
