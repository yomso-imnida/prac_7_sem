#include <cassert>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "../include/game/game.hpp"
#include "../include/game/roles.hpp"


// ==================================================
// Вспомогательные детерминированные игроки
// ==================================================

class FixedCivilian : public Civilian {
private:
    PlayerId vote_target_;

public:
    FixedCivilian(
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


class FixedDoctor : public Doctor {
private:
    PlayerId vote_target_;
    PlayerId heal_target_;

public:
    FixedDoctor(
        PlayerId id,
        std::string name,
        PlayerId vote_target,
        PlayerId heal_target
    )
        : Doctor(id, std::move(name)),
          vote_target_(vote_target),
          heal_target_(heal_target)
    {
    }

    std::optional<PlayerId> choose_vote_target(
        const std::vector<PlayerId>&
    ) const override
    {
        return vote_target_;
    }

    std::optional<PlayerId> choose_heal_target(
        const std::vector<PlayerId>&
    ) const override
    {
        return heal_target_;
    }
};


class FixedManiac : public Maniac {
private:
    PlayerId vote_target_;
    PlayerId kill_target_;

public:
    FixedManiac(
        PlayerId id,
        std::string name,
        PlayerId vote_target,
        PlayerId kill_target
    )
        : Maniac(id, std::move(name)),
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


class FixedCommissioner : public Commissioner {
private:
    PlayerId vote_target_;
    CommissionerAction action_;
    PlayerId night_target_;

public:
    FixedCommissioner(
        PlayerId id,
        std::string name,
        PlayerId vote_target,
        CommissionerAction action,
        PlayerId night_target
    )
        : Commissioner(id, std::move(name)),
          vote_target_(vote_target),
          action_(action),
          night_target_(night_target)
    {
    }

    std::optional<PlayerId> choose_vote_target(
        const std::vector<PlayerId>&
    ) const override
    {
        return vote_target_;
    }

    CommissionerAction choose_action() const override
    {
        return action_;
    }

    std::optional<PlayerId> choose_target(
        const std::vector<PlayerId>&
    ) const override
    {
        return night_target_;
    }
};


// ==================================================
// Вспомогательные функции
// ==================================================

void assert_contains(
    const std::string& text,
    const std::string& fragment
)
{
    assert(
        text.find(fragment)
        != std::string::npos
    );
}


void assert_not_contains(
    const std::string& text,
    const std::string& fragment
)
{
    assert(
        text.find(fragment)
        == std::string::npos
    );
}


std::size_t count_occurrences(
    const std::string& text,
    const std::string& fragment
)
{
    std::size_t count = 0;
    std::size_t position = 0;

    while (true) {
        position =
            text.find(
                fragment,
                position
            );

        if (
            position
            == std::string::npos
        )
        {
            break;
        }

        ++count;
        position += fragment.size();
    }

    return count;
}


std::string run_and_capture(
    Game& game
)
{
    std::ostringstream captured;

    std::streambuf* old_buffer =
        std::cout.rdbuf(
            captured.rdbuf()
        );

    game.run(
        TiePolicy::NoElimination
    );

    std::cout.rdbuf(
        old_buffer
    );

    return captured.str();
}


// --------------------------------------------------
// Общий сценарий для проверки режимов.
//
// День:
// Player1 -> Player2
// Player2 -> Player3
// Player3 -> Player4
// Player4 -> Player5
// Player5 -> Player1
//
// Получается ничья 1:1:1:1:1,
// поэтому никто не выбывает.
//
// Ночь:
// Mafia        -> Player5
// Doctor       -> Player2
// Maniac       -> Player4
// Commissioner -> shoot Player3
//
// После ночи остаются Player1 (Mafia)
// и Player2 (Doctor), поэтому Mafia выигрывает.
// --------------------------------------------------

void add_mode_test_players(
    Game& game
)
{
    auto* mafia =
        new FixedMafia(
            1,
            "Player1",
            2,
            5
        );

    // Сценарий считается интерактивным:
    // Player1 — реальный пользователь.
    //
    // При этом FixedMafia переопределяет выборы,
    // поэтому тест не блокируется на std::cin.
    mafia->set_human(true);

    game.add_player(
        SharedPtr<Player>(mafia)
    );

    game.add_player(
        SharedPtr<Player>(
            new FixedDoctor(
                2,
                "Player2",
                3,
                2
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new FixedManiac(
                3,
                "Player3",
                4,
                4
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new FixedCommissioner(
                4,
                "Player4",
                5,
                CommissionerAction::Shoot,
                3
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new FixedCivilian(
                5,
                "Player5",
                1
            )
        )
    );
}


// ==================================================
// Open + Short
// ==================================================

void test_open_short()
{
    Game game(
        AnnouncementMode::Open,
        GameMode::Interactive,
        LogMode::Short
    );

    add_mode_test_players(game);

    std::string output =
        run_and_capture(game);


    // Short не содержит полного лога.
    assert_not_contains(
        output,
        "Day votes:"
    );

    assert_not_contains(
        output,
        "Night decisions:"
    );


    // Open обязан раскрыть обстоятельства ночи.
    assert_contains(
        output,
        "Mafia targeted Player5."
    );

    assert_contains(
        output,
        "Doctor protected Player2."
    );

    assert_contains(
        output,
        "Commissioner shot Player3."
    );

    assert_contains(
        output,
        "Maniac targeted Player4."
    );


    // В Open у погибших раскрывается полная роль.
    assert_contains(
        output,
        "Role: Maniac"
    );

    assert_contains(
        output,
        "Role: Commissioner"
    );

    assert_contains(
        output,
        "Role: Civilian"
    );
}


// ==================================================
// Open + Full
// ==================================================

void test_open_full()
{
    Game game(
        AnnouncementMode::Open,
        GameMode::Interactive,
        LogMode::Full
    );

    add_mode_test_players(game);

    std::string output =
        run_and_capture(game);


    // Полный дневной лог.
    assert_contains(
        output,
        "Day votes:"
    );

    assert_contains(
        output,
        "Player1 voted against Player2"
    );

    assert_contains(
        output,
        "Player2 voted against Player3"
    );


    // Полный ночной лог.
    assert_contains(
        output,
        "Night decisions:"
    );

    assert_contains(
        output,
        "Mafia Player1 proposed Player5"
    );

    assert_contains(
        output,
        "Mafia agreed on Player5"
    );

    assert_contains(
        output,
        "Doctor Player2 heals Player2"
    );

    assert_contains(
        output,
        "Commissioner Player4 shoots Player3"
    );

    assert_contains(
        output,
        "Maniac Player3 targets Player4"
    );


    // Роли погибших в Open раскрываются полностью.
    assert_contains(
        output,
        "Role: Maniac"
    );

    assert_contains(
        output,
        "Role: Commissioner"
    );

    assert_contains(
        output,
        "Role: Civilian"
    );
}


// ==================================================
// Closed + Short
// ==================================================

void test_closed_short()
{
    Game game(
        AnnouncementMode::Closed,
        GameMode::Interactive,
        LogMode::Short
    );

    add_mode_test_players(game);

    std::string output =
        run_and_capture(game);


    // Short не содержит полного лога.
    assert_not_contains(
        output,
        "Day votes:"
    );

    assert_not_contains(
        output,
        "Night decisions:"
    );


    // Closed не раскрывает обстоятельства ночи.
    assert_not_contains(
        output,
        "Mafia targeted"
    );

    assert_not_contains(
        output,
        "Doctor protected"
    );

    assert_not_contains(
        output,
        "Commissioner shot"
    );

    assert_not_contains(
        output,
        "Maniac targeted"
    );


    // Полные роли погибших тоже скрыты.
    assert_not_contains(
        output,
        "Role: Maniac"
    );

    assert_not_contains(
        output,
        "Role: Commissioner"
    );


    // Публично остаётся только статус.
    assert_contains(
        output,
        "Status: Civilian"
    );
}


// ==================================================
// Closed + Full
// ==================================================

void test_closed_full()
{
    Game game(
        AnnouncementMode::Closed,
        GameMode::Interactive,
        LogMode::Full
    );

    add_mode_test_players(game);

    std::string output =
        run_and_capture(game);


    // Full по-прежнему показывает несекретный дневной лог.
    assert_contains(
        output,
        "Day votes:"
    );

    assert_contains(
        output,
        "Player1 voted against Player2"
    );


    // Но Closed имеет приоритет над Full.
    assert_not_contains(
        output,
        "Night decisions:"
    );

    assert_not_contains(
        output,
        "Mafia Player1 proposed"
    );

    assert_not_contains(
        output,
        "Mafia agreed on"
    );

    assert_not_contains(
        output,
        "Doctor Player2 heals"
    );

    assert_not_contains(
        output,
        "Commissioner Player4 shoots"
    );

    assert_not_contains(
        output,
        "Maniac Player3 targets"
    );


    // И обычные Open-объявления тоже отсутствуют.
    assert_not_contains(
        output,
        "Mafia targeted"
    );

    assert_not_contains(
        output,
        "Doctor protected"
    );

    assert_not_contains(
        output,
        "Commissioner shot"
    );

    assert_not_contains(
        output,
        "Maniac targeted"
    );


    assert_contains(
        output,
        "Status: Civilian"
    );
}


// ==================================================
// Full не должен обходить Closed
// ==================================================

void test_closed_full_does_not_reveal_secret_night_information()
{
    Game game(
        AnnouncementMode::Closed,
        GameMode::Interactive,
        LogMode::Full
    );

    add_mode_test_players(game);

    std::string output =
        run_and_capture(game);


    // Ни предложения Mafia, ни итоговая цель,
    // ни действия специальных ролей не должны
    // попадать в Closed даже при Full.
    assert_not_contains(
        output,
        "Night decisions:"
    );

    assert_not_contains(
        output,
        "proposed"
    );

    assert_not_contains(
        output,
        "Mafia agreed on"
    );

    assert_not_contains(
        output,
        " heals "
    );

    assert_not_contains(
        output,
        " checks "
    );

    assert_not_contains(
        output,
        " shoots "
    );

    assert_not_contains(
        output,
        " targets "
    );
}


// ==================================================
// Maniac в Closed публично выглядит как Civilian
// ==================================================

void test_closed_maniac_is_publicly_civilian()
{
    Game game(
        AnnouncementMode::Closed,
        GameMode::Interactive,
        LogMode::Short
    );

    add_mode_test_players(game);

    std::string output =
        run_and_capture(game);


    // В нашем сценарии Player3 — Maniac
    // и погибает ночью от Commissioner.
    assert_contains(
        output,
        "Player 3 was killed."
    );

    assert_contains(
        output,
        "Player 3 was killed.\nStatus: Civilian"
    );

    assert_not_contains(
        output,
        "Role: Maniac"
    );

    assert_not_contains(
        output,
        "Status: Neutral"
    );
}


// ==================================================
// Реальному пользователю показывается его роль
// ==================================================

void test_human_player_sees_own_role()
{
    Game game(
        AnnouncementMode::Closed,
        GameMode::Interactive,
        LogMode::Short
    );

    auto* doctor =
        new Doctor(
            1,
            "Player1"
        );

    doctor->set_human(true);

    game.add_player(
        SharedPtr<Player>(doctor)
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(
                2,
                "Player2"
            )
        )
    );


    // Mafia и Maniac отсутствуют,
    // поэтому игра завершится при начальной
    // проверке победителя и не потребует ввода.
    std::string output =
        run_and_capture(game);


    assert_contains(
        output,
        "========= PRIVATE INFORMATION ========="
    );

    assert_contains(
        output,
        "You are Player1."
    );

    assert_contains(
        output,
        "Your role: Doctor."
    );
}


// ==================================================
// Human Mafia видит остальных членов Mafia
// ==================================================

void test_human_mafia_sees_other_mafia_members()
{
    Game game(
        AnnouncementMode::Closed,
        GameMode::Interactive,
        LogMode::Short
    );

    auto* human_mafia =
        new Mafia(
            1,
            "Player1"
        );

    human_mafia->set_human(true);

    game.add_player(
        SharedPtr<Player>(
            human_mafia
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Mafia(
                2,
                "Player2"
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new Civilian(
                3,
                "Player3"
            )
        )
    );


    // 2 Mafia против 1 Civilian:
    // игра уже завершена в пользу Mafia,
    // поэтому никакого интерактивного ввода не будет.
    std::string output =
        run_and_capture(game);


    assert_contains(
        output,
        "Your role: Mafia."
    );

    assert_contains(
        output,
        "Other Mafia members: Player2"
    );

    assert_not_contains(
        output,
        "Other Mafia members: Player3"
    );
}


// --------------------------------------------------
// Сценарий для проверки приватного Check.
//
// День:
// Player1 (Commissioner) -> Player2
// Player2 (Mafia)        -> Player3
// Player3 (Civilian)     -> Player1
//
// Ничья.
//
// Ночь:
// Commissioner проверяет Player2.
// Mafia убивает Player3.
//
// После ночи остаются Mafia + Commissioner,
// поэтому Mafia выигрывает.
// --------------------------------------------------

void add_commissioner_check_scenario(
    Game& game
)
{
    auto* commissioner =
        new FixedCommissioner(
            1,
            "Player1",
            2,
            CommissionerAction::Check,
            2
        );

    commissioner->set_human(true);

    game.add_player(
        SharedPtr<Player>(
            commissioner
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new FixedMafia(
                2,
                "Player2",
                3,
                3
            )
        )
    );

    game.add_player(
        SharedPtr<Player>(
            new FixedCivilian(
                3,
                "Player3",
                1
            )
        )
    );
}


// ==================================================
// Human Commissioner получает приватный CheckResult
// даже в Closed + Full
// ==================================================

void test_human_commissioner_gets_private_check_result()
{
    Game game(
        AnnouncementMode::Closed,
        GameMode::Interactive,
        LogMode::Full
    );

    add_commissioner_check_scenario(
        game
    );

    std::string output =
        run_and_capture(game);


    assert_contains(
        output,
        "Your role: Commissioner."
    );

    assert_contains(
        output,
        "========== PRIVATE CHECK RESULT =========="
    );

    assert_contains(
        output,
        "Player2 is Mafia."
    );


    // При Closed само действие Commissioner
    // не раскрывается публично.
    assert_not_contains(
        output,
        "Commissioner checked Player2."
    );

    assert_not_contains(
        output,
        "Commissioner Player1 checks Player2"
    );
}


// ==================================================
// Результат Check не становится публичным
// ==================================================

void test_commissioner_check_result_is_not_public()
{
    Game game(
        AnnouncementMode::Open,
        GameMode::Interactive,
        LogMode::Short
    );

    add_commissioner_check_scenario(
        game
    );

    std::string output =
        run_and_capture(game);


    // В Open ведущий может публично сообщить,
    // что Commissioner проверял Player2.
    assert_contains(
        output,
        "Commissioner checked Player2."
    );


    const std::string private_header =
        "========== PRIVATE CHECK RESULT ==========";

    const std::string private_result =
        "Player2 is Mafia.";


    std::size_t private_header_position =
        output.find(
            private_header
        );

    std::size_t private_result_position =
        output.find(
            private_result
        );


    assert(
        private_header_position
        != std::string::npos
    );

    assert(
        private_result_position
        != std::string::npos
    );


    // Результат появляется только после заголовка
    // приватной секции, а не в публичном логе.
    assert(
        private_result_position
        > private_header_position
    );


    // И появляется ровно один раз.
    assert(
        count_occurrences(
            output,
            private_result
        ) == 1
    );
}


// ==================================================
// main
// ==================================================

int main()
{
    // Четыре комбинации AnnouncementMode + LogMode.
    test_open_short();
    test_open_full();
    test_closed_short();
    test_closed_full();

    // Приоритет Closed над Full.
    test_closed_full_does_not_reveal_secret_night_information();

    // Публичный статус Maniac в Closed.
    test_closed_maniac_is_publicly_civilian();

    // Приватная информация реального игрока.
    test_human_player_sees_own_role();
    test_human_mafia_sees_other_mafia_members();

    // Приватная информация Commissioner.
    test_human_commissioner_gets_private_check_result();
    test_commissioner_check_result_is_not_public();

    std::cout
        << "All interactive mode tests passed!\n";

    return 0;
}
