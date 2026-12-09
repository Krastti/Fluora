# Публикация сайта Fluora

Содержимое каталога публикуется GitHub Actions workflow `Publish Fluora site` в GitHub Pages репозитория `Krastti/Fluora`.

В настройках репозитория откройте **Settings → Pages** и выберите **GitHub Actions** как источник сборки. После этого каждый push в `main`, меняющий `docs/fluora/site/`, запускает публикацию.

GitHub Pages для проектного репозитория `Fluora` использует адрес `https://krastti.github.io/Fluora/`. Требуемый адрес `https://krastti.github.io/fluora` должен быть проверен после включения Pages; если Pages нормализует регистр пути или выдаёт 404, задайте редирект через сайт профиля `Krastti.github.io` либо используйте канонический URL репозитория.
