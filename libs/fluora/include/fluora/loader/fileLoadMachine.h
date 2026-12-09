#ifndef DATASTRUCTURES_FILE_LOAD_MACHINE_H
#define DATASTRUCTURES_FILE_LOAD_MACHINE_H

#include <stdexcept>

namespace minilang {

enum class FileLoadState { Unvisited, Loading, Loaded };
enum class FileLoadEvent { Discover, Finish };

class FileLoadMachine {
public:
  enum class Action { Start, Skip, Cycle, Complete };

  struct Transition {
    FileLoadState state;
    Action action;
  };

  [[nodiscard]] static Transition transition(const FileLoadState state, const FileLoadEvent event) {
    switch (event) {
      case FileLoadEvent::Discover:
        switch (state) {
          case FileLoadState::Unvisited: return {.state = FileLoadState::Loading, .action = Action::Start};
          case FileLoadState::Loading: return {.state = state, .action = Action::Cycle};
          case FileLoadState::Loaded: return {.state = state, .action = Action::Skip};
        }
        break;
      case FileLoadEvent::Finish:
        if (state == FileLoadState::Loading) return {.state = FileLoadState::Loaded, .action = Action::Complete};
        break;
    }
    throw std::logic_error("Недопустимый переход состояния загрузки файла");
  }
};

}

#endif // DATASTRUCTURES_FILE_LOAD_MACHINE_H
