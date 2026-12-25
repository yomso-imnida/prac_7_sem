#include "io/field_io.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace {

namespace fs = std::filesystem;

// UTF-8-представление кириллической Х
const std::string kAliveCell = "\xD0\xA5";

// Вспомогательные функции

// Формирование строк пустого поля
std::vector<std::string> EmptyRows() {
    return std::vector<std::string>(
        life::kFieldHeight,
        std::string(life::kFieldWidth, '-'));
}

// Формирование строки из живых клеток
std::string AliveRow(std::size_t count) {
    std::string row;

    for (std::size_t i = 0; i < count; ++i) {
        row += kAliveCell;
    }

    return row;
}

// Объединение строк в текстовую матрицу
std::string JoinRows(
    const std::vector<std::string>& rows,
    const std::string& separator = "\n",
    bool final_newline = true) {
    std::string result;

    for (std::size_t i = 0; i < rows.size(); ++i) {
        result += rows[i];

        if (i + 1 < rows.size() || final_newline) {
            result += separator;
        }
    }

    return result;
}

// Создание поля с живыми клетками в заданных позициях
life::Field MakeMixedField() {
    life::Field field;

    // Четыре угла
    field.set(0);
    field.set(49);
    field.set(2450);
    field.set(2499);

    // Несимметричные позиции
    field.set(53);
    field.set(691);
    field.set(1752);

    return field;
}

// Ожидаемое текстовое представление смешанного поля
std::vector<std::string> MixedRows() {
    auto rows = EmptyRows();

    rows[0] = kAliveCell + std::string(48, '-') + kAliveCell;
    rows[49] = rows[0];

    rows[1] =
        std::string(3, '-') + kAliveCell + std::string(46, '-');

    rows[13] =
        std::string(41, '-') + kAliveCell + std::string(8, '-');

    rows[35] =
        std::string(2, '-') + kAliveCell + std::string(47, '-');

    return rows;
}

// Фикстура для работы с временными файлами

class FieldIOTest : public ::testing::Test {
protected:
    fs::path directory;

    // Создание уникальной временной директории перед каждым тестом
    void SetUp() override {
        const auto base = fs::temp_directory_path();

        std::random_device random;

        for (int attempt = 0; attempt < 100; ++attempt) {
            const auto candidate =
                base / ("ga_field_io_" +
                        std::to_string(random()) + "_" +
                        std::to_string(attempt));

            std::error_code error;

            if (fs::create_directory(candidate, error)) {
                directory = candidate;
                return;
            }

            ASSERT_FALSE(error) << error.message();
        }

        FAIL() << "Failed to create a unique temporary directory";
    }

    // Удаление временной директории после теста
    void TearDown() override {
        if (!directory.empty()) {
            std::error_code error;

            fs::remove_all(directory, error);

            EXPECT_FALSE(error) << error.message();
        }
    }

    // Получение пути к тестовому файлу
    fs::path FilePath() const {
        return directory / "field.txt";
    }

    // Запись произвольного текста в тестовый файл
    void WriteText(const std::string& text) const {
        std::ofstream output(
            FilePath(), std::ios::binary | std::ios::trunc);

        if (!output) {
            throw std::runtime_error("Failed to create test file");
        }

        output << text;
        output.close();

        if (!output) {
            throw std::runtime_error("Failed to write test file");
        }
    }

    // Чтение содержимого тестового файла
    std::string ReadText() const {
        std::ifstream input(FilePath(), std::ios::binary);

        if (!input) {
            throw std::runtime_error("Failed to open test file");
        }

        return std::string{
            std::istreambuf_iterator<char>{input},
            std::istreambuf_iterator<char>{}
        };
    }

    // Проверка отклонения некорректного содержимого файла
    void ExpectInvalidFormat(const std::string& text) const {
        WriteText(text);

        EXPECT_THROW(
            (void)io::LoadField(FilePath()),
            std::runtime_error);
    }
};

// Тестирование форматирования

// Форматирование пустого поля
TEST(FieldFormatTest, FormatsEmptyField) {
    const life::Field field;

    EXPECT_EQ(
        io::FormatField(field),
        JoinRows(EmptyRows(), "\n", false));
}

// Форматирование полностью заполненного поля
TEST(FieldFormatTest, FormatsFullField) {
    life::Field field;
    field.set();

    const std::vector<std::string> rows(
        life::kFieldHeight,
        AliveRow(life::kFieldWidth));

    EXPECT_EQ(
        io::FormatField(field),
        JoinRows(rows, "\n", false));
}

// Форматирование поля с живыми и мёртвыми клетками
TEST(FieldFormatTest, FormatsMixedField) {
    life::Field field;

    field.set(0);
    field.set(2);

    auto rows = EmptyRows();

    rows[0] =
        kAliveCell + "-" + kAliveCell + std::string(47, '-');

    EXPECT_EQ(
        io::FormatField(field),
        JoinRows(rows, "\n", false));
}

// Проверка сохранения порядка строк и столбцов
TEST(FieldFormatTest, PreservesRowAndColumnOrder) {
    const auto field = MakeMixedField();

    EXPECT_EQ(
        io::FormatField(field),
        JoinRows(MixedRows(), "\n", false));
}

// Проверка байтового представления кириллической Х
TEST(FieldFormatTest, UsesCorrectUtf8Encoding) {
    life::Field field;
    field.set(0);

    const auto text = io::FormatField(field);

    ASSERT_GE(text.size(), 2u);

    EXPECT_EQ(
        static_cast<unsigned char>(text[0]), 0xD0);

    EXPECT_EQ(
        static_cast<unsigned char>(text[1]), 0xA5);

    EXPECT_EQ(text.find('X'), std::string::npos);

    EXPECT_EQ(
        text.size(),
        life::kFieldSize + life::kFieldHeight);
}

// Проверка количества строк матрицы
TEST(FieldFormatTest, ContainsExactlyFiftyRows) {
    const auto text = io::FormatField(MakeMixedField());

    EXPECT_EQ(std::count(text.begin(), text.end(), '\n'), 49);
}

// Проверка отсутствия завершающего перевода строки
TEST(FieldFormatTest, HasNoTrailingNewline) {
    const auto text = io::FormatField(MakeMixedField());

    ASSERT_FALSE(text.empty());

    EXPECT_NE(text.back(), '\n');
    EXPECT_NE(text.back(), '\r');
}

// Тестирование сохранения и загрузки

// Сохранение и загрузка пустого поля
TEST_F(FieldIOTest, EmptyFieldRoundTrip) {
    const life::Field field;

    io::SaveField(field, FilePath());

    EXPECT_EQ(io::LoadField(FilePath()), field);
}

// Сохранение и загрузка заполненного поля
TEST_F(FieldIOTest, FullFieldRoundTrip) {
    life::Field field;
    field.set();

    io::SaveField(field, FilePath());

    EXPECT_EQ(io::LoadField(FilePath()), field);
}

// Сохранение и загрузка смешанного поля
TEST_F(FieldIOTest, MixedFieldRoundTrip) {
    const auto field = MakeMixedField();

    io::SaveField(field, FilePath());

    EXPECT_EQ(io::LoadField(FilePath()), field);
}

// Проверка обратимости для случайных конфигураций
TEST_F(FieldIOTest, RandomFieldsRoundTrip) {
    std::mt19937 generator(42);

    // Генерация полей с различной плотностью заполнения
    for (double probability : {0.1, 0.5, 0.75, 0.9}) {
        SCOPED_TRACE(probability);

        std::bernoulli_distribution alive(probability);

        for (int trial = 0; trial < 5; ++trial) {
            life::Field field;

            for (std::size_t i = 0; i < field.size(); ++i) {
                field[i] = alive(generator);
            }

            io::SaveField(field, FilePath());

            EXPECT_EQ(io::LoadField(FilePath()), field);
        }
    }
}

// Проверка точного содержимого сохранённого файла
TEST_F(FieldIOTest, SavedFileHasExpectedContent) {
    const auto field = MakeMixedField();

    io::SaveField(field, FilePath());

    const auto text = ReadText();

    EXPECT_EQ(text, JoinRows(MixedRows()));

    ASSERT_FALSE(text.empty());

    EXPECT_EQ(text.back(), '\n');
    EXPECT_EQ(std::count(text.begin(), text.end(), '\n'), 50);
    EXPECT_EQ(text.find('\r'), std::string::npos);
}

// Проверка полной перезаписи существующего файла
TEST_F(FieldIOTest, SaveOverwritesExistingFile) {
    life::Field full;
    full.set();

    io::SaveField(full, FilePath());

    const life::Field empty;

    io::SaveField(empty, FilePath());

    EXPECT_EQ(ReadText(), JoinRows(EmptyRows()));
    EXPECT_EQ(io::LoadField(FilePath()), empty);
}

// Проверка неизменности исходного поля
TEST_F(FieldIOTest, SaveDoesNotModifyField) {
    auto field = MakeMixedField();
    const auto original = field;

    io::SaveField(field, FilePath());

    EXPECT_EQ(field, original);
}

// Загрузка файла с переводами строк CRLF
TEST_F(FieldIOTest, LoadsCrLfFile) {
    WriteText(JoinRows(MixedRows(), "\r\n"));

    EXPECT_EQ(io::LoadField(FilePath()), MakeMixedField());
}

// Загрузка файла без завершающего перевода строки
TEST_F(FieldIOTest, LoadsFileWithoutFinalNewline) {
    WriteText(JoinRows(MixedRows(), "\n", false));

    EXPECT_EQ(io::LoadField(FilePath()), MakeMixedField());
}

// Проверка некорректного формата

// Отклонение пустого файла
TEST_F(FieldIOTest, EmptyFileRejected) {
    ExpectInvalidFormat("");
}

// Отклонение файла с недостаточным количеством строк
TEST_F(FieldIOTest, TooFewRowsRejected) {
    auto rows = EmptyRows();

    rows.pop_back();

    ExpectInvalidFormat(JoinRows(rows));
}

// Отклонение файла с лишней строкой
TEST_F(FieldIOTest, TooManyRowsRejected) {
    auto rows = EmptyRows();

    rows.push_back(std::string(life::kFieldWidth, '-'));

    ExpectInvalidFormat(JoinRows(rows));
}

// Отклонение слишком коротких строк
TEST_F(FieldIOTest, TooFewCellsRejected) {
    auto rows = EmptyRows();

    rows[10] = std::string(life::kFieldWidth - 1, '-');

    ExpectInvalidFormat(JoinRows(rows));

    // Проверка строки с двухбайтовыми символами
    rows[10] = AliveRow(life::kFieldWidth - 1);

    ExpectInvalidFormat(JoinRows(rows));
}

// Отклонение слишком длинных строк
TEST_F(FieldIOTest, TooManyCellsRejected) {
    auto rows = EmptyRows();

    rows[10] = std::string(life::kFieldWidth + 1, '-');

    ExpectInvalidFormat(JoinRows(rows));

    // Проверка строки с двухбайтовыми символами
    rows[10] = AliveRow(life::kFieldWidth + 1);

    ExpectInvalidFormat(JoinRows(rows));
}

// Отклонение пустой строки внутри матрицы
TEST_F(FieldIOTest, EmptyRowRejected) {
    auto rows = EmptyRows();

    rows[15].clear();

    ExpectInvalidFormat(JoinRows(rows));
}

// Отклонение дополнительных пустых строк
TEST_F(FieldIOTest, ExtraEmptyRowRejected) {
    const auto text = JoinRows(EmptyRows());

    ExpectInvalidFormat(text + "\n");
    ExpectInvalidFormat(text + "\n\n");
}

// Отклонение недопустимых символов
TEST_F(FieldIOTest, InvalidCharacterRejected) {
    const std::vector<std::string> invalid_symbols{
        "?",
        "0",
        "1",
        "\xD1\x85",
        std::string(1, '\0')
    };

    for (const auto& symbol : invalid_symbols) {
        auto rows = EmptyRows();

        rows[10].replace(20, 1, symbol);

        ExpectInvalidFormat(JoinRows(rows));
    }
}

// Отклонение латинской X
TEST_F(FieldIOTest, LatinXRejected) {
    auto rows = EmptyRows();

    rows[5][10] = 'X';

    ExpectInvalidFormat(JoinRows(rows));
}

// Отклонение пробельных символов внутри матрицы
TEST_F(FieldIOTest, WhitespaceRejected) {
    for (char symbol : {' ', '\t', '\r'}) {
        auto rows = EmptyRows();

        rows[5][10] = symbol;

        ExpectInvalidFormat(JoinRows(rows));
    }

    // Одиночный CR в конце файла не является CRLF
    ExpectInvalidFormat(
        JoinRows(EmptyRows(), "\n", false) + "\r");
}

// Отклонение некорректных последовательностей UTF-8
TEST_F(FieldIOTest, InvalidUtf8Rejected) {
    const std::vector<std::string> invalid_sequences{
        "\xD0",
        "\xA5",
        "\xD0\x20",
        "\xC0\xAF"
    };

    for (const auto& sequence : invalid_sequences) {
        auto rows = EmptyRows();

        rows[10].replace(life::kFieldWidth - 1, 1, sequence);

        ExpectInvalidFormat(JoinRows(rows));
    }
}

// Отклонение файла с UTF-8 BOM
TEST_F(FieldIOTest, Utf8BomRejected) {
    ExpectInvalidFormat(
        "\xEF\xBB\xBF" + JoinRows(EmptyRows()));
}

// Проверка ошибок файловой системы

// Попытка чтения несуществующего файла
TEST_F(FieldIOTest, NonexistentFileRejected) {
    EXPECT_THROW(
        (void)io::LoadField(directory / "nonexistent.txt"),
        std::runtime_error);
}

// Попытка чтения директории вместо файла
TEST_F(FieldIOTest, DirectoryCannotBeLoadedAsField) {
    EXPECT_THROW(
        (void)io::LoadField(directory),
        std::runtime_error);
}

// Попытка записи в отсутствующую директорию
TEST_F(FieldIOTest, MissingOutputDirectoryRejected) {
    const auto missing_directory = directory / "missing";

    const life::Field field;

    EXPECT_THROW(
        io::SaveField(field, missing_directory / "field.txt"),
        std::runtime_error);

    EXPECT_FALSE(fs::exists(missing_directory));
}

// Попытка перезаписи директории
TEST_F(FieldIOTest, DirectoryCannotBeOverwrittenAsFile) {
    const life::Field field;

    EXPECT_THROW(
        io::SaveField(field, directory),
        std::runtime_error);

    EXPECT_TRUE(fs::is_directory(directory));
}

// Проверка обработки ошибки записи
TEST_F(FieldIOTest, WriteFailureRejected) {
#ifdef __linux__
    const fs::path device = "/dev/full";

    std::error_code error;

    if (!fs::is_character_file(device, error) || error) {
        GTEST_SKIP() << "/dev/full is unavailable";
    }

    life::Field field;
    field.set();

    EXPECT_THROW(
        io::SaveField(field, device),
        std::runtime_error);
#else
    GTEST_SKIP() << "Test requires Linux";
#endif
}

}  // namespace
