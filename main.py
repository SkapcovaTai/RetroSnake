"""Запуск готовой WebAssembly-версии Retro Snake из PyCharm."""
from pathlib import Path
import webbrowser


def main():
    game = Path(__file__).resolve().parent / "dist" / "RetroSnake.html"
    if not game.is_file():
        raise SystemExit("Проверьте наличие dist/RetroSnake.html в папке проекта.")
    print("Retro Snake:", game)
    if not webbrowser.open(game.as_uri(), new=2):
        raise SystemExit("Откройте файл dist/RetroSnake.html в браузере.")
    print("Игра открывается в браузере. Для старта нажмите пробел.")


if __name__ == "__main__":
    main()
