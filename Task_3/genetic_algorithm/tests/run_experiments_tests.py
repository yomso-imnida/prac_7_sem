import csv
import io
import subprocess
import sys
import tempfile
import unittest

from contextlib import redirect_stdout, redirect_stderr
from pathlib import Path
from unittest.mock import patch


# Импорт скрипта независимо от текущего рабочего каталога
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))

import run_experiments as experiments


class SeedTests(unittest.TestCase):
    # Проверка количества, уникальности и диапазона seed
    def test_seed_properties(self):
        seeds = experiments.generate_seeds(42)

        self.assertEqual(len(seeds), 100)
        self.assertEqual(len(set(seeds)), 100)
        self.assertTrue(all(0 <= seed < 2 ** 32 for seed in seeds))

    # Проверка воспроизводимости последовательности
    def test_reproducibility(self):
        self.assertEqual(
            experiments.generate_seeds(42),
            experiments.generate_seeds(42)
        )
        self.assertNotEqual(
            experiments.generate_seeds(42),
            experiments.generate_seeds(43)
        )


class ArgumentTests(unittest.TestCase):
    # Проверка значений по умолчанию
    def test_defaults(self):
        args = experiments.parse_args([])

        self.assertEqual(
            args.solver,
            experiments.PROJECT_ROOT / "build/release/ga_solver"
        )
        self.assertEqual(
            args.output_dir, experiments.PROJECT_ROOT / "results"
        )
        self.assertEqual(args.master_seed, 42)

    # Явные относительные пути сохраняются до разрешения в main
    def test_custom_arguments(self):
        args = experiments.parse_args([
            "--solver", "my solver",
            "--output-dir", "my results",
            "--master-seed", "0"
        ])

        self.assertEqual(args.solver, Path("my solver"))
        self.assertEqual(args.output_dir, Path("my results"))
        self.assertEqual(args.master_seed, 0)

    # Проверка некорректных параметров
    def test_invalid_arguments(self):
        for args in (
            ["--master-seed", "-1"],
            ["--master-seed", "hello"],
            ["--master-seed", "1.5"],
            ["--master-seed"],
            ["--unknown"]
        ):
            with self.subTest(args=args), redirect_stderr(io.StringIO()):
                with self.assertRaises(SystemExit) as error:
                    experiments.parse_args(args)

                self.assertEqual(error.exception.code, 2)


class ResultTests(unittest.TestCase):
    # Корректная CSV-строка
    def test_valid_result(self):
        result = experiments.parse_result(
            "0,1,0.0004,42,3,0.25,50,5100,success\n",
            0, 1, 42
        )

        self.assertEqual(result["criterion"], 3)
        self.assertEqual(result["cpu_time"], 0.25)
        self.assertEqual(result["generations"], 50)
        self.assertEqual(result["evaluations"], 5100)
        self.assertEqual(result["status"], "success")

    # Проверка структуры CSV
    def test_invalid_structure(self):
        row = "0,1,0.0004,42,3,0.25,50,5100,success"

        for stdout in (
            "",
            "\n",
            row + "\n" + row,
            row + "\n\n",
            row + ",extra",
            row.rsplit(",", 1)[0],
            '"unfinished'
        ):
            with self.subTest(stdout=stdout):
                with self.assertRaises(ValueError):
                    experiments.parse_result(stdout, 0, 1, 42)

    # Проверка всех полей результата
    def test_invalid_fields(self):
        valid = [
            "0", "1", "0.0004", "42", "3",
            "0.25", "50", "5100", "success"
        ]

        invalid = {
            0: ["1", "wrong"],
            1: ["2", "1.5"],
            2: ["0.001", "nan", "inf", "wrong"],
            3: ["43", "-1"],
            4: ["0", "-1", "2501", "2.5"],
            5: ["-1", "nan", "inf", "-inf"],
            6: ["49", "50.5", "-1"],
            7: ["5000", "5101", "wrong"],
            8: ["failed", "", "SUCCESS"]
        }

        for index, values in invalid.items():
            for value in values:
                with self.subTest(index=index, value=value):
                    row = valid.copy()
                    row[index] = value

                    with self.assertRaises(ValueError):
                        experiments.parse_result(
                            ",".join(row), 0, 1, 42
                        )

    # Проверка заполнения строки неуспешного прогона
    def test_failed_result(self):
        self.assertEqual(
            experiments.make_failed_result(0, 1, 42),
            {
                "series": 0,
                "run": 1,
                "mutation_probability": 0.0004,
                "seed": 42,
                "criterion": "",
                "cpu_time": "",
                "generations": "",
                "evaluations": "",
                "status": "failed"
            }
        )


class ExperimentTests(unittest.TestCase):
    # Подготовка изолированной файловой системы и перехвата вывода
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)

        self.root = Path(temp.name)
        self.solver = self.root / "fake solver"
        self.solver.touch()
        self.solver.chmod(0o700)

        self.output = self.root / "test results"

        self.stdout = io.StringIO()
        self.stderr = io.StringIO()

        for redirect in (
            redirect_stdout(self.stdout),
            redirect_stderr(self.stderr)
        ):
            redirect.__enter__()
            self.addCleanup(
                redirect.__exit__, None, None, None
            )

    # Имитация успешного запуска с сохранением двух файлов
    def fake_solver(self, command, **kwargs):
        options = dict(zip(command[1::2], command[2::2]))
        series = int(options["--series"])
        run = int(options["--run"])
        seed = int(options["--seed"])
        directory = Path(options["--output-dir"])

        for path in experiments.solution_paths(
            directory, series, run
        ):
            path.write_text("field\n", encoding="utf-8")

        probability = experiments.mutation_probability(series)

        return subprocess.CompletedProcess(
            command, 0,
            f"{series},{run},{probability},{seed},"
            "3,0.25,50,5100,success\n",
            ""
        )

    # Чтение CSV и проверка его заголовка
    def read_rows(self):
        with (self.output / "runs.csv").open(
            encoding="utf-8", newline=""
        ) as file:
            reader = csv.DictReader(file)
            self.assertEqual(
                reader.fieldnames, list(experiments.CSV_FIELDS)
            )

            return list(reader)

    # Проверка всех 100 последовательных запусков
    def test_all_successful(self):
        with patch.object(
            experiments.subprocess,
            "run",
            side_effect=self.fake_solver
        ) as mocked:
            code = experiments.run_experiments(
                self.solver, self.output, 42
            )

        self.assertEqual(code, 0)
        self.assertEqual(mocked.call_count, 100)

        rows = self.read_rows()
        seeds = experiments.generate_seeds(42)
        self.assertEqual(len(rows), 100)

        for index, row in enumerate(rows):
            series, run = index // 10, index % 10 + 1

            self.assertEqual(int(row["series"]), series)
            self.assertEqual(int(row["run"]), run)
            self.assertEqual(int(row["seed"]), seeds[index])
            self.assertEqual(row["status"], "success")

            args, kwargs = mocked.call_args_list[index]

            self.assertEqual(args[0], [
                str(self.solver),
                "--series", str(series),
                "--run", str(run),
                "--seed", str(seeds[index]),
                "--output-dir", str(self.output / "solutions")
            ])
            self.assertFalse(kwargs["check"])
            self.assertTrue(kwargs["capture_output"])
            self.assertNotIn("timeout", kwargs)

        self.assertEqual(
            len(list((self.output / "solutions").glob("*.txt"))),
            200
        )

    # Неуспешные прогоны не повторяются и не меняют план seed
    def test_failed_runs(self):
        def fake_with_failures(command, **kwargs):
            options = dict(zip(command[1::2], command[2::2]))

            if options["--series"] == "0":
                if options["--run"] == "2":
                    return subprocess.CompletedProcess(
                        command, 1, "", "error"
                    )

                if options["--run"] == "3":
                    self.fake_solver(command, **kwargs)

                    return subprocess.CompletedProcess(
                        command, 0, "bad CSV", ""
                    )

            return self.fake_solver(command, **kwargs)

        with patch.object(
            experiments.subprocess,
            "run",
            side_effect=fake_with_failures
        ) as mocked:
            code = experiments.run_experiments(
                self.solver, self.output, 42
            )

        self.assertEqual(code, 1)
        self.assertEqual(mocked.call_count, 100)

        rows = self.read_rows()
        self.assertEqual(len(rows), 100)
        self.assertEqual(
            [int(row["seed"]) for row in rows],
            experiments.generate_seeds(42)
        )

        for index, row in enumerate(rows):
            self.assertEqual(int(row["series"]), index // 10)
            self.assertEqual(int(row["run"]), index % 10 + 1)

            if index in (1, 2):
                self.assertEqual(row["status"], "failed")

                for field in (
                    "criterion",
                    "cpu_time",
                    "generations",
                    "evaluations"
                ):
                    self.assertEqual(row[field], "")
            else:
                self.assertEqual(row["status"], "success")

        self.assertIn(
            "Retained solution file", self.stderr.getvalue()
        )
        self.assertEqual(
            len(list((self.output / "solutions").glob("*.txt"))),
            198
        )

    # Код 0 без полного комплекта файлов считается ошибкой
    def test_missing_or_empty_files(self):
        _, solutions = experiments.prepare_output(self.output)
        paths = experiments.solution_paths(solutions, 0, 1)
        row = "0,1,0.0004,42,3,0.25,50,5100,success\n"

        with patch.object(
            experiments.subprocess,
            "run",
            return_value=subprocess.CompletedProcess(
                [], 0, row, ""
            )
        ):
            for content in (None, ""):
                paths[0].write_text("field", encoding="utf-8")

                if content is not None:
                    paths[1].write_text(
                        content, encoding="utf-8"
                    )

                result = experiments.run_single_experiment(
                    self.solver, solutions, 0, 1, 42
                )

                self.assertEqual(result["status"], "failed")

    # Защита существующего CSV
    def test_existing_csv(self):
        self.output.mkdir()
        path = self.output / "runs.csv"
        path.write_text("existing", encoding="utf-8")

        with patch.object(
            experiments.subprocess, "run"
        ) as mocked:
            with self.assertRaises(FileExistsError):
                experiments.run_experiments(
                    self.solver, self.output, 42
                )

        mocked.assert_not_called()
        self.assertEqual(
            path.read_text(encoding="utf-8"), "existing"
        )

    # Защита существующей конфигурации даже последнего прогона
    def test_existing_solution(self):
        solutions = self.output / "solutions"
        solutions.mkdir(parents=True)
        path = experiments.solution_paths(solutions, 9, 10)[1]
        path.write_text("existing", encoding="utf-8")

        with patch.object(
            experiments.subprocess, "run"
        ) as mocked:
            with self.assertRaises(FileExistsError):
                experiments.run_experiments(
                    self.solver, self.output, 42
                )

        mocked.assert_not_called()
        self.assertFalse((self.output / "runs.csv").exists())
        self.assertEqual(
            path.read_text(encoding="utf-8"), "existing"
        )

    # Отсутствие исполняемого файла останавливает исследование
    def test_missing_solver(self):
        self.solver.unlink()

        with patch.object(
            experiments.subprocess, "run"
        ) as mocked:
            with self.assertRaises(OSError):
                experiments.run_experiments(
                    self.solver, self.output, 42
                )

        mocked.assert_not_called()
        self.assertFalse(self.output.exists())

    # Каталог результатов не может быть обычным файлом
    def test_invalid_output_directory(self):
        self.output.write_text("existing", encoding="utf-8")

        with patch.object(
            experiments.subprocess, "run"
        ) as mocked:
            with self.assertRaises(OSError):
                experiments.run_experiments(
                    self.solver, self.output, 42
                )

        mocked.assert_not_called()

    # Критическая ошибка запуска сохраняет предыдущие строки
    def test_launch_error(self):
        with patch.object(
            experiments.subprocess,
            "run",
            side_effect=[
                subprocess.CompletedProcess([], 1, "", ""),
                OSError("Cannot start solver")
            ]
        ) as mocked:
            code = experiments.main([
                "--solver", str(self.solver),
                "--output-dir", str(self.output)
            ])

        self.assertEqual(code, 1)
        self.assertEqual(mocked.call_count, 2)

        rows = self.read_rows()
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0]["status"], "failed")

    # Прерывание пользователем не приводит к повторному запуску
    def test_interruption(self):
        with patch.object(
            experiments.subprocess,
            "run",
            side_effect=KeyboardInterrupt
        ) as mocked:
            code = experiments.main([
                "--solver", str(self.solver),
                "--output-dir", str(self.output)
            ])

        self.assertEqual(code, 130)
        self.assertEqual(mocked.call_count, 1)
        self.assertEqual(self.read_rows(), [])


if __name__ == "__main__":
    unittest.main()
