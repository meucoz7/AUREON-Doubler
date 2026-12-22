<p align="center"><b>Русский</b>　/　<a href="ENGLISH.md">English</a></p>

![AUREON Doubler • Vocal Doubler VST3](assets/hero.png)

<p align="center">
  <a href="https://github.com/meucoz7/AUREON-Doubler/releases/tag/v0.6.0"><img alt="v0.6.0" src="https://img.shields.io/badge/AUREON-v0.6.0-8ff1d4?style=flat-square"></a>
  <img alt="Windows x64" src="https://img.shields.io/badge/Windows-x64-92ddff?style=flat-square">
  <img alt="VST3" src="https://img.shields.io/badge/VST3-24_bit_WAV-b9aeff?style=flat-square">
  <a href="LICENSE"><img alt="AGPL-3.0" src="https://img.shields.io/badge/license-AGPL_3.0-8ff1d4?style=flat-square"></a>
</p>

# AUREON Doubler

Из одного вокального дубля получи **до четырёх дополнительных голосов и гармонию**. Оставь основной вокал в центре, разведи даблы по сторонам и добавь терцию в последнюю строчку припева. Каждый голос можно перетащить в проект отдельным 24-битным WAV.

**[↓ Скачать установщик · Windows x64](https://github.com/meucoz7/AUREON-Doubler/releases/latest/download/AUREON-Doubler-Setup.exe)**　·　[Portable VST3 ZIP](https://github.com/meucoz7/AUREON-Doubler/releases/latest/download/AUREON-Doubler-Win64.zip)　·　[Все версии](https://github.com/meucoz7/AUREON-Doubler/releases)

## Установка

Закрой DAW и запусти `AUREON-Doubler-Setup.exe` из выпуска. Нажми «Установить» или «Обновить плагин». Открой DAW и найди **AUREON Doubler** в списке эффектов VST3. При необходимости добавь путь из таблицы ниже и обнови список. Чтобы удалить плагин, повторно запусти установщик и выбери «Удалить плагин». Записи и экспортированные партии сохранятся.

Установщик без цифровой подписи. Для ручной установки распакуй ZIP и скопируй папку `AUREON Doubler.vst3` целиком в каталог VST3.

| Параметр | Значение |
| --- | --- |
| DAW | Windows x64 · VST3 · проверено в REAPER 7.86 |
| Язык | Плагин RU · Setup RU / EN |
| VST3 | `%LOCALAPPDATA%\Programs\Common\VST3` |
| WAV | Документы → AUREON → Doubler |

## От первой фразы до готовых дорожек

<p align="center"><img width="410" src="assets/doubler.png" alt="Doubler">　<img width="410" src="assets/layers.png" alt="Layers"></p>

1. **Загрузи вокал.** Перетащи WAV, MP3, FLAC или AIFF на сферу. Для захвата с дорожки нажми на пустую сферу и запусти воспроизведение в DAW. Останови его в конце фразы.
2. **Настрой даблы.** Открой среднюю панель внизу. Укажи число даблов от 1 до 4. Выбери «Плотно», «Натурально», «Широко» или «Воздушно». Тайминг, высоту и живость можно менять вручную.
3. **Выбери гармонию.** Доступны терция вверх или вниз, квинта вверх и октава вверх или вниз. Для одних даблов выбери «Выкл.». Тональность определяется автоматически, а в меню «Тон» можно указать её вручную.
4. **Нажми «Сгенерировать».** Сравни «Оригинал» и «Микс». Нажми на светящуюся точку, чтобы услышать отдельный слой. Перетащи точку в проект или потяни за центр, чтобы перенести все слои. Если DAW не принимает файлы, открой «Папка» и импортируй их вручную.
5. **Сведи партии.** Оставь лид по центру, разведи L и R по сторонам и начни с уровня примерно на 9 дБ ниже лида. Постепенно добавляй гармонию, пока слова остаются разборчивыми.

> [!NOTE]
> Плагин локально обрабатывает один голос без аккомпанемента. Стереовход сводится в моно. Это генератор файлов с предпрослушиванием. Для финального рендера добавь полученные WAV на дорожки проекта. Даблы создаются плавными изменениями времени и высоты без обучения модели. На коротких фразах проверь тональность на слух. Не перемещай исходник и экспортированные файлы, пока они используются проектом.

<details>
<summary>Установщик и окно «О проекте»</summary>

![Setup](assets/setup.png)
![About](assets/about.png)

</details>

## Разработка

[Сборка из исходников](BUILD.md) · [Канал обновлений (RU)](UPDATES.ru.md) · [Issues](https://github.com/meucoz7/AUREON-Doubler/issues)

Нашёл ошибку? Укажи версию Windows, DAW, частоту дискретизации и шаги для воспроизведения. Вокал обрабатывается локально. В версии 0.6.0 обновления доступны через GitHub Releases.

© 2026 [meucoz7](https://github.com/meucoz7) · [AGPL-3.0-only](LICENSE) · [JUCE 8.0.6](JUCE-LICENSE.md)
