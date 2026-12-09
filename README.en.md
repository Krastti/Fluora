<p align="center">
  <b>English</b> |
  <a href="README.md">Русский</a>
</p>

<!-- Generated from README.md by tools/translate_readme.py. Edit the Russian source. -->

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/assets/fluora-logo-dark.png">
    <img src="docs/assets/fluora-logo.png" alt="Fluora" width="360">
  </picture>
</p>

# Fluora - Programming language

[Documentation](docs/fluora/README.md) · [Handbook of language](docs/fluora/specification.md) · [Examples](examples/fluora) · [Releases](https://github.com/Krastti/Fluora/releases) · [Participation in the development](#участие-в-разработке)

[![CI](https://github.com/Krastti/Fluora/actions/workflows/ci.yml/badge.svg)](https://github.com/Krastti/Fluora/actions/workflows/ci.yml)
[![MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Fluora is a learning programming language with a C++ interpreter.

This repository contains the language core, console interpreter, graphic editor and documentation, as well as its own data structures and applications in which they are used.

```text
function square(value) -> value * value end

print square(7)
```

CLI and editor use a common core `FluoraCore`. Its containers, trees, tables and smart pointers are implemented in the same repository.

<a id="установка"></a>
## Installation

CLI archives are available in [releases](https://github.com/Krastti/Fluora/releases). The launch instructions are in `RUN.txt` inside.

To learn the language, start with [Fluora leadership](docs/fluora/README.md). The rules of syntax and behavior are described in [handbook](docs/fluora/specification.md).

<a id="сборка-из-исходников"></a>
## Source assembly

CMake requirements, presets and verification commands are described in [assembly-book](docs/build/README.md).

Launch of applications - in [README applications](apps/README.md).

Installation of the team `fluora` — into [README CLI](apps/fluora_cli/README.md).

<a id="документация"></a>
## Documentation

- [Start of work](docs/fluora/README.md), [language-book](docs/fluora/specification.md) and [sample](examples/fluora).
- [Training materials](docs/coursework): trees, indices, graphs and smart pointers.

<a id="участие-в-разработке"></a>
## Participation in the development

Mistakes and suggestions can be described in [Issues](https://github.com/Krastti/Fluora/issues), Changes are offered through pull request. To report an error, attach the program, the start command, the expected result and the actual output.

Before the changes, read the [contributory rules](CONTRIBUTING.md) and [draft](AGENTS.md). Templates available for new messages [mistake](https://github.com/Krastti/Fluora/issues/new?template=%D0%BE%D1%88%D0%B8%D0%B1%D0%BA%D0%B0.yml) and [function](https://github.com/Krastti/Fluora/issues/new?template=%D0%BF%D1%80%D0%B5%D0%B4%D0%BB%D0%BE%D0%B6%D0%B5%D0%BD%D0%B8%D0%B5-%D1%84%D1%83%D0%BD%D0%BA%D1%86%D0%B8%D0%B8.yml), also [pull request](.github/pull_request_template.md). In the PR description, specify the behavior, the components involved and the checks performed.

<a id="лицензия"></a>
## License

The project is subject to [license MIT](LICENSE). Author — [Krastti](https://github.com/Krastti).
