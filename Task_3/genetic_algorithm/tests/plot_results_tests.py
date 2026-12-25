import csv
import io
import math
import random
import sys
import tempfile
import unittest

from contextlib import redirect_stdout, redirect_stderr
from pathlib import Path
from unittest.mock import patch


# Импорт скрипта из каталога проекта
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))

import plot_results as analysis


# Формирование полного исследования с известными характеристиками
def make_rows():
    return [
        [
            series, run,
            analysis.mutation_probability(series),
            series * 10 + run,
            3 if series == 0 else run + 2,
            run / 10, 50, 5100, "success"
        ]
        for series in range(10)
        for run in range(1, 11)
    ]


# Преобразование прогона в неуспешный
def fail_row(row):
    row[4:8] = ["", "", "", ""]
    row[8] = "failed"


# Преобразование тестовых записей к внутреннему представлению
def parse_rows(rows):
    return [
        analysis.parse_row([str(value) for value in row])
        for row in rows
    ]


class ArgumentTests(unittest.TestCase):
    # Проверка путей по умолчанию и явно заданных путей
    def test_arguments(self):
        args = analysis.parse_args([])

        self.assertEqual(
            args.input, analysis.PROJECT_ROOT / "results/runs.csv"
        )
        self.assertEqual(args.output_dir, args.input.parent)

        args = analysis.parse_args([
            "--input", "test data/runs.csv"
        ])
        self.assertEqual(args.output_dir, Path("test data"))

        args = analysis.parse_args([
            "--input", "test data/runs.csv",
            "--output-dir", "other results"
        ])
        self.assertEqual(args.output_dir, Path("other results"))


class FileTests(unittest.TestCase):
    # Подготовка временного каталога
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)

        self.root = Path(temp.name)
        self.input = self.root / "runs.csv"
        self.output = self.root / "output"

    # Запись исходного тестового CSV
    def write_input(self, rows, header=analysis.CSV_FIELDS):
        with self.input.open(
            "w", encoding="utf-8", newline=""
        ) as file:
            writer = csv.writer(file)
            writer.writerow(header)
            writer.writerows(rows)

    # Чтение и проверка полного исследования
    def test_valid_csv(self):
        self.write_input(make_rows())
        results = analysis.read_results(self.input)
        analysis.validate_results(results)

        self.assertEqual(len(results), 100)
        self.assertEqual(results[0]["criterion"], 3)
        self.assertEqual(results[-1]["run"], 10)

    # Некорректный заголовок
    def test_invalid_header(self):
        self.write_input(make_rows(), ["series", "run"])

        with self.assertRaises(ValueError):
            analysis.read_results(self.input)

    # Чтение отсутствующего файла должно завершаться ошибкой
    def test_missing_file(self):
        with self.assertRaises(OSError):
            analysis.read_results(self.input)

    # Проверка отсутствующей записи и повторяющихся значений
    def test_incomplete_or_duplicate_results(self):
        missing = make_rows()[:-1]

        duplicate_run = make_rows()
        duplicate_run[-1][:2] = duplicate_run[-2][:2]

        duplicate_seed = make_rows()
        duplicate_seed[-1][3] = duplicate_seed[-2][3]

        for rows in (missing, duplicate_run, duplicate_seed):
            with self.subTest(rows=len(rows)):
                with self.assertRaises(ValueError):
                    analysis.calculate_summary(parse_rows(rows))

    # Проверка некорректных значений всех столбцов
    def test_invalid_values(self):
        valid = make_rows()[0]

        invalid = {
            0: [-1, 10, "bad"],
            1: [0, 11, 1.5],
            2: [0.1, "nan", "inf"],
            3: [-1, 2 ** 32, "bad"],
            4: [0, 2501, 3.5],
            5: [-1, "nan", "inf"],
            6: [49, 50.5],
            7: [5101, "bad"],
            8: ["", "unknown", "failed"]
        }

        for index, values in invalid.items():
            for value in values:
                with self.subTest(index=index, value=value):
                    row = valid.copy()
                    row[index] = value

                    with self.assertRaises(ValueError):
                        parse_rows([row])

    # Проверка количества полей и синтаксиса CSV
    def test_invalid_structure(self):
        self.write_input([make_rows()[0][:-1]])

        with self.assertRaises(ValueError):
            analysis.read_results(self.input)

        self.input.write_text(
            ",".join(analysis.CSV_FIELDS) + '\n"unfinished\n',
            encoding="utf-8"
        )

        with self.assertRaises(csv.Error):
            analysis.read_results(self.input)

    # Проверка корректной записи неуспешного прогона
    def test_failed_csv_row(self):
        rows = make_rows()
        fail_row(rows[0])
        self.write_input(rows)

        results = analysis.read_results(self.input)
        analysis.validate_results(results)

        self.assertEqual(results[0]["status"], "failed")

        for field in analysis.MEASUREMENT_FIELDS:
            self.assertIsNone(results[0][field])

    # Проверка сохранения таблицы и пустых характеристик
    def test_write_summary(self):
        rows = make_rows()
        fail_row(rows[10])
        summary = analysis.calculate_summary(parse_rows(rows))

        path = self.root / "summary.csv"
        analysis.write_summary(summary, path)

        with path.open(encoding="utf-8", newline="") as file:
            reader = csv.DictReader(file)
            self.assertEqual(
                reader.fieldnames, list(analysis.SUMMARY_FIELDS)
            )
            saved = list(reader)

        self.assertEqual(len(saved), 10)
        self.assertEqual(
            [int(row["series"]) for row in saved],
            list(range(10))
        )
        self.assertEqual(saved[0]["stability"], "0")
        self.assertEqual(saved[0]["quality"], "3")
        self.assertEqual(saved[0]["max_cpu_time"], "1.0")
        self.assertEqual(saved[1]["failed_runs"], "1")

        for field in ("stability", "quality", "max_cpu_time"):
            self.assertEqual(saved[1][field], "")

    # Проверка полной обработки и повторной генерации файлов
    def test_main_success(self):
        rows = make_rows()
        fail_row(rows[10])
        self.write_input(rows)
        original = self.input.read_bytes()

        args = [
            "--input", str(self.input),
            "--output-dir", str(self.output)
        ]

        with redirect_stdout(io.StringIO()), \
                redirect_stderr(io.StringIO()) as errors:

            self.assertEqual(analysis.main(args), 0)

            # Повторный запуск заменяет производные файлы
            (self.output / "summary.csv").write_text(
                "old", encoding="utf-8"
            )
            self.assertEqual(analysis.main(args), 0)

        self.assertIn("Warning: series 1", errors.getvalue())
        self.assertEqual(self.input.read_bytes(), original)
        self.assertTrue(
            (self.output / "summary.csv").read_text(
                encoding="utf-8"
            ).startswith("series,")
        )

        plt = analysis.get_pyplot()

        for name in analysis.PLOT_FILES:
            image = plt.imread(self.output / "plots" / name)
            self.assertEqual(image.shape[:2], (1500, 2400))

        self.assertEqual(plt.get_fignums(), [])

    # Некорректные данные не изменяют существующие результаты
    def test_main_invalid_input(self):
        self.write_input(make_rows()[:-1])
        self.output.mkdir()
        summary = self.output / "summary.csv"
        summary.write_text("existing", encoding="utf-8")

        with redirect_stderr(io.StringIO()):
            code = analysis.main([
                "--input", str(self.input),
                "--output-dir", str(self.output)
            ])

        self.assertEqual(code, 1)
        self.assertEqual(
            summary.read_text(encoding="utf-8"), "existing"
        )
        self.assertFalse((self.output / "plots").exists())

    # Защита входного файла от совпадения с выходным
    def test_input_output_conflict(self):
        self.input = self.root / "summary.csv"
        self.write_input(make_rows())
        original = self.input.read_bytes()

        with redirect_stderr(io.StringIO()):
            self.assertEqual(
                analysis.main(["--input", str(self.input)]), 1
            )

        self.assertEqual(self.input.read_bytes(), original)
        self.assertFalse((self.root / "plots").exists())

    # Отсутствие matplotlib обрабатывается без создания результатов
    def test_missing_matplotlib(self):
        self.write_input(make_rows())

        with patch.object(
            analysis,
            "get_pyplot",
            side_effect=RuntimeError("matplotlib is required")
        ), redirect_stderr(io.StringIO()):
            code = analysis.main([
                "--input", str(self.input),
                "--output-dir", str(self.output)
            ])

        self.assertEqual(code, 1)
        self.assertFalse(self.output.exists())


class MetricsTests(unittest.TestCase):
    # Проверка стабильности, качества и максимального времени
    def test_metrics(self):
        summary = analysis.calculate_summary(
            parse_rows(make_rows())
        )

        self.assertEqual(summary[0]["stability"], 0)
        self.assertEqual(summary[0]["quality"], 3)
        self.assertEqual(summary[1]["stability"], 9)
        self.assertEqual(summary[1]["quality"], 3)
        self.assertEqual(summary[1]["max_cpu_time"], 1.0)

    # Порядок исходных записей не влияет на характеристики
    def test_shuffled_results(self):
        rows = make_rows()
        expected = analysis.calculate_summary(parse_rows(rows))

        random.Random(42).shuffle(rows)

        self.assertEqual(
            analysis.calculate_summary(parse_rows(rows)),
            expected
        )

    # Одна неполная серия и полностью неуспешная серия
    def test_incomplete_series(self):
        rows = make_rows()
        fail_row(rows[0])

        for row in rows[10:20]:
            fail_row(row)

        summary = analysis.calculate_summary(parse_rows(rows))

        self.assertEqual(summary[0]["successful_runs"], 9)
        self.assertEqual(summary[0]["failed_runs"], 1)
        self.assertEqual(summary[1]["successful_runs"], 0)
        self.assertEqual(summary[1]["failed_runs"], 10)

        for result in summary[:2]:
            for field in ("stability", "quality", "max_cpu_time"):
                self.assertIsNone(result[field])

        self.assertEqual(summary[2]["quality"], 3)


class PlotTests(unittest.TestCase):
    # Проверка точек графика, подписей и пропуска неполной серии
    def test_plot_values(self):
        rows = make_rows()
        fail_row(rows[10])
        summary = analysis.calculate_summary(parse_rows(rows))

        plt = analysis.get_pyplot()

        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "quality.png"
            fig, ax = plt.subplots(figsize=(8, 5), dpi=300)

            with patch.object(
                plt, "subplots", return_value=(fig, ax)
            ):
                analysis.plot_metric(
                    summary, "quality", "Качество",
                    "Минимальное значение критерия",
                    path, integer=True
                )

            line = ax.lines[0]
            self.assertEqual(
                list(line.get_xdata()), list(range(10))
            )

            values = line.get_ydata()
            self.assertEqual(values[0], 3)
            self.assertTrue(math.isnan(values[1]))
            self.assertTrue(
                all(value == 3 for value in values[2:])
            )

            self.assertEqual(ax.get_xlabel(), "Номер серии")
            self.assertEqual(
                ax.get_ylabel(), "Минимальное значение критерия"
            )
            self.assertEqual(
                list(ax.get_xticks()), list(range(10))
            )
            self.assertTrue(path.is_file())
            self.assertNotIn(fig.number, plt.get_fignums())

    # Графики создаются даже при отсутствии успешных серий
    def test_all_failed(self):
        rows = make_rows()

        for row in rows:
            fail_row(row)

        summary = analysis.calculate_summary(parse_rows(rows))

        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp)
            analysis.plot_results(summary, directory)

            plt = analysis.get_pyplot()

            for name in analysis.PLOT_FILES:
                image = plt.imread(directory / name)
                self.assertEqual(image.shape[:2], (1500, 2400))


if __name__ == "__main__":
    unittest.main()
