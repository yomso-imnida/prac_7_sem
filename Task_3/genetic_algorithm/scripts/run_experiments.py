import argparse
import csv
import math
import os
import random
import subprocess
import sys
import tempfile

from pathlib import Path


PROJECT_ROOT = Path(__file__).resolve().parents[1]
SERIES_COUNT = 10
RUNS_PER_SERIES = 10
TOTAL_RUNS = SERIES_COUNT * RUNS_PER_SERIES
POPULATION_SIZE = 100
STAGNATION_LIMIT = 50
FIELD_SIZE = 2500
SEED_LIMIT = 2 ** 32

CSV_FIELDS = (
    "series", "run", "mutation_probability", "seed", "criterion",
    "cpu_time", "generations", "evaluations", "status"
)


# Разбор параметров командной строки
def parse_args(argv=None):
    parser = argparse.ArgumentParser(
        description="Run 100 genetic algorithm experiments"
    )
    parser.add_argument(
        "--solver", type=Path,
        default=PROJECT_ROOT / "build/release/ga_solver"
    )
    parser.add_argument(
        "--output-dir", type=Path,
        default=PROJECT_ROOT / "results"
    )
    parser.add_argument("--master-seed", type=int, default=42)

    args = parser.parse_args(argv)

    if args.master_seed < 0:
        parser.error("--master-seed must be non-negative")

    return args


# Вычисление вероятности мутации для заданной серии
def mutation_probability(series):
    return 0.0004 * 1.5 ** series


# Пути к начальной и конечной конфигурациям
def solution_paths(directory, series, run):
    prefix = f"series_{series}_run_{run}_sol"

    return (
        directory / f"{prefix}.txt",
        directory / f"{prefix}_after100.txt"
    )


# Подготовка каталогов без перезаписи предыдущих результатов
def prepare_output(output_dir):
    csv_path = output_dir / "runs.csv"
    solutions = output_dir / "solutions"

    if os.path.lexists(csv_path):
        raise FileExistsError(f"Result file already exists: {csv_path}")

    for series in range(SERIES_COUNT):
        for run in range(1, RUNS_PER_SERIES + 1):
            for path in solution_paths(solutions, series, run):
                if os.path.lexists(path):
                    raise FileExistsError(
                        f"Solution file already exists: {path}"
                    )

    solutions.mkdir(parents=True, exist_ok=True)

    # Проверка возможности записи конфигураций
    with tempfile.NamedTemporaryFile(dir=solutions):
        pass

    return csv_path, solutions


# Генерация уникальных seed до начала экспериментов
def generate_seeds(master_seed):
    return random.Random(master_seed).sample(
        range(SEED_LIMIT), TOTAL_RUNS
    )


# Разбор и проверка одной CSV-строки от ga_solver
def parse_result(stdout, series, run, seed):
    lines = stdout.splitlines()

    if len(lines) != 1:
        raise ValueError("Expected exactly one CSV line")

    try:
        values = next(csv.reader(lines, strict=True))
    except csv.Error as error:
        raise ValueError("Invalid CSV line") from error

    if len(values) != len(CSV_FIELDS):
        raise ValueError("Expected nine CSV fields")

    # Преобразование полей к ожидаемым типам
    try:
        result = {
            "series": int(values[0]),
            "run": int(values[1]),
            "mutation_probability": float(values[2]),
            "seed": int(values[3]),
            "criterion": int(values[4]),
            "cpu_time": float(values[5]),
            "generations": int(values[6]),
            "evaluations": int(values[7]),
            "status": values[8]
        }
    except ValueError as error:
        raise ValueError("Invalid CSV field type") from error

    # Проверка соответствия параметрам запуска
    if (result["series"], result["run"], result["seed"]) != (
        series, run, seed
    ):
        raise ValueError("Unexpected series, run or seed")

    probability = result["mutation_probability"]

    if not math.isfinite(probability) or not math.isclose(
        probability, mutation_probability(series), rel_tol=1e-12
    ):
        raise ValueError("Invalid mutation probability")

    # Проверка характеристик результата
    if not 1 <= result["criterion"] <= FIELD_SIZE:
        raise ValueError("Invalid criterion")

    cpu_time = result["cpu_time"]

    if not math.isfinite(cpu_time) or cpu_time < 0:
        raise ValueError("Invalid CPU time")

    generations = result["generations"]

    if generations < STAGNATION_LIMIT:
        raise ValueError("Invalid generation count")

    if result["evaluations"] != POPULATION_SIZE * (generations + 1):
        raise ValueError("Invalid evaluation count")

    if result["status"] != "success":
        raise ValueError("Invalid result status")

    return result


# Проверка наличия двух непустых обычных файлов
def check_solution_files(directory, series, run):
    for path in solution_paths(directory, series, run):
        if (
            path.is_symlink()
            or not path.is_file()
            or path.stat().st_size == 0
        ):
            raise ValueError(
                f"Missing or invalid solution file: {path}"
            )


# Формирование строки неуспешного прогона без фиктивных измерений
def make_failed_result(series, run, seed):
    return {
        "series": series,
        "run": run,
        "mutation_probability": mutation_probability(series),
        "seed": seed,
        "criterion": "",
        "cpu_time": "",
        "generations": "",
        "evaluations": "",
        "status": "failed"
    }


# Выполнение одного запланированного прогона
def run_single_experiment(solver, solutions, series, run, seed):
    # Ошибка запуска процесса является критической
    process = subprocess.run(
        [
            str(solver),
            "--series", str(series),
            "--run", str(run),
            "--seed", str(seed),
            "--output-dir", str(solutions)
        ],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False
    )

    if process.stderr:
        print(process.stderr.rstrip(), file=sys.stderr, flush=True)

    try:
        if process.returncode != 0:
            raise ValueError(
                f"ga_solver exited with code {process.returncode}"
            )

        result = parse_result(process.stdout, series, run, seed)
        check_solution_files(solutions, series, run)

        return result

    except (ValueError, OSError) as error:
        print(
            f"Series {series}, run {run}: {error}",
            file=sys.stderr, flush=True
        )

        # Оставшиеся файлы сохраняются для диагностики
        for path in solution_paths(solutions, series, run):
            if os.path.lexists(path):
                print(
                    f"Retained solution file: {path}",
                    file=sys.stderr, flush=True
                )

        return make_failed_result(series, run, seed)


# Последовательное выполнение всех серий
def run_experiments(solver, output_dir, master_seed):
    if not solver.is_file() or not os.access(solver, os.X_OK):
        raise OSError(
            f"Solver is missing or not executable: {solver}"
        )

    csv_path, solutions = prepare_output(output_dir)
    seeds = generate_seeds(master_seed)
    successes = 0

    # Эксклюзивное создание CSV исключает перезапись
    with csv_path.open("x", encoding="utf-8", newline="") as file:
        writer = csv.DictWriter(
            file, fieldnames=CSV_FIELDS, lineterminator="\n"
        )
        writer.writeheader()
        file.flush()

        print(f"Master seed: {master_seed}", flush=True)
        print(f"Total runs: {TOTAL_RUNS}", flush=True)

        for series in range(SERIES_COUNT):
            for run in range(1, RUNS_PER_SERIES + 1):
                index = series * RUNS_PER_SERIES + run - 1
                result = run_single_experiment(
                    solver, solutions, series, run, seeds[index]
                )

                # Немедленная запись результата завершённого прогона
                writer.writerow(result)
                file.flush()

                progress = (
                    f"[{index + 1}/{TOTAL_RUNS}] "
                    f"Series {series}, run {run}"
                )

                if result["status"] == "success":
                    successes += 1
                    print(
                        f"{progress} — success, "
                        f"criterion: {result['criterion']}, "
                        f"CPU: {result['cpu_time']:.2f} s",
                        flush=True
                    )
                else:
                    print(f"{progress} — failed", flush=True)

    failed = TOTAL_RUNS - successes

    print(f"Successful: {successes}, failed: {failed}")
    print(f"Results: {csv_path}")

    return 0 if failed == 0 else 1


# Обработка критических ошибок и прерывания пользователем
def main(argv=None):
    try:
        args = parse_args(argv)

        return run_experiments(
            args.solver.resolve(),
            args.output_dir.resolve(),
            args.master_seed
        )
    except KeyboardInterrupt:
        print("\nInterrupted by user", file=sys.stderr)
        return 130
    except (OSError, RuntimeError) as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
