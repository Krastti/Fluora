<p align="center">
  <a href="README.en.md">English</a> |
  <b>Русский</b>
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/assets/fluora-logo-dark.png">
    <img src="docs/assets/fluora-logo.png" alt="Fluora" width="360">
  </picture>
</p>

# Fluora - Programming language 

[Документация](docs/fluora/README.md) · [Справочник языка](docs/fluora/specification.md) · [Примеры](examples/fluora) · [Релизы](https://github.com/Krastti/Fluora/releases) · [Участие в разработке](#участие-в-разработке)

[![CI](https://github.com/Krastti/Fluora/actions/workflows/ci.yml/badge.svg)](https://github.com/Krastti/Fluora/actions/workflows/ci.yml)
[![MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Fluora — учебный язык программирования с интерпретатором на C++.

Этот репозиторий содержит ядро языка, консольный интерпретатор, графический редактор и документацию, а также собственные структуры данных и приложения, в которых они используются.

```text
function square(value) -> value * value end

print square(7)
```

CLI и редактор используют общее ядро `FluoraCore`. Его контейнеры, деревья, таблицы и умные указатели реализованы в этом же репозитории.

## Установка

Архивы CLI доступны в [релизах](https://github.com/Krastti/Fluora/releases). Инструкции запуска находятся в `RUN.txt` внутри архива.

Для знакомства с языком начните с [руководства Fluora](docs/fluora/README.md). Правила синтаксиса и поведения описаны в [справочнике](docs/fluora/specification.md).

## Сборка из исходников

Требования, пресеты CMake и команды проверки описаны в [руководстве по сборке](docs/build/README.md).

Запуск приложений — в [README приложений](apps/README.md).

Установка команды `fluora` — в [README CLI](apps/fluora_cli/README.md).

## Документация

- [Начало работы](docs/fluora/README.md), [справочник языка](docs/fluora/specification.md) и [примеры программ](examples/fluora).
- [Учебные материалы](docs/coursework): деревья, индексы, графы и умные указатели.

## Участие в разработке

Ошибки и предложения можно описать в [Issues](https://github.com/Krastti/Fluora/issues), изменения — предложить через pull request. Для сообщения об ошибке приложите программу, команду запуска, ожидаемый результат и фактический вывод.

Перед изменениями ознакомьтесь с [правилами контрибьюторов](CONTRIBUTING.md) и [правилами проекта](AGENTS.md). Для новых сообщений доступны шаблоны [ошибки](https://github.com/Krastti/Fluora/issues/new?template=%D0%BE%D1%88%D0%B8%D0%B1%D0%BA%D0%B0.yml) и [предложения функции](https://github.com/Krastti/Fluora/issues/new?template=%D0%BF%D1%80%D0%B5%D0%B4%D0%BB%D0%BE%D0%B6%D0%B5%D0%BD%D0%B8%D0%B5-%D1%84%D1%83%D0%BD%D0%BA%D1%86%D0%B8%D0%B8.yml), а также [шаблон pull request](.github/pull_request_template.md). В описании PR укажите поведение, затронутые компоненты и выполненные проверки.

## Лицензия

Проект распространяется под [лицензией MIT](LICENSE). Автор — [Krastti](https://github.com/Krastti).
