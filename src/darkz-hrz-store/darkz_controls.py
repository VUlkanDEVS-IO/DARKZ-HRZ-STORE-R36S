"""Small deterministic controller state helpers."""
class StartSelectChord:
    def __init__(self, start_button: int = 6, select_button: int = 4):
        self.start_button = int(start_button)
        self.select_button = int(select_button)
        self.held = set()

    def button_down(self, button: int) -> bool:
        self.held.add(int(button))
        return self.start_button in self.held and self.select_button in self.held

    def button_up(self, button: int) -> bool:
        self.held.discard(int(button))
        return False

    def reset(self) -> None:
        self.held.clear()

