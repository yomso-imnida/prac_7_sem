#include <cassert>
#include <iostream>
#include <utility>
#include <vector>
#include <atomic>
#include <barrier>
#include <thread>

#include "../include/game/game.hpp"
#include "../include/game/roles.hpp"

class FixedVoteCivilian : public Civilian {
private:
    PlayerId vote_target_;

public:
    FixedVoteCivilian(
        PlayerId id,
        std::string name,
        PlayerId vote_target
    )
        : Civilian(id, std::move(name)),
          vote_target_(vote_target)
    {
    }

    std::optional<PlayerId> choose_vote_target(
        const std::vector<PlayerId>&
    ) const override
    {
        return vote_target_;
    }
};

class FixedMafia : public Mafia {
private:
    PlayerId vote_target_;
    PlayerId kill_target_;

public:
    FixedMafia(
        PlayerId id,
        std::string name,
        PlayerId vote_target,
        PlayerId kill_target
    )
        : Mafia(id, std::move(name)),
          vote_target_(vote_target),
          kill_target_(kill_target)
    {
    }

    std::optional<PlayerId> choose_vote_target(
        const std::vector<PlayerId>&
    ) const override
    {
        return vote_target_;
    }

    std::optional<PlayerId> choose_kill_target(
        const std::vector<PlayerId>&
    ) const override
    {
        return kill_target_;
    }
};

class ThreadVoteCivilian : public Civilian {
private:
    PlayerId target_;
    std::barrier<>* barrier_;

public:
    mutable std::thread::id thread_id;
    mutable std::atomic<int> calls{0};

    ThreadVoteCivilian(
        PlayerId id,
        std::string name,
        PlayerId target,
        std::barrier<>* barrier
    )
        : Civilian(id, std::move(name)),
          target_(target),
          barrier_(barrier)
    {
    }

    std::optional<PlayerId> choose_vote_target(
        const std::vector<PlayerId>&
    ) const override
    {
        ++calls;
        thread_id = std::this_thread::get_id();

        if (barrier_ != nullptr) {
            barrier_->arrive_and_wait();
        }

        return target_;
    }
};

class ThreadMafia : public Mafia {
private:
    PlayerId target_;
    std::barrier<>* barrier_;

public:
    mutable std::thread::id thread_id;
    mutable std::atomic<int> calls{0};

    ThreadMafia(
        PlayerId id,
        std::string name,
        PlayerId target,
        std::barrier<>* barrier
    )
        : Mafia(id, std::move(name)),
          target_(target),
          barrier_(barrier)
    {
    }

    std::optional<PlayerId> choose_kill_target(
        const std::vector<PlayerId>&
    ) const override
    {
        ++calls;
        thread_id = std::this_thread::get_id();

        if (barrier_ != nullptr) {
            barrier_->arrive_and_wait();
        }

        return target_;
    }
};

class ThreadDoctor : public Doctor {
private:
    PlayerId target_;
    std::barrier<>* barrier_;

public:
    mutable std::thread::id thread_id;
    mutable std::atomic<int> calls{0};

    ThreadDoctor(
        PlayerId id,
        std::string name,
        PlayerId target,
        std::barrier<>* barrier
    )
        : Doctor(id, std::move(name)),
          target_(target),
          barrier_(barrier)
    {
    }

    std::optional<PlayerId> choose_heal_target(
        const std::vector<PlayerId>&
    ) const override
    {
        ++calls;
        thread_id = std::this_thread::get_id();

        if (barrier_ != nullptr) {
            barrier_->arrive_and_wait();
        }

        return target_;
    }
};

class ThreadCommissioner : public Commissioner {
private:
    PlayerId target_;
    std::barrier<>* barrier_;

public:
    mutable std::thread::id action_thread_id;
    mutable std::thread::id target_thread_id;
    mutable std::atomic<int> action_calls{0};
    mutable std::atomic<int> target_calls{0};

    ThreadCommissioner(
        PlayerId id,
        std::string name,
        PlayerId target,
        std::barrier<>* barrier
    )
        : Commissioner(id, std::move(name)),
          target_(target),
          barrier_(barrier)
    {
    }

    CommissionerAction choose_action() const override
    {
        ++action_calls;
        action_thread_id = std::this_thread::get_id();

        if (barrier_ != nullptr) {
            barrier_->arrive_and_wait();
        }

        return CommissionerAction::Check;
    }

    std::optional<PlayerId> choose_target(
        const std::vector<PlayerId>&
    ) const override
    {
        ++target_calls;
        target_thread_id = std::this_thread::get_id();

        return target_;
    }
};

class ThreadManiac : public Maniac {
private:
    PlayerId target_;
    std::barrier<>* barrier_;

public:
    mutable std::thread::id thread_id;
    mutable std::atomic<int> calls{0};

    ThreadManiac(
        PlayerId id,
        std::string name,
        PlayerId target,
        std::barrier<>* barrier
    )
        : Maniac(id, std::move(name)),
          target_(target),
          barrier_(barrier)
    {
    }

    std::optional<PlayerId> choose_kill_target(
        const std::vector<PlayerId>&
    ) const override
    {
        ++calls;
        thread_id = std::this_thread::get_id();

        if (barrier_ != nullptr) {
            barrier_->arrive_and_wait();
        }

        return target_;
    }
};

void test_add_players()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Civilian(1, "Civilian"))
    );

    game.add_player(
        SharedPtr<Player>(new Mafia(2, "Mafia"))
    );

    auto players = game.state()->players();

    assert(players.size() == 2);

    assert(players[0]->role() == Role::Civilian);
    assert(players[1]->role() == Role::Mafia);
}

void test_day_voting()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Mafia(1, "Mafia"))
    );

    game.add_player(
        SharedPtr<Player>(new Maniac(2, "Maniac"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(3, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(4, "Civilian2"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(5, "Civilian3"))
    );

    std::vector<DayVote> votes = {
        {1, 4},
        {2, 4},
        {3, 4},
        {4, 3},
        {5, 3}
    };

    DayVoteResult result =
        game.process_day(votes);

    assert(result.eliminated.has_value());
    assert(result.eliminated.value() == 4);

    auto players = game.state()->players();

    assert(players[3]->id() == 4);
    assert(players[3]->is_alive() == false);

    assert(players[0]->is_alive());
    assert(players[1]->is_alive());
    assert(players[2]->is_alive());
    assert(players[4]->is_alive());

    assert(game.result() == GameResult::InProgress);
    assert(game.state()->phase() == GamePhase::Night);
}

void test_day_voting_tie_no_elimination()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Mafia(1, "Mafia"))
    );

    game.add_player(
        SharedPtr<Player>(new Maniac(2, "Maniac"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(3, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(4, "Civilian2"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(5, "Civilian3"))
    );

    std::vector<DayVote> votes = {
        {1, 3},
        {2, 4},
        {3, 4},
        {4, 3},
        {5, 2}
    };

    DayVoteResult result =
        game.process_day(votes);

    assert(!result.eliminated.has_value());

    auto players = game.state()->players();

    for (const auto& player : players) {
        assert(player->is_alive());
    }

    assert(game.result() == GameResult::InProgress);
    assert(game.state()->phase() == GamePhase::Night);
}

void test_day_voting_tie_random_elimination()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Mafia(1, "Mafia"))
    );

    game.add_player(
        SharedPtr<Player>(new Maniac(2, "Maniac"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(3, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(4, "Civilian2"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(5, "Civilian3"))
    );

    std::vector<DayVote> votes = {
        {1, 3},
        {2, 4},
        {3, 4},
        {4, 3},
        {5, 2}
    };

    DayVoteResult result =
        game.process_day(
            votes,
            TiePolicy::RandomElimination
        );

    assert(result.eliminated.has_value());

    PlayerId eliminated =
        result.eliminated.value();

    assert(eliminated == 3 || eliminated == 4);

    auto players = game.state()->players();

    for (const auto& player : players) {
        if (player->id() == eliminated) {
            assert(player->is_alive() == false);
        }
    }

    if (eliminated == 3) {
        assert(players[3]->is_alive());
    }
    else {
        assert(players[2]->is_alive());
    }
}

void test_invalid_day_votes()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Mafia(1, "Mafia"))
    );

    game.add_player(
        SharedPtr<Player>(new Maniac(2, "Maniac"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(3, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(4, "Civilian2"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(5, "Civilian3"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(6, "Civilian4"))
    );

    auto players = game.state()->players();

    players[5]->kill();

    std::vector<DayVote> votes = {
        {1, 3},
        {2, 3},
        {3, 3},
        {4, 99},
        {5, 6},
        {6, 3},
        {99, 3}
    };

    DayVoteResult result =
        game.process_day(votes);

    assert(result.eliminated.has_value());
    assert(result.eliminated.value() == 3);

    players = game.state()->players();

    assert(players[2]->is_alive() == false);
    assert(players[5]->is_alive() == false);

    assert(players[0]->is_alive());
    assert(players[1]->is_alive());
    assert(players[3]->is_alive());
    assert(players[4]->is_alive());
}

void test_process_night()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Mafia(1, "Mafia"))
    );

    game.add_player(
        SharedPtr<Player>(new Maniac(2, "Maniac"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(3, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(4, "Civilian2"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(5, "Civilian3"))
    );

    NightActions actions;

    actions.mafia_kill = KillAction{5};

    NightResult result =
        game.process_night(actions);

    assert(result.killed.size() == 1);
    assert(result.killed[0] == 5);

    auto players = game.state()->players();

    assert(players[4]->is_alive() == false);

    assert(game.result() == GameResult::InProgress);

    assert(game.state()->round() == 2);
    assert(game.state()->phase() == GamePhase::Day);
}

void test_civilians_win()
{
    Game game(AnnouncementMode::Open);

    SharedPtr<Player> civilian(
        new Civilian(1, "Civilian")
    );

    SharedPtr<Player> mafia(
        new Mafia(2, "Mafia")
    );

    game.add_player(civilian);
    game.add_player(mafia);

    mafia->kill();

    GameResult result =
        game.check_winner();

    assert(result == GameResult::CiviliansWin);
    assert(game.state()->game_over());
}

void test_mafia_win_equal_numbers()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Mafia(1, "Mafia"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(2, "Civilian"))
    );

    GameResult result =
        game.check_winner();

    assert(result == GameResult::MafiaWin);
    assert(game.state()->game_over());
}

void test_mafia_win_majority()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Mafia(1, "Mafia1"))
    );

    game.add_player(
        SharedPtr<Player>(new Mafia(2, "Mafia2"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(3, "Civilian"))
    );

    GameResult result =
        game.check_winner();

    assert(result == GameResult::MafiaWin);
    assert(game.state()->game_over());
}

void test_maniac_win_against_civilian()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Maniac(1, "Maniac"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(2, "Civilian"))
    );

    GameResult result =
        game.check_winner();

    assert(result == GameResult::ManiacWin);
    assert(game.state()->game_over());
}

void test_maniac_win_alone()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Maniac(1, "Maniac"))
    );

    GameResult result =
        game.check_winner();

    assert(result == GameResult::ManiacWin);
    assert(game.state()->game_over());
}

void test_mafia_maniac_equal_game_continues()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Mafia(1, "Mafia"))
    );

    game.add_player(
        SharedPtr<Player>(new Maniac(2, "Maniac"))
    );

    GameResult result =
        game.check_winner();

    assert(result == GameResult::InProgress);
    assert(game.state()->game_over() == false);
}

void test_doctor_saves_player()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Mafia(1, "Mafia"))
    );

    game.add_player(
        SharedPtr<Player>(new Maniac(2, "Maniac"))
    );

    game.add_player(
        SharedPtr<Player>(new Doctor(3, "Doctor"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(4, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(5, "Civilian2"))
    );

    NightActions actions;

    actions.mafia_kill = KillAction{4};
    actions.doctor_heal = HealAction{4};

    NightResult result =
        game.process_night(actions);

    assert(result.killed.empty());

    auto players = game.state()->players();

    assert(players[3]->is_alive());
}

void test_duplicate_vote()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Mafia(1, "Mafia"))
    );

    game.add_player(
        SharedPtr<Player>(new Maniac(2, "Maniac"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(3, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(4, "Civilian2"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(5, "Civilian3"))
    );

    std::vector<DayVote> votes = {
        {1, 3},
        {1, 3},
        {2, 4}
    };

    DayVoteResult result =
        game.process_day(votes);

    assert(!result.eliminated.has_value());
}

void test_generate_day_votes()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Mafia(1, "Mafia"))
    );

    game.add_player(
        SharedPtr<Player>(new Maniac(2, "Maniac"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(3, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(4, "Civilian2"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(5, "Civilian3"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(6, "DeadCivilian"))
    );

    auto players = game.state()->players();

    players[5]->kill();

    std::vector<DayVote> votes =
        game.generate_day_votes();

    assert(votes.size() == 5);

    std::vector<std::size_t> voter_count(7, 0);

    for (const DayVote& vote : votes) {
        assert(vote.voter >= 1);
        assert(vote.voter <= 6);

        SharedPtr<Player> voter;

        for (const auto& player : players) {
            if (player->id() == vote.voter) {
                voter = player;
                break;
            }
        }

        assert(voter.get() != nullptr);
        assert(voter->is_alive());

        ++voter_count[vote.voter];

        assert(vote.voter != vote.target);

        SharedPtr<Player> target;

        for (const auto& player : players) {
            if (player->id() == vote.target) {
                target = player;
                break;
            }
        }

        assert(target.get() != nullptr);
        assert(target->is_alive());
    }

    for (PlayerId id = 1; id <= 5; ++id) {
        assert(voter_count[id] == 1);
    }

    assert(voter_count[6] == 0);

    for (const DayVote& vote : votes) {
        assert(vote.target != 6);
    }
}

void test_dead_roles_do_nothing()
{
    Game game(AnnouncementMode::Open);

    SharedPtr<Player> mafia(
        new Mafia(1, "Mafia")
    );

    SharedPtr<Player> doctor(
        new Doctor(2, "Doctor")
    );

    SharedPtr<Player> commissioner(
        new Commissioner(3, "Commissioner")
    );

    SharedPtr<Player> maniac(
        new Maniac(4, "Maniac")
    );

    game.add_player(mafia);
    game.add_player(doctor);
    game.add_player(commissioner);
    game.add_player(maniac);

    game.add_player(
        SharedPtr<Player>(new Civilian(5, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(6, "Civilian2"))
    );

    mafia->kill();
    doctor->kill();
    commissioner->kill();
    maniac->kill();

    NightActions actions =
        game.generate_night_actions();

    assert(!actions.mafia_kill.has_value());
    assert(!actions.doctor_heal.has_value());
    assert(!actions.commissioner_check.has_value());
    assert(!actions.commissioner_shot.has_value());
    assert(!actions.maniac_kill.has_value());
}

void test_mafia_generates_one_kill()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Mafia(1, "Mafia1"))
    );

    game.add_player(
        SharedPtr<Player>(new Mafia(2, "Mafia2"))
    );

    game.add_player(
        SharedPtr<Player>(new Mafia(3, "Mafia3"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(4, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(5, "Civilian2"))
    );

    NightActions actions =
        game.generate_night_actions();

    assert(actions.mafia_kill.has_value());

    PlayerId target =
        actions.mafia_kill->target;

    auto players = game.state()->players();

    SharedPtr<Player> target_player;

    for (const auto& player : players) {
        if (player->id() == target) {
            target_player = player;
            break;
        }
    }

    assert(target_player.get() != nullptr);
    assert(target_player->is_alive());
    assert(target_player->team() != Team::Mafia);
}

void test_doctor_generates_valid_heal()
{
    Game game(AnnouncementMode::Open);

    SharedPtr<Player> doctor_player(
        new Doctor(1, "Doctor")
    );

    game.add_player(doctor_player);

    game.add_player(
        SharedPtr<Player>(new Civilian(2, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(3, "Civilian2"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(4, "Civilian3"))
    );

    auto players = game.state()->players();

    players[3]->kill();

    NightActions first =
        game.generate_night_actions();

    assert(first.doctor_heal.has_value());

    PlayerId first_target =
        first.doctor_heal->target;

    SharedPtr<Player> first_target_player;

    for (const auto& player : players) {
        if (player->id() == first_target) {
            first_target_player = player;
            break;
        }
    }

    assert(first_target_player.get() != nullptr);
    assert(first_target_player->is_alive());
    assert(first_target != 4);

    NightActions second =
        game.generate_night_actions();

    assert(second.doctor_heal.has_value());

    PlayerId second_target =
        second.doctor_heal->target;

    assert(second_target != first_target);

    SharedPtr<Player> second_target_player;

    for (const auto& player : players) {
        if (player->id() == second_target) {
            second_target_player = player;
            break;
        }
    }

    assert(second_target_player.get() != nullptr);
    assert(second_target_player->is_alive());
    assert(second_target != 4);
}

void test_commissioner_generates_one_action()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(
            new Commissioner(1, "Commissioner")
        )
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(2, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(3, "Civilian2"))
    );

    NightActions actions =
        game.generate_night_actions();

    bool has_check =
        actions.commissioner_check.has_value();

    bool has_shot =
        actions.commissioner_shot.has_value();

    assert(has_check != has_shot);

    PlayerId target;

    if (has_check) {
        target = actions.commissioner_check->target;
    }
    else {
        target = actions.commissioner_shot->target;
    }

    assert(target != 1);

    auto players = game.state()->players();

    SharedPtr<Player> target_player;

    for (const auto& player : players) {
        if (player->id() == target) {
            target_player = player;
            break;
        }
    }

    assert(target_player.get() != nullptr);
    assert(target_player->is_alive());
}

void test_maniac_generates_valid_kill()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(new Maniac(1, "Maniac"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(2, "Civilian1"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(3, "Civilian2"))
    );

    game.add_player(
        SharedPtr<Player>(new Civilian(4, "Civilian3"))
    );

    auto players = game.state()->players();

    players[3]->kill();

    NightActions actions =
        game.generate_night_actions();

    assert(actions.maniac_kill.has_value());

    PlayerId target =
        actions.maniac_kill->target;

    assert(target != 1);
    assert(target != 4);

    SharedPtr<Player> target_player;

    for (const auto& player : players) {
        if (player->id() == target) {
            target_player = player;
            break;
        }
    }

    assert(target_player.get() != nullptr);
    assert(target_player->is_alive());
}

void test_choose_methods()
{
    std::vector<PlayerId> targets = {
        2, 3, 4
    };

    Civilian civilian(1, "Civilian");

    auto vote_target =
        civilian.choose_vote_target(targets);

    assert(vote_target.has_value());

    assert(
        vote_target.value() == 2 ||
        vote_target.value() == 3 ||
        vote_target.value() == 4
    );

    Mafia mafia(1, "Mafia");

    auto mafia_target =
        mafia.choose_kill_target(targets);

    assert(mafia_target.has_value());

    assert(
        mafia_target.value() == 2 ||
        mafia_target.value() == 3 ||
        mafia_target.value() == 4
    );

    Maniac maniac(1, "Maniac");

    auto maniac_target =
        maniac.choose_kill_target(targets);

    assert(maniac_target.has_value());

    assert(
        maniac_target.value() == 2 ||
        maniac_target.value() == 3 ||
        maniac_target.value() == 4
    );

    Commissioner commissioner(
        1,
        "Commissioner"
    );

    auto commissioner_target =
        commissioner.choose_target(targets);

    assert(commissioner_target.has_value());

    assert(
        commissioner_target.value() == 2 ||
        commissioner_target.value() == 3 ||
        commissioner_target.value() == 4
    );

    CommissionerAction action =
        commissioner.choose_action();

    assert(
        action == CommissionerAction::Check ||
        action == CommissionerAction::Shoot
    );

    Doctor doctor(1, "Doctor");

    auto first_heal =
        doctor.choose_heal_target(targets);

    assert(first_heal.has_value());

    assert(
        first_heal.value() == 2 ||
        first_heal.value() == 3 ||
        first_heal.value() == 4
    );

    doctor.heal(first_heal.value());

    auto second_heal =
        doctor.choose_heal_target(targets);

    assert(second_heal.has_value());

    assert(
        second_heal.value() !=
        first_heal.value()
    );
}

void test_choose_methods_with_no_targets()
{
    std::vector<PlayerId> targets;

    Civilian civilian(1, "Civilian");

    assert(
        !civilian
            .choose_vote_target(targets)
            .has_value()
    );

    Mafia mafia(2, "Mafia");

    assert(
        !mafia
            .choose_kill_target(targets)
            .has_value()
    );

    Maniac maniac(3, "Maniac");

    assert(
        !maniac
            .choose_kill_target(targets)
            .has_value()
    );

    Commissioner commissioner(
        4,
        "Commissioner"
    );

    assert(
        !commissioner
            .choose_target(targets)
            .has_value()
    );

    Doctor doctor(5, "Doctor");

    assert(
        !doctor
            .choose_heal_target(targets)
            .has_value()
    );
}

void test_mafia_collective_majority()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(
            new FixedMafia(
                1,
                "Mafia1",
                4,
                4
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new FixedMafia(
                2,
                "Mafia2",
                4,
                5
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new FixedMafia(
                3,
                "Mafia3",
                4,
                4
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(
                4,
                "Civilian1"
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(
                5,
                "Civilian2"
            )
        )
    );

    NightActions actions =
        game.generate_night_actions();

    assert(
        actions.mafia_kill.has_value()
    );

    assert(
        actions.mafia_kill->target == 4
    );
}

void test_mafia_collective_tie()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(
            new FixedMafia(
                1,
                "Mafia1",
                3,
                3
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new FixedMafia(
                2,
                "Mafia2",
                4,
                4
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(
                3,
                "Civilian1"
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(
                4,
                "Civilian2"
            )
        )
    );

    NightActions actions =
        game.generate_night_actions();

    assert(
        actions.mafia_kill.has_value()
    );

    PlayerId target =
        actions.mafia_kill->target;

    assert(
        target == 3 ||
        target == 4
    );
}

void test_dead_mafia_does_not_propose_target()
{
    Game game(AnnouncementMode::Open);

    SharedPtr<Player> mafia1(
        new FixedMafia(
            1,
            "Mafia1",
            4,
            4
        )
    );

    SharedPtr<Player> mafia2(
        new FixedMafia(
            2,
            "Mafia2",
            4,
            5
        )
    );

    SharedPtr<Player> mafia3(
        new FixedMafia(
            3,
            "Mafia3",
            4,
            5
        )
    );

    game.add_player(mafia1);
    game.add_player(mafia2);
    game.add_player(mafia3);

    game.add_player(
        SharedPtr<Player>(
            new Civilian(
                4,
                "Civilian1"
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(
                5,
                "Civilian2"
            )
        )
    );

    mafia2->kill();
    mafia3->kill();

    NightActions actions =
        game.generate_night_actions();

    assert(
        actions.mafia_kill.has_value()
    );

    assert(
        actions.mafia_kill->target == 4
    );
}

void test_game_run()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(
            new FixedMafia(
                1,
                "Mafia",
                2,
                3
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new FixedVoteCivilian(
                2,
                "Civilian1",
                3
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new FixedVoteCivilian(
                3,
                "Civilian2",
                1
            )
        )
    );

    GameResult result =
        game.run(
            TiePolicy::NoElimination
        );

    assert(
        result ==
        GameResult::MafiaWin
    );

    assert(
        game.result() ==
        GameResult::MafiaWin
    );

    assert(
        game.state()->game_over()
    );

    auto players =
        game.state()->players();

    assert(
        players[0]->is_alive()
    );

    assert(
        players[1]->is_alive()
    );

    assert(
        !players[2]->is_alive()
    );

    assert(
        game.state()->phase() ==
        GamePhase::Night
    );
}

void test_day_decisions_run_in_threads()
{
    Game game(AnnouncementMode::Open);
    std::barrier<> barrier(3);

    auto* player1 =
        new ThreadVoteCivilian(
            1,
            "Player1",
            2,
            &barrier
        );

    auto* player2 =
        new ThreadVoteCivilian(
            2,
            "Player2",
            3,
            &barrier
        );

    auto* player3 =
        new ThreadVoteCivilian(
            3,
            "Player3",
            1,
            &barrier
        );

    game.add_player(
        SharedPtr<Player>(player1)
    );

    game.add_player(
        SharedPtr<Player>(player2)
    );

    game.add_player(
        SharedPtr<Player>(player3)
    );

    const std::thread::id main_thread =
        std::this_thread::get_id();

    auto votes =
        game.generate_day_votes();

    assert(votes.size() == 3);

    assert(player1->calls.load() == 1);
    assert(player2->calls.load() == 1);
    assert(player3->calls.load() == 1);

    assert(player1->thread_id != main_thread);
    assert(player2->thread_id != main_thread);
    assert(player3->thread_id != main_thread);

    assert(player1->thread_id != player2->thread_id);
    assert(player1->thread_id != player3->thread_id);
    assert(player2->thread_id != player3->thread_id);
}

void test_night_decisions_run_in_threads()
{
    Game game(AnnouncementMode::Open);
    std::barrier<> barrier(4);

    auto* mafia =
        new ThreadMafia(
            1,
            "Mafia",
            5,
            &barrier
        );

    auto* doctor =
        new ThreadDoctor(
            2,
            "Doctor",
            5,
            &barrier
        );

    auto* commissioner =
        new ThreadCommissioner(
            3,
            "Commissioner",
            5,
            &barrier
        );

    auto* maniac =
        new ThreadManiac(
            4,
            "Maniac",
            5,
            &barrier
        );

    game.add_player(
        SharedPtr<Player>(mafia)
    );

    game.add_player(
        SharedPtr<Player>(doctor)
    );

    game.add_player(
        SharedPtr<Player>(commissioner)
    );

    game.add_player(
        SharedPtr<Player>(maniac)
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(5, "Civilian")
        )
    );

    const std::thread::id main_thread =
        std::this_thread::get_id();

    NightActions actions =
        game.generate_night_actions();

    assert(mafia->calls.load() == 1);
    assert(doctor->calls.load() == 1);
    assert(commissioner->action_calls.load() == 1);
    assert(commissioner->target_calls.load() == 1);
    assert(maniac->calls.load() == 1);

    assert(mafia->thread_id != main_thread);
    assert(doctor->thread_id != main_thread);
    assert(commissioner->action_thread_id != main_thread);
    assert(maniac->thread_id != main_thread);

    assert(mafia->thread_id != doctor->thread_id);
    assert(mafia->thread_id != commissioner->action_thread_id);
    assert(mafia->thread_id != maniac->thread_id);
    assert(doctor->thread_id != commissioner->action_thread_id);
    assert(doctor->thread_id != maniac->thread_id);
    assert(commissioner->action_thread_id != maniac->thread_id);

    assert(
        commissioner->action_thread_id
        ==
        commissioner->target_thread_id
    );

    assert(actions.mafia_kill.has_value());
    assert(actions.doctor_heal.has_value());
    assert(actions.commissioner_check.has_value());
    assert(!actions.commissioner_shot.has_value());
    assert(actions.maniac_kill.has_value());
}

void test_dead_player_has_no_day_thread_decision()
{
    Game game(AnnouncementMode::Open);
    std::barrier<> barrier(2);

    auto* player1 =
        new ThreadVoteCivilian(
            1,
            "Alive1",
            2,
            &barrier
        );

    auto* player2 =
        new ThreadVoteCivilian(
            2,
            "Alive2",
            1,
            &barrier
        );

    auto* dead_player =
        new ThreadVoteCivilian(
            3,
            "Dead",
            1,
            nullptr
        );

    game.add_player(
        SharedPtr<Player>(player1)
    );

    game.add_player(
        SharedPtr<Player>(player2)
    );

    game.add_player(
        SharedPtr<Player>(dead_player)
    );

    dead_player->kill();

    auto votes =
        game.generate_day_votes();

    assert(votes.size() == 2);

    assert(player1->calls.load() == 1);
    assert(player2->calls.load() == 1);
    assert(dead_player->calls.load() == 0);
}

void test_dead_roles_have_no_night_decisions()
{
    Game game(AnnouncementMode::Open);

    auto* mafia =
        new ThreadMafia(
            1,
            "DeadMafia",
            6,
            nullptr
        );

    auto* doctor =
        new ThreadDoctor(
            2,
            "DeadDoctor",
            6,
            nullptr
        );

    auto* commissioner =
        new ThreadCommissioner(
            3,
            "DeadCommissioner",
            6,
            nullptr
        );

    auto* maniac =
        new ThreadManiac(
            4,
            "DeadManiac",
            6,
            nullptr
        );

    game.add_player(
        SharedPtr<Player>(mafia)
    );

    game.add_player(
        SharedPtr<Player>(doctor)
    );

    game.add_player(
        SharedPtr<Player>(commissioner)
    );

    game.add_player(
        SharedPtr<Player>(maniac)
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(5, "Civilian1")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(6, "Civilian2")
        )
    );

    static_cast<Player*>(mafia)->kill();
    doctor->kill();
    commissioner->kill();
    static_cast<Player*>(maniac)->kill();

    NightActions actions =
        game.generate_night_actions();

    assert(mafia->calls.load() == 0);
    assert(doctor->calls.load() == 0);
    assert(commissioner->action_calls.load() == 0);
    assert(commissioner->target_calls.load() == 0);
    assert(maniac->calls.load() == 0);

    assert(!actions.mafia_kill.has_value());
    assert(!actions.doctor_heal.has_value());
    assert(!actions.commissioner_check.has_value());
    assert(!actions.commissioner_shot.has_value());
    assert(!actions.maniac_kill.has_value());
}

void test_threaded_mafia_collective_decision()
{
    Game game(AnnouncementMode::Open);
    std::barrier<> barrier(3);

    auto* mafia1 =
        new ThreadMafia(
            1,
            "Mafia1",
            4,
            &barrier
        );

    auto* mafia2 =
        new ThreadMafia(
            2,
            "Mafia2",
            5,
            &barrier
        );

    auto* mafia3 =
        new ThreadMafia(
            3,
            "Mafia3",
            4,
            &barrier
        );

    game.add_player(
        SharedPtr<Player>(mafia1)
    );

    game.add_player(
        SharedPtr<Player>(mafia2)
    );

    game.add_player(
        SharedPtr<Player>(mafia3)
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(4, "Civilian1")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(5, "Civilian2")
        )
    );

    const std::thread::id main_thread =
        std::this_thread::get_id();

    NightActions actions =
        game.generate_night_actions();

    assert(mafia1->calls.load() == 1);
    assert(mafia2->calls.load() == 1);
    assert(mafia3->calls.load() == 1);

    assert(mafia1->thread_id != main_thread);
    assert(mafia2->thread_id != main_thread);
    assert(mafia3->thread_id != main_thread);

    assert(mafia1->thread_id != mafia2->thread_id);
    assert(mafia1->thread_id != mafia3->thread_id);
    assert(mafia2->thread_id != mafia3->thread_id);

    assert(actions.mafia_kill.has_value());
    assert(actions.mafia_kill->target == 4);
}

void test_doctor_saves_from_all_night_attacks()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(
            new Mafia(1, "Mafia")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Maniac(2, "Maniac")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Commissioner(3, "Commissioner")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Doctor(4, "Doctor")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(5, "Target")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(6, "Civilian")
        )
    );

    NightActions actions;

    actions.mafia_kill = KillAction{5};
    actions.maniac_kill = KillAction{5};
    actions.commissioner_shot = KillAction{5};
    actions.doctor_heal = HealAction{5};

    NightResult result =
        game.process_night(actions);

    assert(result.killed.empty());
    assert(result.healed.has_value());
    assert(result.healed.value() == 5);

    auto players = game.state()->players();

    assert(players[4]->is_alive());
}

void test_same_target_killed_only_once()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(
            new Mafia(1, "Mafia")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Maniac(2, "Maniac")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Commissioner(3, "Commissioner")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(4, "Civilian")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(5, "Target")
        )
    );

    NightActions actions;

    actions.mafia_kill = KillAction{5};
    actions.maniac_kill = KillAction{5};
    actions.commissioner_shot = KillAction{5};

    NightResult result =
        game.process_night(actions);

    assert(result.killed.size() == 1);
    assert(result.killed[0] == 5);

    auto players = game.state()->players();

    assert(!players[4]->is_alive());
}

void test_doctor_can_save_self()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(
            new Mafia(1, "Mafia")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Doctor(2, "Doctor")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Maniac(3, "Maniac")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(4, "Civilian1")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(5, "Civilian2")
        )
    );

    NightActions actions;

    actions.mafia_kill = KillAction{2};
    actions.doctor_heal = HealAction{2};

    NightResult result =
        game.process_night(actions);

    assert(result.killed.empty());

    auto players = game.state()->players();

    assert(players[1]->is_alive());
}

void test_doctor_saves_mafia_from_commissioner()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(
            new Mafia(1, "Mafia")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Doctor(2, "Doctor")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Commissioner(3, "Commissioner")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Maniac(4, "Maniac")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(5, "Civilian")
        )
    );

    NightActions actions;

    actions.commissioner_shot = KillAction{1};
    actions.doctor_heal = HealAction{1};

    NightResult result =
        game.process_night(actions);

    assert(result.killed.empty());

    auto players = game.state()->players();

    assert(players[0]->is_alive());
}

void test_commissioner_check_results()
{
    Game game(AnnouncementMode::Open);

    game.add_player(
        SharedPtr<Player>(
            new Commissioner(1, "Commissioner")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Mafia(2, "Mafia")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Maniac(3, "Maniac")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Doctor(4, "Doctor")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(5, "Civilian")
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(6, "Civilian2")
        )
    );

    NightActions mafia_check;
    mafia_check.commissioner_check = CheckAction{2};

    NightResult mafia_result =
        game.process_night(mafia_check);

    assert(mafia_result.check_result.has_value());
    assert(mafia_result.check_result->target == 2);
    assert(
        mafia_result.check_result->perceived_team
        == Team::Mafia
    );

    NightActions maniac_check;
    maniac_check.commissioner_check = CheckAction{3};

    NightResult maniac_result =
        game.process_night(maniac_check);

    assert(maniac_result.check_result.has_value());
    assert(maniac_result.check_result->target == 3);
    assert(
        maniac_result.check_result->perceived_team
        == Team::Civilian
    );

    NightActions doctor_check;
    doctor_check.commissioner_check = CheckAction{4};

    NightResult doctor_result =
        game.process_night(doctor_check);

    assert(doctor_result.check_result.has_value());
    assert(doctor_result.check_result->target == 4);
    assert(
        doctor_result.check_result->perceived_team
        == Team::Civilian
    );

    NightActions civilian_check;
    civilian_check.commissioner_check = CheckAction{5};

    NightResult civilian_result =
        game.process_night(civilian_check);

    assert(civilian_result.check_result.has_value());
    assert(civilian_result.check_result->target == 5);
    assert(
        civilian_result.check_result->perceived_team
        == Team::Civilian
    );
}

int main()
{

    test_add_players();

    test_day_voting();
    test_day_voting_tie_no_elimination();
    test_day_voting_tie_random_elimination();
    test_invalid_day_votes();
    test_duplicate_vote();

    test_process_night();
    test_doctor_saves_player();
    test_doctor_saves_from_all_night_attacks();
    test_same_target_killed_only_once();
    test_doctor_can_save_self();
    test_doctor_saves_mafia_from_commissioner();
    test_commissioner_check_results();

    test_civilians_win();
    test_mafia_win_equal_numbers();
    test_mafia_win_majority();
    test_maniac_win_against_civilian();
    test_maniac_win_alone();
    test_mafia_maniac_equal_game_continues();

    test_generate_day_votes();
    test_choose_methods();
    test_choose_methods_with_no_targets();

    test_dead_roles_do_nothing();
    test_mafia_generates_one_kill();
    test_mafia_collective_majority();
    test_mafia_collective_tie();
    test_dead_mafia_does_not_propose_target();

    test_doctor_generates_valid_heal();
    test_commissioner_generates_one_action();
    test_maniac_generates_valid_kill();

    test_day_decisions_run_in_threads();
    test_night_decisions_run_in_threads();
    test_dead_player_has_no_day_thread_decision();
    test_dead_roles_have_no_night_decisions();
    test_threaded_mafia_collective_decision();

    test_game_run();

    std::cout
        << "All Game tests passed!\n";

    return 0;
}
