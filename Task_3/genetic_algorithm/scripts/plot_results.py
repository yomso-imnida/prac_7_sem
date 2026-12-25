import argparse
import csv
import math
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

MEASUREMENT_FIELDS = (
    "criterion", "cpu_time", "generations", "evaluations"
)

SUMMARY_FIELDS = (
    "series", "mutation_probability", "successful_runs", "failed_runs",
    "stability", "quality", "max_cpu_time"
)

PLOT_FILES = ("stability.png", "quality.png", "cpu_time.png")


# Разбор параметров командной строки
def parse_args(argv=None):
    parser = argparse.ArgumentParser(
        description="Analyse genetic algorithm experiments and build plots"
    )
    parser.add_argument(
        "--input", type=Path,
        default=PROJECT_ROOT / "results/runs.csv"
    )
    parser.add_argument("--output-dir", type=Path)

    args = parser.parse_args(argv)

    if args.output_dir is None:
        args.output_dir = args.input.parent

    return args


# Вычисление ожидаемой вероятности мутации
def mutation_probability(series):
    return 0.0004 * 1.5 ** series


# Разбор и проверка отдельной записи CSV
def parse_row(values):
    if len(values) != len(CSV_FIELDS):
        raise ValueError("Expected nine CSV fields")

    row = dict(zip(CSV_FIELDS, values))

    for field in ("series", "run", "seed"):
        row[field] = int(row[field])

    series = row["series"]
    run = row["run"]
    seed = row["seed"]

    if not 0 <= series < SERIES_COUNT:
        raise ValueError("Invalid series number")

    if not 1 <= run <= RUNS_PER_SERIES:
        raise ValueError("Invalid run number")

    if not 0 <= seed < SEED_LIMIT:
        raise ValueError("Invalid seed")

    probability = float(row["mutation_probability"])

    if not math.isfinite(probability) or not math.isclose(
        probability, mutation_probability(series), rel_tol=1e-12
    ):
        raise ValueError("Invalid mutation probability")

    row["mutation_probability"] = probability

    # Неуспешные прогоны не должны содержать измерений
    if row["status"] == "failed":
        if any(row[field] != "" for field in MEASUREMENT_FIELDS):
            raise ValueError("Failed run contains measurements")

        for field in MEASUREMENT_FIELDS:
            row[field] = None

        return row

    if row["status"] != "success":
        raise ValueError("Invalid run status")

    # Проверка характеристик успешного прогона
    for field in ("criterion", "generations", "evaluations"):
        row[field] = int(row[field])

    row["cpu_time"] = float(row["cpu_time"])

    if not 1 <= row["criterion"] <= FIELD_SIZE:
        raise ValueError("Invalid criterion")

    if not math.isfinite(row["cpu_time"]) or row["cpu_time"] < 0:
        raise ValueError("Invalid CPU time")

    if row["generations"] < STAGNATION_LIMIT:
        raise ValueError("Invalid generation count")

    if row["evaluations"] != POPULATION_SIZE * (row["generations"] + 1):
        raise ValueError("Invalid evaluation count")

    return row


# Чтение CSV и проверка формата каждой строки
def read_results(path):
    results = []

    with path.open(encoding="utf-8", newline="") as file:
        reader = csv.reader(file, strict=True)

        if next(reader, None) != list(CSV_FIELDS):
            raise ValueError("Invalid CSV header")

        for values in reader:
            try:
                results.append(parse_row(values))
            except ValueError as error:
                raise ValueError(
                    f"CSV line {reader.line_num}: {error}"
                ) from error

    return results


# Проверка полноты исследования и уникальности прогонов
def validate_results(results):
    if len(results) != TOTAL_RUNS:
        raise ValueError(f"Expected exactly {TOTAL_RUNS} runs")

    pairs = set()
    seeds = set()

    for row in results:
        pair = (row["series"], row["run"])

        if pair in pairs:
            raise ValueError(f"Duplicate series/run: {pair}")

        if row["seed"] in seeds:
            raise ValueError(f"Duplicate seed: {row['seed']}")

        pairs.add(pair)
        seeds.add(row["seed"])

    expected = {
        (series, run)
        for series in range(SERIES_COUNT)
        for run in range(1, RUNS_PER_SERIES + 1)
    }

    if pairs != expected:
        raise ValueError("Incomplete experiment")


# Группировка прогонов по номерам серий
def group_by_series(results):
    grouped = {series: [] for series in range(SERIES_COUNT)}

    for row in results:
        grouped[row["series"]].append(row)

    return grouped


# Вычисление характеристик одной серии
def calculate_series_metrics(series, runs):
    if len(runs) != RUNS_PER_SERIES:
        raise ValueError(f"Invalid number of runs in series {series}")

    successful = [row for row in runs if row["status"] == "success"]
    failed_count = RUNS_PER_SERIES - len(successful)

    result = {
        "series": series,
        "mutation_probability": mutation_probability(series),
        "successful_runs": len(successful),
        "failed_runs": failed_count,
        "stability": None,
        "quality": None,
        "max_cpu_time": None
    }

    # Характеристики вычисляются только для полностью успешной серии
    if failed_count == 0:
        criteria = [row["criterion"] for row in successful]

        result["stability"] = max(criteria) - min(criteria)
        result["quality"] = min(criteria)
        result["max_cpu_time"] = max(
            row["cpu_time"] for row in successful
        )

    return result


# Формирование итоговых характеристик в порядке номеров серий
def calculate_summary(results):
    validate_results(results)
    grouped = group_by_series(results)

    return [
        calculate_series_metrics(series, grouped[series])
        for series in range(SERIES_COUNT)
    ]


# Сохранение сводной таблицы без фиктивных значений
def write_summary(summary, path):
    with path.open("w", encoding="utf-8", newline="") as file:
        writer = csv.DictWriter(
            file, fieldnames=SUMMARY_FIELDS, lineterminator="\n"
        )
        writer.writeheader()
        writer.writerows(summary)


# Подключение matplotlib без графического интерфейса
def get_pyplot():
    try:
        import matplotlib

        matplotlib.use("Agg")

        import matplotlib.pyplot as plt
    except ImportError as error:
        raise RuntimeError(
            "matplotlib is required to build plots"
        ) from error

    return plt


# Построение одного графика по сводной таблице
def plot_metric(summary, metric, title, ylabel, path, integer=False):
    plt = get_pyplot()

    from matplotlib.ticker import MaxNLocator

    x = [row["series"] for row in summary]

    # NaN прерывает линию на месте неполной серии
    y = [
        row[metric] if row[metric] is not None else math.nan
        for row in summary
    ]
    available = [value for value in y if math.isfinite(value)]

    with plt.rc_context({"font.family": "DejaVu Sans"}):
        fig, ax = plt.subplots(
            figsize=(8, 5), dpi=300, facecolor="white"
        )

        try:
            ax.set_facecolor("white")
            ax.plot(
                x, y,
                color="#2563a6",
                marker="o",
                linewidth=1.8
            )
            ax.set_title(title, fontsize=13)
            ax.set_xlabel("Номер серии")
            ax.set_ylabel(ylabel)

            ax.set_xticks(range(SERIES_COUNT))
            ax.set_xlim(-0.3, SERIES_COUNT - 0.7)

            if integer:
                ax.yaxis.set_major_locator(MaxNLocator(integer=True))

            # Отступ снизу позволяет увидеть нулевые значения
            upper = max(available, default=0) * 1.15
            upper = max(upper, 1 if integer else 0.1)
            ax.set_ylim(-0.03 * upper, upper)

            ax.grid(True, color="#dce1e6", linewidth=0.7)
            ax.set_axisbelow(True)

            if not available:
                ax.text(
                    0.5, 0.5, "Нет полностью успешных серий",
                    transform=ax.transAxes,
                    ha="center", va="center"
                )

            fig.tight_layout()
            fig.savefig(path, dpi=300, format="png")
        finally:
            plt.close(fig)


# Построение всех трёх графиков
def plot_results(summary, directory):
    directory.mkdir(parents=True, exist_ok=True)

    plot_metric(
        summary, "stability",
        "Зависимость стабильности от номера серии",
        "Разность максимального и минимального критериев",
        directory / PLOT_FILES[0], integer=True
    )
    plot_metric(
        summary, "quality",
        "Зависимость качества от номера серии",
        "Минимальное значение критерия",
        directory / PLOT_FILES[1], integer=True
    )
    plot_metric(
        summary, "max_cpu_time",
        "Зависимость вычислительных затрат от номера серии",
        "Максимальное процессорное время, с",
        directory / PLOT_FILES[2]
    )


# Проверка выходных путей до создания производных файлов
def prepare_output(input_path, output_dir):
    plots_dir = output_dir / "plots"
    targets = [output_dir / "summary.csv"] + [
        plots_dir / name for name in PLOT_FILES
    ]

    solutions_dir = (input_path.parent / "solutions").resolve()

    if plots_dir.is_symlink():
        raise ValueError(f"Plot directory is a symbolic link: {plots_dir}")

    for target in targets:
        resolved = target.resolve()

        if resolved == input_path or (
            target.exists() and input_path.samefile(target)
        ):
            raise ValueError("Input and output files must be different")

        if solutions_dir in resolved.parents:
            raise ValueError("Cannot write into the solutions directory")

        if target.is_symlink() or (
            target.exists() and not target.is_file()
        ):
            raise ValueError(f"Invalid output file: {target}")

    output_dir.mkdir(parents=True, exist_ok=True)
    plots_dir.mkdir(exist_ok=True)

    return targets


# Координация обработки и сохранения результатов
def main(argv=None):
    try:
        args = parse_args(argv)
        input_path = args.input.resolve()
        output_dir = args.output_dir.resolve()

        results = read_results(input_path)
        summary = calculate_summary(results)

        # Проверка зависимости до создания выходных файлов
        get_pyplot()
        targets = prepare_output(input_path, output_dir)

        for row in summary:
            if row["failed_runs"]:
                print(
                    f"Warning: series {row['series']} has "
                    f"{row['failed_runs']} failed runs",
                    file=sys.stderr
                )

        # Сначала формируем все файлы во временном каталоге
        with tempfile.TemporaryDirectory(dir=output_dir) as temp:
            temporary = Path(temp)
            write_summary(summary, temporary / "summary.csv")
            plot_results(summary, temporary / "plots")

            sources = [temporary / "summary.csv"] + [
                temporary / "plots" / name for name in PLOT_FILES
            ]

            # Замена производных файлов после успешного построения
            for source, target in zip(sources, targets):
                source.replace(target)

        print(f"Summary: {targets[0]}")
        print(f"Plots: {output_dir / 'plots'}")

        return 0

    except KeyboardInterrupt:
        print("\nInterrupted by user", file=sys.stderr)
        return 130
    except (OSError, ValueError, RuntimeError, csv.Error) as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
