#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

bool IsSentenceEnd(char c) {
    return c == '.' || c == '!' || c == '?';
}

bool IsPunctuation(char c) {
    return c == '.' || c == ',' || c == '!' || c == '?' || c == ':' || c == ';';
}

bool IsSpace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

bool IsAsciiLetter(unsigned int cp) {
    return (cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z');
}

bool IsRussianLetter(unsigned int cp) {
    if (cp >= 0x0410 && cp <= 0x044F) {
        return true;
    }
    return cp == 0x0401 || cp == 0x0451;
}

bool IsLetterCodePoint(unsigned int cp) {
    return IsAsciiLetter(cp) || IsRussianLetter(cp);
}

bool IsLetterOrDigitCodePoint(unsigned int cp) {
    return IsLetterCodePoint(cp) || (cp >= '0' && cp <= '9');
}

int Utf8CharLength(unsigned char lead) {
    if ((lead & 0b10000000) == 0) {
        return 1;
    }
    if ((lead & 0b11100000) == 0b11000000) {
        return 2;
    }
    if ((lead & 0b11110000) == 0b11100000) {
        return 3;
    }
    if ((lead & 0b11111000) == 0b11110000) {
        return 4;
    }
    return -1;
}

bool DecodeUtf8At(const std::string& text, std::size_t index, unsigned int& code_point, std::size_t& length) {
    if (index >= text.size()) {
        return false;
    }

    unsigned char lead = static_cast<unsigned char>(text[index]);
    int bytes = Utf8CharLength(lead);
    if (bytes <= 0 || index + static_cast<std::size_t>(bytes) > text.size()) {
        return false;
    }

    if (bytes == 1) {
        code_point = lead;
        length = 1;
        return true;
    }

    unsigned int value = 0;
    if (bytes == 2) {
        unsigned char b1 = static_cast<unsigned char>(text[index + 1]);
        if ((b1 & 0b11000000) != 0b10000000) {
            return false;
        }
        value = static_cast<unsigned int>(lead & 0b00011111) << 6;
        value |= static_cast<unsigned int>(b1 & 0b00111111);
    } else if (bytes == 3) {
        unsigned char b1 = static_cast<unsigned char>(text[index + 1]);
        unsigned char b2 = static_cast<unsigned char>(text[index + 2]);
        if ((b1 & 0b11000000) != 0b10000000 || (b2 & 0b11000000) != 0b10000000) {
            return false;
        }
        value = static_cast<unsigned int>(lead & 0b00001111) << 12;
        value |= static_cast<unsigned int>(b1 & 0b00111111) << 6;
        value |= static_cast<unsigned int>(b2 & 0b00111111);
    } else {
        unsigned char b1 = static_cast<unsigned char>(text[index + 1]);
        unsigned char b2 = static_cast<unsigned char>(text[index + 2]);
        unsigned char b3 = static_cast<unsigned char>(text[index + 3]);
        if ((b1 & 0b11000000) != 0b10000000 ||
            (b2 & 0b11000000) != 0b10000000 ||
            (b3 & 0b11000000) != 0b10000000) {
            return false;
        }
        value = static_cast<unsigned int>(lead & 0b00000111) << 18;
        value |= static_cast<unsigned int>(b1 & 0b00111111) << 12;
        value |= static_cast<unsigned int>(b2 & 0b00111111) << 6;
        value |= static_cast<unsigned int>(b3 & 0b00111111);
    }

    code_point = value;
    length = static_cast<std::size_t>(bytes);
    return true;
}

void AppendCodePointUtf8(std::string& out, unsigned int cp) {
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
        return;
    }

    if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0b11000000 | ((cp >> 6) & 0b00011111)));
        out.push_back(static_cast<char>(0b10000000 | (cp & 0b00111111)));
        return;
    }

    if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0b11100000 | ((cp >> 12) & 0b00001111)));
        out.push_back(static_cast<char>(0b10000000 | ((cp >> 6) & 0b00111111)));
        out.push_back(static_cast<char>(0b10000000 | (cp & 0b00111111)));
        return;
    }

    out.push_back(static_cast<char>(0b11110000 | ((cp >> 18) & 0b00000111)));
    out.push_back(static_cast<char>(0b10000000 | ((cp >> 12) & 0b00111111)));
    out.push_back(static_cast<char>(0b10000000 | ((cp >> 6) & 0b00111111)));
    out.push_back(static_cast<char>(0b10000000 | (cp & 0b00111111)));
}

unsigned int ToLowerCodePoint(unsigned int cp) {
    if (cp >= 'A' && cp <= 'Z') {
        return cp + ('a' - 'A');
    }
    if (cp >= 0x0410 && cp <= 0x042F) {
        return cp + 0x20;
    }
    if (cp == 0x0401) {
        return 0x0451;
    }
    return cp;
}

unsigned int ToUpperCodePoint(unsigned int cp) {
    if (cp >= 'a' && cp <= 'z') {
        return cp - ('a' - 'A');
    }
    if (cp >= 0x0430 && cp <= 0x044F) {
        return cp - 0x20;
    }
    if (cp == 0x0451) {
        return 0x0401;
    }
    return cp;
}

std::string ToLowerText(const std::string& text) {
    std::string result;
    result.reserve(text.size());

    std::size_t i = 0;
    while (i < text.size()) {
        unsigned int cp = 0;
        std::size_t length = 0;
        if (!DecodeUtf8At(text, i, cp, length)) {
            result.push_back(text[i]);
            ++i;
            continue;
        }

        AppendCodePointUtf8(result, ToLowerCodePoint(cp));
        i += length;
    }

    return result;
}

std::string NormalizeSpaces(const std::string& text) {
    std::string result;
    result.reserve(text.size());

    std::size_t i = 0;
    while (i < text.size() && IsSpace(text[i])) {
        ++i;
    }

    bool need_space = false;
    while (i < text.size()) {
        char c = text[i];
        if (IsSpace(c)) {
            need_space = true;
        } else {
            if (need_space && !result.empty()) {
                result.push_back(' ');
            }
            result.push_back(c);
            need_space = false;
        }
        ++i;
    }

    return result;
}

std::string FixPunctuationSpaces(const std::string& text) {
    std::string result;
    result.reserve(text.size());

    std::size_t i = 0;
    while (i < text.size()) {
        char c = text[i];

        if (IsPunctuation(c)) {
            while (!result.empty() && result.back() == ' ') {
                result.pop_back();
            }
            result.push_back(c);

            std::size_t j = i + 1;
            while (j < text.size() && text[j] == ' ') {
                ++j;
            }

            if (j < text.size()) {
                unsigned int next_cp = 0;
                std::size_t next_len = 0;
                bool decoded = DecodeUtf8At(text, j, next_cp, next_len);
                if ((decoded && IsLetterOrDigitCodePoint(next_cp)) ||
                    (!decoded && std::isdigit(static_cast<unsigned char>(text[j])) != 0)) {
                    result.push_back(' ');
                }
            }

            i = j;
            continue;
        }

        result.push_back(c);
        ++i;
    }

    return result;
}

std::string CapitalizeSentences(const std::string& text) {
    std::string result;
    result.reserve(text.size());

    bool capitalize_next = true;

    std::size_t i = 0;
    while (i < text.size()) {
        unsigned int cp = 0;
        std::size_t length = 0;

        if (!DecodeUtf8At(text, i, cp, length)) {
            char c = text[i];
            if (capitalize_next && c >= 'a' && c <= 'z') {
                result.push_back(static_cast<char>(c - ('a' - 'A')));
                capitalize_next = false;
            } else if (capitalize_next && c >= 'A' && c <= 'Z') {
                result.push_back(c);
                capitalize_next = false;
            } else {
                result.push_back(c);
            }

            if (IsSentenceEnd(c)) {
                capitalize_next = true;
            }
            ++i;
            continue;
        }

        if (capitalize_next) {
            if (IsLetterCodePoint(cp)) {
                AppendCodePointUtf8(result, ToUpperCodePoint(cp));
                capitalize_next = false;
            } else {
                AppendCodePointUtf8(result, cp);
            }
        } else {
            AppendCodePointUtf8(result, cp);
            if (cp <= 0x7F) {
                char c = static_cast<char>(cp);
                if (IsSentenceEnd(c)) {
                    capitalize_next = true;
                }
            }
        }

        i += length;
    }

    return result;
}

std::string FormatText(const std::string& text) {
    std::string lowered = ToLowerText(text);
    std::string normalized = NormalizeSpaces(lowered);
    std::string fixed_punctuation = FixPunctuationSpaces(normalized);
    return CapitalizeSentences(fixed_punctuation);
}

std::string ReadConsoleText() {
    std::cout << "Введите текст построчно. Для завершения введите строку END.\n";
    std::vector<std::string> lines;
    std::string line;

    while (std::getline(std::cin, line)) {
        if (line == "END") {
            break;
        }
        lines.push_back(line);
    }

    std::string result;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (!result.empty()) {
            result.push_back(' ');
        }
        result += lines[i];
    }
    return result;
}

std::string ReadFileText(const std::string& filename) {
    std::ifstream in(filename);
    if (!in) {
        std::cerr << "Не удалось открыть файл: " << filename << '\n';
        return "";
    }

    std::string line;
    std::vector<std::string> lines;
    while (std::getline(in, line)) {
        lines.push_back(line);
    }

    std::string result;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (!result.empty()) {
            result.push_back(' ');
        }
        result += lines[i];
    }
    return result;
}

void WriteFileText(const std::string& filename, const std::string& text) {
    std::ofstream out(filename);
    if (!out) {
        std::cerr << "Не удалось записать файл: " << filename << '\n';
        return;
    }
    out << text;
}

bool WantsSaveToFile(const std::string& answer_raw) {
    std::string normalized = NormalizeSpaces(answer_raw);
    std::string lowered = ToLowerText(normalized);
    return lowered == "y" || lowered == "yes" || lowered == "д" || lowered == "да";
}

int main() {
    std::cout << "=== Text Formatter ===\n";
    std::cout << "Выберите режим:\n";
    std::cout << "1. Ввести текст вручную\n";
    std::cout << "2. Считать текст из файла\n";
    std::cout << "Введите 1 или 2: ";

    int mode = 0;
    std::cin >> mode;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::string input_text;
    if (mode == 1) {
        input_text = ReadConsoleText();
    } else if (mode == 2) {
        std::cout << "Введите путь к входному файлу: ";
        std::string filename;
        std::getline(std::cin, filename);
        input_text = ReadFileText(filename);
        if (input_text.empty()) {
            std::cout << "Входной текст пустой или файл не прочитан.\n";
            return 0;
        }
    } else {
        std::cout << "Неверный режим.\n";
        return 0;
    }

    std::string formatted = FormatText(input_text);
    std::cout << "\n=== Отформатированный текст ===\n";
    std::cout << formatted << "\n";

    std::cout << "\nСохранить результат в файл? (y/n): ";
    std::string answer;
    std::getline(std::cin, answer);

    if (WantsSaveToFile(answer)) {
        std::cout << "Введите имя выходного файла: ";
        std::string output_filename;
        std::getline(std::cin, output_filename);
        WriteFileText(output_filename, formatted);
        std::cout << "Результат сохранен в: " << output_filename << '\n';
    } else {
        std::cout << "Результат не сохранен.\n";
    }

    return 0;
}
