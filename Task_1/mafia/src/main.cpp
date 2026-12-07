#include <iostream>
#include <stdexcept>
#include <string>

#include "../include/game/game.hpp"

int main(
    int argc,
    char* argv[]
)
{
    if (argc != 5) {
        std::cout
            << "Usage:\n"
            << "  "
            << argv[0]
            << " <players> <game_mode> <announcement_mode> <log_mode>\n\n"
            << "players:\n"
            << "  integer from 5 to 150\n\n"
            << "game_mode:\n"
            << "  automatic\n"
            << "  interactive\n\n"
            << "announcement_mode:\n"
            << "  open\n"
            << "  closed\n\n"
            << "log_mode:\n"
            << "  short\n"
            << "  full\n";

        return 1;
    }

    std::size_t player_count;

    try {
        std::size_t pos = 0;

        const std::string value =
            argv[1];

        // переменная для разбора командной строки
        const long long parsed_count =
            std::stoll(
                value,
                &pos
            );
        if (
            pos != value.size()
        )
        {
            throw std::invalid_argument(
                "invalid player count"
            );
        };

        // проверка: 4 < N < 151
        if (
            parsed_count < 5
            || parsed_count > 150
        )
        {
            std::cout
                << "Player count must be from 5 to 150.\n";

            return 1;
        }

        player_count =
            static_cast<std::size_t>(
                parsed_count
            );
    }
    catch (...) {
        std::cout
            << "Invalid player count.\n";

        return 1;
    }

    const std::string
        game_mode_string =
            argv[2];

    GameMode game_mode;

    if (
        game_mode_string
        == "automatic"
    )
    {
        game_mode =
            GameMode::Automatic;
    }
    else if (
        game_mode_string
        == "interactive"
    )
    {
        game_mode =
            GameMode::Interactive;
    }
    else {
        std::cout
            << "Invalid game mode.\n"
            << "Use: automatic or interactive\n";

        return 1;
    }

    const std::string
        announcement_mode_string =
            argv[3];

    AnnouncementMode
        announcement_mode;

    if (
        announcement_mode_string
        == "open"
    )
    {
        announcement_mode =
            AnnouncementMode::Open;
    }
    else if (
        announcement_mode_string
        == "closed"
    )
    {
        announcement_mode =
            AnnouncementMode::Closed;
    }
    else {
        std::cout
            << "Invalid announcement mode.\n"
            << "Use: open or closed\n";

        return 1;
    }

    const std::string
        log_mode_string =
            argv[4];

    LogMode log_mode;

    if (
        log_mode_string
        == "short"
    )
    {
        log_mode =
            LogMode::Short;
    }
    else if (
        log_mode_string
        == "full"
    )
    {
        log_mode =
            LogMode::Full;
    }
    else {
        std::cout
            << "Invalid log mode.\n"
            << "Use: short or full\n";

        return 1;
    }

    Game game(
        announcement_mode,
        game_mode,
        log_mode
    );

    game.create_players(
        player_count
    );

    std::cout
        << "Game started with "
        << player_count
        << " players.\n";

    if (
        game_mode
        == GameMode::Interactive
    )
    {
        std::cout
            << "Player1 is controlled by you.\n";
    }
    else {
        std::cout
            << "All players are automatic.\n";
    }

    GameResult result =
        game.run();

    std::cout
        << "\nGame over.\n";

    switch (result) {
        case GameResult::CiviliansWin:
            std::cout
                << "Civilians win!\n";
            break;

        case GameResult::MafiaWin:
            std::cout
                << "Mafia wins!\n";
            break;

        case GameResult::ManiacWin:
            std::cout
                << "Maniac wins!\n";
            break;

        case GameResult::InProgress:
            std::cout
                << "Game is still in progress.\n";
            break;
    }

    return 0;
}
