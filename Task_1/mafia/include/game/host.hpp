#pragma once

#include "game_state.hpp"
#include "roles.hpp"

#include <optional>
#include <vector>


// Режим объявлений ведущего.
//
// Open:
// ведущий сможет сообщать подробную информацию
// о произошедших событиях.
//
// Closed:
// часть информации об игроках и ночных действиях
// должна оставаться скрытой.
enum class AnnouncementMode {
    Open,
    Closed
};


// Политика разрешения ничьей
// при дневном голосовании.
enum class TiePolicy {
    // Если несколько игроков набрали
    // одинаковое максимальное число голосов,
    // никто не выбывает.
    NoElimination,

    // Если несколько игроков набрали
    // одинаковое максимальное число голосов,
    // ведущий случайно выбирает одного из них.
    RandomElimination
};


// Один голос на дневном голосовании.
struct DayVote {
    // Кто голосует.
    PlayerId voter;

    // Против кого голосует игрок.
    PlayerId target;
};


// Результат дневного голосования.
struct DayVoteResult {
    // id игрока, который должен выбыть.
    //
    // std::nullopt означает,
    // что по результатам голосования
    // никто не выбывает.
    std::optional<PlayerId> eliminated;
};


// Результат проверки игрока Комиссаром.
struct CheckResult {
    // Кого проверял Комиссар.
    PlayerId target;

    // Какую команду увидел Комиссар.
    //
    // Это не обязательно настоящая команда игрока:
    // например, Маньяк при проверке считается мирным.
    Team perceived_team;
};


// Все действия, которые роли сформировали за одну ночь.
//
// Здесь хранятся только намерения игроков.
// Сами роли ещё не изменяют состояние других игроков.
struct NightActions {
    // Цель коллективного убийства Мафии.
    std::optional<KillAction> mafia_kill;

    // Цель Маньяка.
    std::optional<KillAction> maniac_kill;

    // Цель выстрела Комиссара.
    std::optional<KillAction> commissioner_shot;

    // Цель проверки Комиссара.
    std::optional<CheckAction> commissioner_check;

    // Кого лечит Доктор.
    std::optional<HealAction> doctor_heal;
};


// Итог обработки одной ночи ведущим.
struct NightResult {
    // id игроков, которые действительно погибли
    // после учёта всех ночных действий.
    std::vector<PlayerId> killed;

    // Кого лечил Доктор.
    std::optional<PlayerId> healed;

    // Результат проверки Комиссара,
    // если этой ночью он выполнял проверку.
    std::optional<CheckResult> check_result;
};


// Ведущий игры.
//
// Host не наследуется от Player,
// потому что он не является обычным участником игры.
//
// Он получает действия игроков и определяет
// результат дневного голосования
// и ночных действий.
class Host {
private:
    // Выбранный режим объявлений.
    AnnouncementMode announcement_mode_;


    // Ищет игрока с указанным id в общем GameState.
    //
    // Если игрок найден, возвращает SharedPtr на него.
    // Если такого игрока нет, возвращает пустой SharedPtr.
    SharedPtr<Player> find_player(
        const SharedPtr<GameState>& state,
        PlayerId id
    ) const;

public:
    // Создаём ведущего с заданным режимом.
    explicit Host(AnnouncementMode mode);


    // Возвращает текущий режим объявлений.
    AnnouncementMode announcement_mode() const noexcept;


    // true, если используется открытый режим.
    bool open_announcements() const noexcept;


    // Обрабатывает дневное голосование.
    //
    // Host:
    // - проверяет корректность голосов;
    // - считает голоса;
    // - определяет лидера;
    // - разрешает ничью согласно tie_policy.
    //
    // Самого игрока здесь пока не убиваем:
    // Host только сообщает Game результат голосования.
    DayVoteResult process_day_votes(
        const SharedPtr<GameState>& state,
        const std::vector<DayVote>& votes,
        TiePolicy tie_policy
    ) const;


    // Обрабатывает все действия одной ночи.
    //
    // Host:
    // - учитывает лечение Доктора;
    // - применяет убийства;
    // - обрабатывает проверку Комиссара;
    // - изменяет состояние погибших игроков;
    // - возвращает результат ночи.
    NightResult process_night(
        const SharedPtr<GameState>& state,
        const NightActions& actions
    ) const;
};
