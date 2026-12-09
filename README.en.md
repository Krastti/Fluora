<p align="center">
  <b>English</b> |
  <a href="README.md">Русский</a>
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/assets/fluora-logo-dark.png">
    <img src="docs/assets/fluora-logo.png" alt="Fluora" width="360">
  </picture>
</p>

# Fluora

[Documentation](docs/fluora/README.md) · [Language reference](docs/fluora/specification.md) · [Examples](examples/fluora) · [Releases](https://github.com/Krastti/Fluora/releases) · [Contributing](#contributing)

[![CI](https://github.com/Krastti/Fluora/actions/workflows/ci.yml/badge.svg)](https://github.com/Krastti/Fluora/actions/workflows/ci.yml)
[![MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Fluora is an educational programming language with an interpreter written in C++.

This repository contains the language core, a command-line interpreter, a graphical editor, documentation, and custom data structures with applications that use them.

```text
function square(value) -> value * value end

print square(7)
```

The CLI and editor share the `FluoraCore` library. Its containers, trees, maps, and smart pointers are implemented in this repository.

## Installation

CLI archives are available in [Releases](https://github.com/Krastti/Fluora/releases). See `RUN.txt` inside an archive for launch instructions.

To get started, read the [Fluora guide](docs/fluora/README.md). Syntax and behavior are described in the [language reference](docs/fluora/specification.md).

## Build from source

Requirements, CMake presets, and verification commands are covered in the [build guide](docs/build/README.md).

For running the applications, see the [applications README](apps/README.md).

For installing the `fluora` command, see the [CLI README](apps/fluora_cli/README.md).

## Documentation

- [Getting started](docs/fluora/README.md), [language reference](docs/fluora/specification.md) and [program examples](examples/fluora).
- [Coursework](docs/coursework): trees, indexes, graphs, and smart pointers.

## Contributing

Report bugs and propose features in [Issues](https://github.com/Krastti/Fluora/issues), and submit changes through pull requests. When reporting a bug, include a program, the command you ran, and the expected and actual output.

Before contributing, read the [contributor guidelines](CONTRIBUTING.md) and [project instructions](AGENTS.md). New reports use the [bug report](https://github.com/Krastti/Fluora/issues/new?template=%D0%BE%D1%88%D0%B8%D0%B1%D0%BA%D0%B0.yml) and [feature proposal](https://github.com/Krastti/Fluora/issues/new?template=%D0%BF%D1%80%D0%B5%D0%B4%D0%BB%D0%BE%D0%B6%D0%B5%D0%BD%D0%B8%D0%B5-%D1%84%D1%83%D0%BD%D0%BA%D1%86%D0%B8%D0%B8.yml). Use the [pull request template](.github/pull_request_template.md) and describe the behavior, affected components, and checks performed.

## License

This project is distributed under the [MIT License](LICENSE). Author: [Krastti](https://github.com/Krastti).
