#include "../include/game/game.hpp"
#include "../include/game/roles.hpp"

#include <algorithm>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace {

struct NightDecision
{
    std::optional<PlayerId> mafia_proposal;
    std::optional<HealAction> doctor_heal;
    std::optional<CheckAction> commissioner_check;
    std::optional<KillAction> commissioner_shot;
    std::optional<KillAction> maniac_kill;
};

const char* role_name(
    Role role
)
{
    switch (role) {
        case Role::Civilian:
            return "Civilian";

        case Role::Mafia:
            return "Mafia";

        case Role::Commissioner:
            return "Commissioner";

        case Role::Doctor:
            return "Doctor";

        case Role::Maniac:
            return "Maniac";
    }

    return "Unknown";
}

const char* public_status(
    Role role
)
{
    if (
        role == Role::Mafia
    )
    {
        return "Mafia";
    }

    return "Civilian";
}

}

Game::Game(
    AnnouncementMode mode,
    GameMode game_mode,
    LogMode log_mode
)
    : state_(new GameState),
      host_(mode),
      game_mode_(game_mode),
      log_mode_(log_mode),
      result_(GameResult::InProgress)
{
}

SharedPtr<GameState> Game::state() const
{
    return state_;
}

GameMode Game::game_mode() const noexcept
{
    return game_mode_;
}

LogMode Game::log_mode() const noexcept
{
    return log_mode_;
}

GameResult Game::result() const noexcept
{
    return result_;
}

void Game::add_player(
    const SharedPtr<Player>& player
)
{
    state_->add_player(player);
}

void Game::create_players(
    std::size_t player_count
)
{
    constexpr std::size_t MAFIA_K = 3;

    std::size_t mafia_count =
        std::max<std::size_t>(
            1,
            player_count / MAFIA_K
        );

    std::vector<Role> roles;

    for (
        std::size_t i = 0;
        i < mafia_count;
        ++i
    )
    {
        roles.push_back(Role::Mafia);
    }

    roles.push_back(Role::Commissioner);
    roles.push_back(Role::Doctor);
    roles.push_back(Role::Maniac);

    while (roles.size() < player_count) {
        roles.push_back(Role::Civilian);
    }

    std::random_device rd;

    std::mt19937 generator(
        rd()
    );

    std::shuffle(
        roles.begin(),
        roles.end(),
        generator
    );

    for (
        std::size_t i = 0;
        i < player_count;
        ++i
    )
    {
        PlayerId id =
            i + 1;

        std::string name =
            "Player"
            + std::to_string(id);

        SharedPtr<Player> player;

        switch (roles[i]) {
            case Role::Civilian:
                player.reset(
                    new Civilian(
                        id,
                        name
                    )
                );
                break;

            case Role::Mafia:
                player.reset(
                    new Mafia(
                        id,
                        name
                    )
                );
                break;

            case Role::Commissioner:
                player.reset(
                    new Commissioner(
                        id,
                        name
                    )
                );
                break;

            case Role::Doctor:
                player.reset(
                    new Doctor(
                        id,
                        name
                    )
                );
                break;

            case Role::Maniac:
                player.reset(
                    new Maniac(
                        id,
                        name
                    )
                );
                break;
        }

        if (
            game_mode_ == GameMode::Interactive
            && id == 1
        )
        {
            player->set_human(true);
        }

        add_player(player);
    }
}

std::vector<DayVote>
Game::generate_day_votes() const
{
    auto players =
        state_->players();

    std::vector<SharedPtr<Player>>
        alive_players;

    std::vector<PlayerId>
        alive_ids;

    for (
        const auto& player :
        players
    )
    {
        if (player->is_alive()) {
            alive_players.push_back(
                player
            );

            alive_ids.push_back(
                player->id()
            );
        }
    }

    std::vector<
        std::optional<DayVote>
    > results(
        alive_players.size()
    );

    std::vector<std::thread>
        threads;

    threads.reserve(
        alive_players.size()
    );

    for (
        std::size_t i = 0;
        i < alive_players.size();
        ++i
    )
    {
        SharedPtr<Player> player =
            alive_players[i];

        threads.emplace_back(
            [
                player,
                &alive_ids,
                &results,
                i
            ]()
            {
                std::vector<PlayerId>
                    possible_targets;

                possible_targets.reserve(
                    alive_ids.size()
                );

                for (
                    PlayerId target :
                    alive_ids
                )
                {
                    if (
                        target
                        != player->id()
                    )
                    {
                        possible_targets
                            .push_back(
                                target
                            );
                    }
                }

                std::optional<PlayerId>
                    target =
                        player
                            ->choose_vote_target(
                                possible_targets
                            );

                if (target.has_value()) {
                    results[i] =
                        DayVote{
                            player->id(),
                            target.value()
                        };
                }
            }
        );
    }

    for (auto& thread : threads) {
        thread.join();
    }

    std::vector<DayVote> votes;

    votes.reserve(
        alive_players.size()
    );

    for (
        const auto& result :
        results
    )
    {
        if (result.has_value()) {
            votes.push_back(
                result.value()
            );
        }
    }

    if (
        log_mode_
        == LogMode::Full
    )
    {
        std::cout
            << "Day votes:\n";

        for (
            const DayVote& vote :
            votes
        )
        {
            SharedPtr<Player> voter =
                find_player(
                    vote.voter
                );

            SharedPtr<Player> target =
                find_player(
                    vote.target
                );

            if (
                voter.get() != nullptr
                && target.get() != nullptr
            )
            {
                std::cout
                    << voter->name()
                    << " voted against "
                    << target->name()
                    << "\n";
            }
        }

        std::cout << "\n";
    }

    return votes;
}

SharedPtr<Player>
Game::find_player(
    PlayerId id
) const
{
    auto players =
        state_->players();

    for (
        const auto& player :
        players
    )
    {
        if (
            player->id() == id
        )
        {
            return player;
        }
    }

    return SharedPtr<Player>();
}

std::optional<PlayerId>
Game::resolve_mafia_target(
    const std::vector<PlayerId>& proposals
) const
{
    if (proposals.empty()) {
        return std::nullopt;
    }

    std::map<
        PlayerId,
        std::size_t
    > vote_count;

    for (
        PlayerId target :
        proposals
    )
    {
        ++vote_count[target];
    }

    std::size_t max_votes = 0;

    for (
        const auto& entry :
        vote_count
    )
    {
        if (
            entry.second
            > max_votes
        )
        {
            max_votes =
                entry.second;
        }
    }

    std::vector<PlayerId>
        leaders;

    for (
        const auto& entry :
        vote_count
    )
    {
        if (
            entry.second
            == max_votes
        )
        {
            leaders.push_back(
                entry.first
            );
        }
    }

    if (
        leaders.size() == 1
    )
    {
        return leaders[0];
    }

    thread_local std::mt19937
        generator(
            std::random_device{}()
        );

    std::uniform_int_distribution<
        std::size_t
    > distribution(
        0,
        leaders.size() - 1
    );

    return leaders[
        distribution(generator)
    ];
}

GameResult Game::check_winner()
{
    std::size_t mafia_count =
        0;

    std::size_t civilian_count =
        0;

    std::size_t maniac_count =
        0;

    auto players =
        state_->players();

    for (
        const auto& player :
        players
    )
    {
        if (
            !player->is_alive()
        )
        {
            continue;
        }

        if (
            player->role()
            == Role::Maniac
        )
        {
            ++maniac_count;
        }
        else if (
            player->team()
            == Team::Mafia
        )
        {
            ++mafia_count;
        }
        else if (
            player->team()
            == Team::Civilian
        )
        {
            ++civilian_count;
        }
    }

    if (
        mafia_count == 0
        && maniac_count == 0
    )
    {
        result_ =
            GameResult::CiviliansWin;

        state_->finish_game();

        return result_;
    }

    if (
        maniac_count == 1
        && mafia_count == 0
        && civilian_count <= 1
    )
    {
        result_ =
            GameResult::ManiacWin;

        state_->finish_game();

        return result_;
    }

    std::size_t non_mafia_count =
        civilian_count
        + maniac_count;

    if (
        mafia_count
        > non_mafia_count
    )
    {
        result_ =
            GameResult::MafiaWin;

        state_->finish_game();

        return result_;
    }

    if (
        mafia_count
            == non_mafia_count
        && maniac_count == 0
    )
    {
        result_ =
            GameResult::MafiaWin;

        state_->finish_game();

        return result_;
    }

    result_ =
        GameResult::InProgress;

    return result_;
}

DayVoteResult Game::process_day(
    const std::vector<DayVote>& votes,
    TiePolicy tie_policy
)
{
    state_->set_phase(
        GamePhase::Day
    );

    DayVoteResult vote_result =
        host_.process_day_votes(
            state_,
            votes,
            tie_policy
        );

    if (
        vote_result
            .eliminated
            .has_value()
    )
    {
        SharedPtr<Player> player =
            find_player(
                vote_result
                    .eliminated
                    .value()
            );

        if (
            player.get() != nullptr
            && player->is_alive()
        )
        {
            player->kill();
        }
    }

    check_winner();

    if (
        !state_->game_over()
    )
    {
        state_->set_phase(
            GamePhase::Night
        );
    }

    return vote_result;
}

NightActions
Game::generate_night_actions()
{
    auto players =
        state_->players();

    std::vector<SharedPtr<Player>>
        alive_players;

    std::vector<PlayerId>
        alive_ids;

    for (
        const auto& player :
        players
    )
    {
        if (player->is_alive()) {
            alive_players.push_back(
                player
            );

            alive_ids.push_back(
                player->id()
            );
        }
    }

    std::vector<NightDecision>
        results(
            alive_players.size()
        );

    std::vector<std::thread>
        threads;

    threads.reserve(
        alive_players.size()
    );

    for (
        std::size_t i = 0;
        i < alive_players.size();
        ++i
    )
    {
        SharedPtr<Player> player =
            alive_players[i];

        threads.emplace_back(
            [
                player,
                &alive_players,
                &alive_ids,
                &results,
                i
            ]()
            {
                NightDecision& decision =
                    results[i];

                if (
                    player->role()
                    == Role::Civilian
                )
                {
                    return;
                }

                if (
                    player->role()
                    == Role::Mafia
                )
                {
                    Mafia* mafia =
                        dynamic_cast<Mafia*>(
                            player.get()
                        );

                    if (
                        mafia == nullptr
                    )
                    {
                        return;
                    }

                    std::vector<PlayerId>
                        possible_targets;

                    for (
                        const auto& target :
                        alive_players
                    )
                    {
                        if (
                            target->team()
                            != Team::Mafia
                        )
                        {
                            possible_targets
                                .push_back(
                                    target->id()
                                );
                        }
                    }

                    std::optional<PlayerId>
                        target =
                            mafia
                                ->choose_kill_target(
                                    possible_targets
                                );

                    if (
                        target.has_value()
                    )
                    {
                        decision
                            .mafia_proposal =
                                target.value();
                    }

                    return;
                }

                if (
                    player->role()
                    == Role::Doctor
                )
                {
                    Doctor* doctor =
                        dynamic_cast<Doctor*>(
                            player.get()
                        );

                    if (
                        doctor == nullptr
                    )
                    {
                        return;
                    }

                    std::optional<PlayerId>
                        target =
                            doctor
                                ->choose_heal_target(
                                    alive_ids
                                );

                    if (
                        target.has_value()
                    )
                    {
                        decision
                            .doctor_heal =
                                doctor->heal(
                                    target.value()
                                );
                    }

                    return;
                }

                if (
                    player->role()
                    == Role::Commissioner
                )
                {
                    Commissioner*
                        commissioner =
                            dynamic_cast<
                                Commissioner*
                            >(
                                player.get()
                            );

                    if (
                        commissioner
                        == nullptr
                    )
                    {
                        return;
                    }

                    std::vector<PlayerId>
                        possible_targets;

                    for (
                        PlayerId target :
                        alive_ids
                    )
                    {
                        if (
                            target
                            != commissioner->id()
                        )
                        {
                            possible_targets
                                .push_back(
                                    target
                                );
                        }
                    }

                    CommissionerAction action =
                        commissioner
                            ->choose_action();

                    std::optional<PlayerId>
                        target =
                            commissioner
                                ->choose_target(
                                    possible_targets
                                );

                    if (
                        !target.has_value()
                    )
                    {
                        return;
                    }

                    if (
                        action
                        == CommissionerAction::Check
                    )
                    {
                        decision
                            .commissioner_check =
                                commissioner
                                    ->check(
                                        target.value()
                                    );
                    }
                    else {
                        decision
                            .commissioner_shot =
                                commissioner
                                    ->shoot(
                                        target.value()
                                    );
                    }

                    return;
                }

                if (
                    player->role()
                    == Role::Maniac
                )
                {
                    Maniac* maniac =
                        dynamic_cast<Maniac*>(
                            player.get()
                        );

                    if (
                        maniac == nullptr
                    )
                    {
                        return;
                    }

                    std::vector<PlayerId>
                        possible_targets;

                    for (
                        PlayerId target :
                        alive_ids
                    )
                    {
                        if (
                            target
                            != maniac->id()
                        )
                        {
                            possible_targets
                                .push_back(
                                    target
                                );
                        }
                    }

                    std::optional<PlayerId>
                        target =
                            maniac
                                ->choose_kill_target(
                                    possible_targets
                                );

                    if (
                        target.has_value()
                    )
                    {
                        decision
                            .maniac_kill =
                                maniac->kill(
                                    target.value()
                                );
                    }

                    return;
                }
            }
        );
    }

    for (auto& thread : threads) {
        thread.join();
    }

    NightActions actions;

    std::vector<PlayerId>
        mafia_proposals;

    for (
        const NightDecision& decision :
        results
    )
    {
        if (
            decision
                .mafia_proposal
                .has_value()
        )
        {
            mafia_proposals
                .push_back(
                    decision
                        .mafia_proposal
                        .value()
                );
        }
    }

    std::optional<PlayerId>
        mafia_target =
            resolve_mafia_target(
                mafia_proposals
            );

    if (
        mafia_target.has_value()
    )
    {
        actions.mafia_kill =
            KillAction{
                mafia_target.value()
            };
    }

    for (
        const NightDecision& decision :
        results
    )
    {
        if (
            decision
                .doctor_heal
                .has_value()
        )
        {
            actions.doctor_heal =
                decision.doctor_heal;
        }

        if (
            decision
                .commissioner_check
                .has_value()
        )
        {
            actions.commissioner_check =
                decision
                    .commissioner_check;
        }

        if (
            decision
                .commissioner_shot
                .has_value()
        )
        {
            actions.commissioner_shot =
                decision
                    .commissioner_shot;
        }

        if (
            decision
                .maniac_kill
                .has_value()
        )
        {
            actions.maniac_kill =
                decision.maniac_kill;
        }
    }

    if (
        log_mode_ == LogMode::Full
        && host_.open_announcements()
    )
    {
        std::cout
            << "Night decisions:\n";

        for (
            std::size_t i = 0;
            i < results.size();
            ++i
        )
        {
            const NightDecision& decision =
                results[i];

            if (
                !decision
                    .mafia_proposal
                    .has_value()
            )
            {
                continue;
            }

            SharedPtr<Player> target =
                find_player(
                    decision
                        .mafia_proposal
                        .value()
                );

            if (
                target.get() != nullptr
            )
            {
                std::cout
                    << "Mafia "
                    << alive_players[i]->name()
                    << " proposed "
                    << target->name()
                    << "\n";
            }
        }

        if (
            mafia_target.has_value()
        )
        {
            SharedPtr<Player> target =
                find_player(
                    mafia_target.value()
                );

            if (
                target.get() != nullptr
            )
            {
                std::cout
                    << "Mafia agreed on "
                    << target->name()
                    << "\n";
            }
        }

        for (
            std::size_t i = 0;
            i < results.size();
            ++i
        )
        {
            const NightDecision& decision =
                results[i];

            const SharedPtr<Player>& actor =
                alive_players[i];

            if (
                decision
                    .doctor_heal
                    .has_value()
            )
            {
                SharedPtr<Player> target =
                    find_player(
                        decision
                            .doctor_heal
                            ->target
                    );

                if (
                    target.get() != nullptr
                )
                {
                    std::cout
                        << "Doctor "
                        << actor->name()
                        << " heals "
                        << target->name()
                        << "\n";
                }
            }

            if (
                decision
                    .commissioner_check
                    .has_value()
            )
            {
                SharedPtr<Player> target =
                    find_player(
                        decision
                            .commissioner_check
                            ->target
                    );

                if (
                    target.get() != nullptr
                )
                {
                    std::cout
                        << "Commissioner "
                        << actor->name()
                        << " checks "
                        << target->name()
                        << "\n";
                }
            }

            if (
                decision
                    .commissioner_shot
                    .has_value()
            )
            {
                SharedPtr<Player> target =
                    find_player(
                        decision
                            .commissioner_shot
                            ->target
                    );

                if (
                    target.get() != nullptr
                )
                {
                    std::cout
                        << "Commissioner "
                        << actor->name()
                        << " shoots "
                        << target->name()
                        << "\n";
                }
            }

            if (
                decision
                    .maniac_kill
                    .has_value()
            )
            {
                SharedPtr<Player> target =
                    find_player(
                        decision
                            .maniac_kill
                            ->target
                    );

                if (
                    target.get() != nullptr
                )
                {
                    std::cout
                        << "Maniac "
                        << actor->name()
                        << " targets "
                        << target->name()
                        << "\n";
                }
            }
        }

        std::cout << "\n";
    }

    return actions;
}

NightResult Game::process_night(
    const NightActions& actions
)
{
    state_->set_phase(
        GamePhase::Night
    );

    NightResult result =
        host_.process_night(
            state_,
            actions
        );

    check_winner();

    if (
        !state_->game_over()
    )
    {
        state_->next_round();

        state_->set_phase(
            GamePhase::Day
        );
    }

    return result;
}

GameResult Game::run(
    TiePolicy tie_policy
)
{
    check_winner();

    SharedPtr<Player> human_player;

    for (
        const auto& player :
        state_->players()
    )
    {
        if (
            player->is_human()
        )
        {
            human_player = player;
            break;
        }
    }

    if (
        human_player.get()
        != nullptr
    )
    {
        std::cout
            << "\n========= PRIVATE INFORMATION =========\n";

        std::cout
            << "You are "
            << human_player->name()
            << ".\n";

        std::cout
            << "Your role: "
            << role_name(
                human_player->role()
            )
            << ".\n";

        if (
            human_player->role()
            == Role::Mafia
        )
        {
            std::cout
                << "Other Mafia members:";

            bool has_other_mafia =
                false;

            for (
                const auto& player :
                state_->players()
            )
            {
                if (
                    player->id()
                        != human_player->id()
                    && player->role()
                        == Role::Mafia
                )
                {
                    std::cout
                        << " "
                        << player->name();

                    has_other_mafia =
                        true;
                }
            }

            if (
                !has_other_mafia
            )
            {
                std::cout
                    << " none";
            }

            std::cout << "\n";
        }

        std::cout
            << "=======================================\n\n";
    }

    while (
        !state_->game_over()
    )
    {
        std::cout
            << "\n========== DAY "
            << state_->round()
            << " ==========\n";

        std::cout
            << "           VOTING\n\n";

        std::vector<DayVote> votes =
            generate_day_votes();

        DayVoteResult day_result =
            process_day(
                votes,
                tie_policy
            );

        if (
            day_result
                .eliminated
                .has_value()
        )
        {
            PlayerId id =
                day_result
                    .eliminated
                    .value();

            SharedPtr<Player> eliminated =
                find_player(id);

            if (
                eliminated.get()
                != nullptr
            )
            {
                std::cout
                    << "Player "
                    << id
                    << " was eliminated.\n";

                if (
                    host_.open_announcements()
                )
                {
                    std::cout
                        << "Role: "
                        << role_name(
                            eliminated->role()
                        )
                        << "\n";
                }
                else {
                    std::cout
                        << "Status: "
                        << public_status(
                            eliminated->role()
                        )
                        << "\n";
                }
            }
        }
        else {
            std::cout
                << "Nobody was eliminated.\n";
        }

        if (
            state_->game_over()
        )
        {
            break;
        }

        std::cout
            << "\n========= NIGHT "
            << state_->round()
            << " =========\n\n";

        NightActions actions =
            generate_night_actions();

        if (
            host_.open_announcements()
            && log_mode_ == LogMode::Short
        )
        {
            if (
                actions.mafia_kill
                    .has_value()
            )
            {
                SharedPtr<Player> target =
                    find_player(
                        actions
                            .mafia_kill
                            ->target
                    );

                if (
                    target.get()
                    != nullptr
                )
                {
                    std::cout
                        << "Mafia targeted "
                        << target->name()
                        << ".\n";
                }
            }

            if (
                actions.doctor_heal
                    .has_value()
            )
            {
                SharedPtr<Player> target =
                    find_player(
                        actions
                            .doctor_heal
                            ->target
                    );

                if (
                    target.get()
                    != nullptr
                )
                {
                    std::cout
                        << "Doctor protected "
                        << target->name()
                        << ".\n";
                }
            }

            if (
                actions
                    .commissioner_check
                    .has_value()
            )
            {
                SharedPtr<Player> target =
                    find_player(
                        actions
                            .commissioner_check
                            ->target
                    );

                if (
                    target.get()
                    != nullptr
                )
                {
                    std::cout
                        << "Commissioner checked "
                        << target->name()
                        << ".\n";
                }
            }

            if (
                actions
                    .commissioner_shot
                    .has_value()
            )
            {
                SharedPtr<Player> target =
                    find_player(
                        actions
                            .commissioner_shot
                            ->target
                    );

                if (
                    target.get()
                    != nullptr
                )
                {
                    std::cout
                        << "Commissioner shot "
                        << target->name()
                        << ".\n";
                }
            }

            if (
                actions.maniac_kill
                    .has_value()
            )
            {
                SharedPtr<Player> target =
                    find_player(
                        actions
                            .maniac_kill
                            ->target
                    );

                if (
                    target.get()
                    != nullptr
                )
                {
                    std::cout
                        << "Maniac targeted "
                        << target->name()
                        << ".\n";
                }
            }

            std::cout << "\n";
        }

        NightResult night_result =
            process_night(
                actions
            );

        if (
            human_player.get()
                != nullptr
            && human_player->role()
                == Role::Commissioner
            && actions
                .commissioner_check
                .has_value()
            && night_result
                .check_result
                .has_value()
        )
        {
            const CheckResult& check =
                night_result
                    .check_result
                    .value();

            SharedPtr<Player> checked_player =
                find_player(
                    check.target
                );

            if (
                checked_player.get()
                != nullptr
            )
            {
                std::cout
                    << "\n========== PRIVATE CHECK RESULT ==========\n";

                std::cout
                    << checked_player->name()
                    << " is ";

                if (
                    check.perceived_team
                    == Team::Mafia
                )
                {
                    std::cout
                        << "Mafia";
                }
                else {
                    std::cout
                        << "Civilian";
                }

                std::cout
                    << ".\n";

                std::cout
                    << "==========================================\n\n";
            }
        }

        if (
            night_result
                .killed
                .empty()
        )
        {
            std::cout
                << "Nobody was killed.\n";
        }
        else {
            for (
                PlayerId id :
                night_result.killed
            )
            {
                SharedPtr<Player> killed =
                    find_player(id);

                if (
                    killed.get()
                    == nullptr
                )
                {
                    continue;
                }

                std::cout
                    << "Player "
                    << id
                    << " was killed.\n";

                if (
                    host_.open_announcements()
                )
                {
                    std::cout
                        << "Role: "
                        << role_name(
                            killed->role()
                        )
                        << "\n";
                }
                else {
                    std::cout
                        << "Status: "
                        << public_status(
                            killed->role()
                        )
                        << "\n";
                }
            }
        }
    }

    return result_;
}
