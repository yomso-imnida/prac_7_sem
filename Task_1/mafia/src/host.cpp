#include "../include/game/host.hpp"

#include <algorithm>
#include <map>
#include <random>
#include <set>
#include <vector>


// Создаём ведущего
// и сохраняем выбранный режим объявлений.
Host::Host(AnnouncementMode mode)
    : announcement_mode_(mode)
{
}


// Возвращаем текущий режим объявлений.
AnnouncementMode Host::announcement_mode() const noexcept
{
    return announcement_mode_;
}


// Возвращаем true только в том случае,
// если объявления ведущего открытые.
//
// Это удобнее, чем каждый раз писать:
//
// host.announcement_mode() == AnnouncementMode::Open
bool Host::open_announcements() const noexcept
{
    return announcement_mode_ == AnnouncementMode::Open;
}


// Ищем игрока по его id в общем состоянии игры.
SharedPtr<Player> Host::find_player(
    const SharedPtr<GameState>& state,
    PlayerId id
) const
{
    // Получаем список игроков из GameState.
    //
    // players() возвращает копию вектора,
    // но сами SharedPtr продолжают указывать
    // на тех же самых игроков.
    auto players = state->players();

    // Последовательно ищем игрока с нужным id.
    for (const auto& player : players) {
        if (player->id() == id) {
            return player;
        }
    }

    // Если игрок с таким id не найден,
    // возвращаем пустой SharedPtr.
    return SharedPtr<Player>();
}


// Обрабатываем дневное голосование.
//
// Игроки уже сформировали свои голоса,
// а Host проверяет их, считает
// и определяет результат.
DayVoteResult Host::process_day_votes(
    const SharedPtr<GameState>& state,
    const std::vector<DayVote>& votes,
    TiePolicy tie_policy
) const
{
    // Количество голосов против каждого игрока.
    //
    // Ключ — id игрока,
// значение — количество полученных голосов.
    std::map<PlayerId, std::size_t> vote_count;


    // Запоминаем игроков, чей голос уже был учтён.
    //
    // Это не позволяет одному игроку
    // проголосовать несколько раз.
    std::set<PlayerId> voters_who_voted;


    // ==================================================
    // Подсчёт голосов
    // ==================================================

    for (const DayVote& vote : votes) {

        // Ищем голосующего.
        SharedPtr<Player> voter =
            find_player(state, vote.voter);


        // Ищем игрока, против которого голосуют.
        SharedPtr<Player> target =
            find_player(state, vote.target);


        // Голосовать может только существующий
        // и живой игрок.
        if (voter.get() == nullptr ||
            !voter->is_alive()) {

            continue;
        }


        // Голосовать можно только против
        // существующего и живого игрока.
        if (target.get() == nullptr ||
            !target->is_alive()) {

            continue;
        }


        // Игрок не может голосовать против самого себя.
        if (vote.voter == vote.target) {
            continue;
        }


        // Каждый игрок имеет только один голос.
        //
        // Если от одного voter по ошибке пришло
        // несколько DayVote, учитываем только первый.
        if (voters_who_voted.contains(vote.voter)) {
            continue;
        }


        // Помечаем голосующего как уже проголосовавшего.
        voters_who_voted.insert(vote.voter);


        // Засчитываем голос против выбранной цели.
        ++vote_count[vote.target];
    }


    // Если корректных голосов вообще не оказалось,
    // никто не выбывает.
    if (vote_count.empty()) {
        return DayVoteResult{std::nullopt};
    }


    // ==================================================
    // Ищем максимальное количество голосов
    // ==================================================

    std::size_t max_votes = 0;

    for (const auto& [player_id, count] : vote_count) {

        if (count > max_votes) {
            max_votes = count;
        }
    }


    // ==================================================
    // Ищем всех лидеров голосования
    // ==================================================

    // Здесь может оказаться как один игрок,
    // так и несколько игроков при ничьей.
    std::vector<PlayerId> leaders;

    for (const auto& [player_id, count] : vote_count) {

        if (count == max_votes) {
            leaders.push_back(player_id);
        }
    }


    // ==================================================
    // Единственный лидер
    // ==================================================

    // Если максимальное число голосов
    // получил ровно один игрок,
    // именно он должен выбыть.
    if (leaders.size() == 1) {
        return DayVoteResult{leaders[0]};
    }


    // ==================================================
    // Ничья
    // ==================================================

    // Первый разрешённый вариант:
    // при ничьей никто не выбывает.
    if (tie_policy == TiePolicy::NoElimination) {
        return DayVoteResult{std::nullopt};
    }


    // Второй разрешённый вариант:
    // ведущий случайно выбирает одного
    // из игроков, разделивших первое место.

    // Получаем начальное случайное значение.
    std::random_device rd;

    // Создаём генератор случайных чисел.
    std::mt19937 generator(rd());


    // Выбираем случайный индекс
    // от 0 до leaders.size() - 1.
    std::uniform_int_distribution<std::size_t> distribution(
        0,
        leaders.size() - 1
    );


    // Получаем id случайно выбранного игрока.
    PlayerId eliminated =
        leaders[distribution(generator)];


    return DayVoteResult{eliminated};
}


// Обрабатываем все действия, совершённые за ночь.
//
// Роли уже сформировали свои намерения,
// а Host определяет окончательный результат.
NightResult Host::process_night(
    const SharedPtr<GameState>& state,
    const NightActions& actions
) const
{
    // Здесь будем собирать итог ночи.
    NightResult result;


    // ==================================================
    // Лечение
    // ==================================================

    // Цель, которую этой ночью лечит Доктор.
    //
    // Если Доктор не совершал действия,
    // значение останется std::nullopt.
    std::optional<PlayerId> healed_target;

    if (actions.doctor_heal.has_value()) {
        // Запоминаем id пациента Доктора.
        healed_target = actions.doctor_heal->target;

        // Также записываем лечение в итог ночи.
        result.healed = healed_target;
    }


    // ==================================================
    // Убийства
    // ==================================================

    // Собираем в один список цели всех ночных выстрелов.
    std::vector<PlayerId> kill_targets;

    // Если Мафия выбрала жертву,
    // добавляем её в список потенциально погибших.
    if (actions.mafia_kill.has_value()) {
        kill_targets.push_back(actions.mafia_kill->target);
    }

    // Добавляем цель Маньяка.
    if (actions.maniac_kill.has_value()) {
        kill_targets.push_back(actions.maniac_kill->target);
    }

    // Добавляем цель выстрела Комиссара.
    if (actions.commissioner_shot.has_value()) {
        kill_targets.push_back(actions.commissioner_shot->target);
    }


    // Обрабатываем каждую выбранную для убийства цель.
    for (PlayerId target_id : kill_targets) {

        // Если Доктор лечит этого игрока,
        // убийство отменяется.
        //
        // Это работает и для выстрела Мафии,
        // и для Маньяка, и для Комиссара.
        if (healed_target.has_value()
            && healed_target.value() == target_id) {

            continue;
        }


        // Находим настоящего игрока в GameState.
        SharedPtr<Player> target =
            find_player(state, target_id);


        // Если игрока с таким id нет,
        // просто игнорируем действие.
        if (target.get() == nullptr) {
            continue;
        }


        // Если игрок уже мёртв,
        // повторно убивать его не нужно.
        if (!target->is_alive()) {
            continue;
        }


        // Игрок действительно погибает.
        target->kill();


        // Если несколько ролей стреляли
        // в одного и того же игрока,
        // его id должен появиться в killed только один раз.
        if (std::find(
                result.killed.begin(),
                result.killed.end(),
                target_id
            ) == result.killed.end()) {

            result.killed.push_back(target_id);
        }
    }


    // ==================================================
    // Проверка Комиссара
    // ==================================================

    // Если этой ночью Комиссар кого-то проверял,
    // определяем результат проверки.
    if (actions.commissioner_check.has_value()) {

        // Получаем id игрока,
        // которого захотел проверить Комиссар.
        PlayerId target_id =
            actions.commissioner_check->target;


        // Ищем этого игрока в GameState.
        SharedPtr<Player> target =
            find_player(state, target_id);


        // Проверку можно обработать,
        // только если такой игрок существует.
        if (target.get() != nullptr) {

            // Команда, которую в результате
            // проверки увидит Комиссар.
            Team perceived_team;


            // По правилам Маньяк при проверке Комиссара
            // выглядит как мирный игрок.
            if (target->role() == Role::Maniac) {
                perceived_team = Team::Civilian;
            }
            else {
                // Для остальных игроков пока просто
                // возвращаем их настоящую команду.
                perceived_team = target->team();
            }


            // Сохраняем результат проверки.
            result.check_result =
                CheckResult{
                    target_id,
                    perceived_team
                };
        }
    }


    // Возвращаем полный результат ночи.
    return result;
}
