#include "fluora/runtime/interpreter.h"
#include "fluora/loader/programLoader.h"
#include "fluora/runtime/runtimeDiagnostic.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <system_error>

namespace {
void printTrace(const Array<fluora::TraceFrame>& trace) {
  for (const auto& frame : trace) {
    std::cerr << "  в " << frame.function;
    if (!frame.path.empty() || frame.position.line != 0) {
      std::cerr << " (" << frame.path;
      if (frame.position.line != 0) {
        if (!frame.path.empty()) std::cerr << ':';
        std::cerr << frame.position.line;
        if (frame.position.column != 0) std::cerr << ':' << frame.position.column;
      }
      std::cerr << ')';
    }
    std::cerr << '\n';
  }
}
}

int main(int argc, char* argv[]) {
  if (argc != 2) {
    std::cerr << "Использование: fluora <путь к файлу .flu>\n";
    return 2;
  }

  auto stage = "чтения файла";
  try {
    std::error_code fileError;
    if (std::filesystem::is_directory(argv[1], fileError)) {
      throw std::runtime_error(std::string("Ожидался обычный файл: ") + argv[1]);
    }
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) throw std::runtime_error(std::string("Не удалось открыть файл: ") + argv[1]);

    // Читаем без замены CRLF, чтобы лексер получил исходные переводы строк.
    const std::string source((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    if (input.bad()) throw std::runtime_error(std::string("Не удалось прочитать файл: ") + argv[1]);

    stage = "загрузки программы";
    const auto program = fluora::ProgramLoader::load(source, {.sourcePath = argv[1]});

    stage = "выполнения";
    Interpreter::execute(program, std::cin, std::cout);
    std::cout.flush();
    if (!std::cout) throw std::runtime_error("Не удалось записать результат");
    return 0;
  } catch (const std::exception& error) {
    const std::string message = error.what();
    // Загрузчик и исполнитель уже добавляют этап к своим сообщениям об ошибках.
    if (!message.starts_with("Ошибка ")) std::cerr << "Ошибка " << stage << ": ";
    std::cerr << message << '\n';
    if (const auto* diagnostic = dynamic_cast<const fluora::RuntimeDiagnostic*>(&error)) {
      printTrace(diagnostic->trace);
      for (const auto& cause : diagnostic->causes) {
        std::cerr << "\nПричина: " << cause.message << '\n';
        printTrace(cause.trace);
      }
    }
    return 1;
  }
}
