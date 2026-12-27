"""DARK LOGIN UI/controller for the DARKZ HRZ STORE handheld port.

The module owns login text buffers, caret positions, focus navigation, virtual
keyboard layout and SDL event interpretation. It intentionally has no SDL
dependency; the renderer receives the existing Graphics facade.
"""
from __future__ import annotations

import string


FORM_ORDER = ("username", "password", "show", "mode", "submit")
MAX_USERNAME = 20
MAX_PASSWORD = 64

LETTERS = (
    tuple(("1234567890"[i], 1) for i in range(10)),
    tuple((c, 1) for c in "QWERTYUIOP"),
    tuple((c, 1) for c in "ASDFGHJKL") + (("BKSP", 1),),
    (("SHIFT", 2),) + tuple((c, 1) for c in "ZXCVBNM_"),
    (("SYM", 2), (".", 1), ("-", 1), ("SPACE", 2), ("CLEAR", 2), ("DONE", 2)),
)
SYMBOLS = (
    tuple((c, 1) for c in "!@#$%^&*()"),
    tuple((c, 1) for c in "1234567890"),
    tuple((c, 1) for c in "+=[]{}\\/:") + (("BKSP", 1),),
    (("SHIFT", 2),) + tuple((c, 1) for c in ".,?'\"_-;"),
    (("ABC", 2), (".", 1), ("-", 1), ("SPACE", 2), ("CLEAR", 2), ("DONE", 2)),
)


class LoginController:
    """Deterministic state machine for login and on-screen text entry."""

    def __init__(self):
        self.username = ""
        self.password = ""
        self.carets = {"username": 0, "password": 0}
        self.focus = "username"
        self.target = "username"
        self.show_password = False
        self.auth_mode = "login"
        self.keyboard_page = "letters"
        self.shift = False
        self.key_row = 0
        self.key_col = 0
        self.axis_state = {}
        self.trigger_state = {"l2": False, "r2": False}
        self.held_buttons = set()
        self.last_text_event = None

    @property
    def keyboard_rows(self):
        return LETTERS if self.keyboard_page == "letters" else SYMBOLS

    @property
    def current_key(self):
        row = max(0, min(len(self.keyboard_rows) - 1, int(self.key_row)))
        col = max(0, min(9, int(self.key_col)))
        cursor = 0
        for key, span in self.keyboard_rows[row]:
            if cursor <= col < cursor + span:
                return key
            cursor += span
        return self.keyboard_rows[row][-1][0]

    def _row_starts(self, row):
        starts = []
        col = 0
        for key, span in self.keyboard_rows[row]:
            starts.append((key, col, span))
            col += span
        return starts

    def _key_at(self, row, col):
        for key, start, span in self._row_starts(row):
            if start <= col < start + span:
                return key, start, span
        return self._row_starts(row)[-1]

    def _set_target(self, field):
        if field not in ("username", "password"):
            return
        self.target = field
        self.focus = field

    def set_text(self, field, value):
        if field not in ("username", "password"):
            return
        limit = MAX_USERNAME if field == "username" else MAX_PASSWORD
        text = str(value)[:limit]
        if field == "username":
            text = "".join(ch for ch in text if ch.isascii() and (ch.isalnum() or ch == "_"))
        else:
            text = "".join(ch for ch in text if ch.isprintable())
        setattr(self, field, text)
        self.carets[field] = min(len(text), max(0, self.carets.get(field, len(text))))

    def insert_text(self, value):
        if self.target not in ("username", "password"):
            return
        field = self.target
        current = getattr(self, field)
        pos = max(0, min(len(current), int(self.carets[field])))
        limit = MAX_USERNAME if field == "username" else MAX_PASSWORD
        output = []
        for char in str(value):
            if field == "username":
                if char.isascii() and (char.isalnum() or char == "_"):
                    output.append(char)
            elif char.isprintable():
                output.append(char)
        addition = "".join(output)
        room = max(0, limit - len(current))
        addition = addition[:room]
        updated = current[:pos] + addition + current[pos:]
        setattr(self, field, updated)
        self.carets[field] = pos + len(addition)

    def backspace(self):
        field = self.target
        current = getattr(self, field)
        pos = max(0, min(len(current), int(self.carets[field])))
        if pos:
            setattr(self, field, current[:pos - 1] + current[pos:])
            self.carets[field] = pos - 1

    def clear_input(self):
        setattr(self, self.target, "")
        self.carets[self.target] = 0

    def toggle_mode(self):
        self.auth_mode = "register" if self.auth_mode == "login" else "login"

    def cycle_target(self):
        self._set_target("password" if self.target == "username" else "username")

    def select_target(self, field):
        self._set_target(field)

    def toggle_shift(self):
        self.shift = not self.shift

    def toggle_symbols(self):
        self.keyboard_page = "symbols" if self.keyboard_page == "letters" else "letters"
        self.key_row = min(self.key_row, len(self.keyboard_rows) - 1)
        self.key_col = min(self.key_col, 9)

    def _move_keyboard(self, dx=0, dy=0):
        rows = self.keyboard_rows
        row = max(0, min(len(rows) - 1, self.key_row))
        col = max(0, min(9, self.key_col))
        if dx:
            cells = self._row_starts(row)
            key, start, span = self._key_at(row, col)
            index = next(i for i, item in enumerate(cells) if item[0] == key and item[1] == start)
            nxt = index + (1 if dx > 0 else -1)
            if 0 <= nxt < len(cells):
                self.key_col = cells[nxt][1]
            return
        if dy:
            target_row = row + (1 if dy > 0 else -1)
            if target_row < 0:
                self.focus = self.target
                return
            if target_row >= len(rows):
                self.focus = "mode"
                return
            self.key_row = target_row
            _, start, span = self._key_at(target_row, col)
            self.key_col = start if col < start + span else min(9, start + span - 1)

    def navigate(self, dx=0, dy=0):
        dx = max(-1, min(1, int(dx)))
        dy = max(-1, min(1, int(dy)))
        if not dx and not dy:
            return
        if self.focus == "keyboard":
            self._move_keyboard(dx, dy)
            return
        if dy:
            order = FORM_ORDER
            index = order.index(self.focus) if self.focus in order else 0
            nxt = max(0, min(len(order) - 1, index + dy))
            self.focus = order[nxt]
            if self.focus in ("username", "password"):
                self.target = self.focus
            return
        if self.focus in ("username", "password"):
            field = self.focus
            pos = max(0, min(len(getattr(self, field)), int(self.carets[field])))
            self.carets[field] = max(0, min(len(getattr(self, field)), pos + dx))
        elif self.focus == "show":
            if dx > 0:
                self.focus = "keyboard"
            else:
                self.focus = "password"
        elif self.focus == "mode" and dx > 0:
            self.focus = "submit"
        elif self.focus == "submit" and dx < 0:
            self.focus = "mode"

    def activate(self):
        if self.focus in ("username", "password"):
            self.target = self.focus
            self.focus = "keyboard"
            return None
        if self.focus == "show":
            self.show_password = not self.show_password
            return None
        if self.focus == "mode":
            self.toggle_mode()
            return "mode_changed"
        if self.focus == "submit":
            return "submit"
        if self.focus == "keyboard":
            return self.activate_key()
        return None

    def activate_key(self):
        key = self.current_key
        if key == "SHIFT":
            self.toggle_shift()
        elif key == "SYM":
            self.toggle_symbols()
        elif key == "ABC":
            self.keyboard_page = "letters"
        elif key == "BKSP":
            self.backspace()
        elif key == "CLEAR":
            self.clear_input()
        elif key == "SPACE":
            if self.target == "password":
                self.insert_text(" ")
        elif key == "DONE":
            self.focus = self.target
        else:
            value = (key.upper() if self.shift else key.lower()) if len(key) == 1 and key.isalpha() else key
            self.insert_text(value)
            if self.shift and self.keyboard_page == "letters":
                self.shift = False
        return None

    def back(self):
        if self.focus == "keyboard":
            self.focus = self.target
        elif self.focus == "show":
            self.focus = "password"
        elif self.focus == "password":
            self._set_target("username")
        elif self.focus == "mode":
            self.focus = "show"
        elif self.focus == "submit":
            self.focus = "mode"
        elif self.focus == "username":
            return "network"
        return None

    def _button_action(self, button):
        # SDL_GameControllerButton values; the R36S port keeps physical B=confirm
        # and physical A=back through its existing controller mapping.
        if button == 1:  # physical B / confirm
            return self.activate()
        if button == 0:  # physical A / back
            return self.back()
        if button == 2:  # X / show or mask password
            self.show_password = not self.show_password
            return None
        if button == 3:  # Y / login-register mode
            self.toggle_mode()
            return "mode_changed"
        if button == 9:  # L1 / shift
            self.toggle_shift()
            return None
        if button == 10:  # R1 / symbols
            self.toggle_symbols()
            return None
        if button == 7:  # L-stick click / username shortcut
            self.select_target("username")
            return None
        if button == 8:  # R-stick click / password shortcut
            self.select_target("password")
            return None
        if button == 11:  # D-pad up
            self.navigate(0, -1)
        elif button == 12:  # D-pad down
            self.navigate(0, 1)
        elif button == 13:  # D-pad left
            self.navigate(-1, 0)
        elif button == 14:  # D-pad right
            self.navigate(1, 0)
        return None

    def handle_event(self, event):
        event_type = int(event.type)

        # SDL_TEXTINPUT is the sole source of external typed characters. KEYDOWN
        # never inserts printable characters, avoiding double insertion.
        if event_type == 0x303:
            raw = bytes(event.text.text).split(b"\0", 1)[0]
            if not raw:
                return None
            stamp = int(getattr(event.text, "timestamp", 0))
            marker = (stamp, raw)
            if stamp and marker == self.last_text_event:
                return None
            self.last_text_event = marker
            if self.focus in ("username", "password", "keyboard"):
                self.insert_text(raw.decode("utf-8", "replace"))
            return None

        if event_type in (0x600, 0x650):
            axis = int(event.axis.axis)
            value = int(event.axis.value)
            if axis in (0, 1):
                previous = self.axis_state.get(axis, 0)
                current = -1 if value < -16000 else (1 if value > 16000 else 0)
                if previous and abs(value) < 10500:
                    current = 0
                self.axis_state[axis] = current
                if current and current != previous:
                    self.navigate(current, 0) if axis == 0 else self.navigate(0, current)
            elif axis in (4, 5):
                side = "l2" if axis == 4 else "r2"
                pressed = value > 16000
                if pressed and not self.trigger_state[side]:
                    self.select_target("username" if side == "l2" else "password")
                self.trigger_state[side] = pressed
            return None

        if event_type == 0x602:  # SDL_JOYHATMOTION
            value = int(event.hat.value)
            dx = 1 if value & 0x02 else (-1 if value & 0x08 else 0)
            dy = 1 if value & 0x04 else (-1 if value & 0x01 else 0)
            if dx or dy:
                self.navigate(dx, dy)
            return None

        if event_type in (0x651, 0x603):  # controller/joystick button down
            button = int(event.button.button)
            token = (button,)
            if token in self.held_buttons:
                return None
            self.held_buttons.add(token)
            return self._button_action(button)

        if event_type in (0x652, 0x604):  # controller/joystick button up
            self.held_buttons.discard((int(event.button.button),))
            return None

        if event_type == 0x300:  # SDL_KEYDOWN
            key = int(event.key.keysym.sym)
            if key == 1073741906:
                self.navigate(0, -1)
            elif key == 1073741905:
                self.navigate(0, 1)
            elif key == 1073741904:
                self.navigate(-1, 0)
            elif key == 1073741903:
                self.navigate(1, 0)
            elif key in (13, 10, 32):
                return self.activate()
            elif key == 27:
                return self.back()
            elif key in (8, 127):
                self.backspace()
            elif key == 120:
                self.show_password = not self.show_password
            elif key == 121:
                self.toggle_mode()
                return "mode_changed"
        return None

    def _render_field(self, g, label, value, x, y, width, focus, placeholder,
                      masked=False, error=False):
        active = self.focus == focus or (self.focus == "keyboard" and self.target == focus)
        border = (244, 112, 82, 255) if self.focus == focus else (
            (220, 75, 54, 255) if self.focus == "keyboard" and self.target == focus
            else (70, 82, 76, 255))
        g.text(label, x, y, 10, (202, 210, 198, 255), "bold")
        g.fill(x, y + 16, width, 39, (9, 12, 14, 255))
        g.border(x, y + 16, width, 39, border if not error else (255, 92, 86, 255), 2 if active or error else 1)
        shown = ("*" * len(value)) if masked else value
        hint = placeholder if not value else shown
        color = (241, 244, 238, 255) if value else (112, 124, 119, 255)
        g.text(hint, x + 11, y + 27, 12, color, "manrope")
        if active:
            pos = max(0, min(len(shown), int(self.carets[focus])))
            caret_x = x + 11 + g.width(shown[:pos], 12, "manrope")
            g.fill(min(x + width - 7, caret_x), y + 25, 2, 17, (245, 112, 82, 255))

    def draw(self, g, Rect, logo, busy=False, error=""):
        g.fill(0, 0, 640, 480, (11, 14, 17, 255))
        g.fill(0, 0, 640, 5, (222, 70, 56, 255))
        g.fill(17, 13, 606, 454, (18, 23, 26, 255))
        g.border(17, 13, 606, 454, (53, 68, 71, 255), 1)
        g.fill(17, 13, 606, 3, (222, 70, 56, 255))
        if logo:
            g.copy(logo, None, Rect(30, 25, 42, 42))
        g.text("DARK LOGIN", 82, 24, 27, (245, 244, 236, 255), "barlow")
        g.text("UMA CONTA  /  SEUS DARK POINTS  /  SEU PROGRESSO", 84, 57, 8, (222, 103, 79, 255), "bold")
        g.fill(482, 30, 122, 23, (28, 37, 34, 255))
        g.border(482, 30, 122, 23, (72, 94, 81, 255), 1)
        g.text("LOCAL + NUVEM", 543, 37, 8, (188, 211, 194, 255), "bold", True)

        # Two balanced panels sized for the 640x480 display.
        g.fill(29, 91, 252, 355, (23, 30, 32, 255))
        g.border(29, 91, 252, 355, (55, 70, 72, 255), 1)
        g.fill(291, 91, 319, 355, (23, 30, 32, 255))
        g.border(291, 91, 319, 355, (55, 70, 72, 255), 1)
        g.text("ACESSO", 45, 105, 16, (245, 244, 236, 255), "barlow")
        g.text("ENTRE NA SUA CONTA DARKZ", 45, 127, 8, (141, 160, 151, 255), "bold")

        self._render_field(g, "USUARIO", self.username, 45, 150, 220, "username",
                           "3 A 20 CARACTERES", False, bool(error))
        pass_value = self.password if self.show_password else "*" * len(self.password)
        self._render_field(g, "SENHA", self.password, 45, 220, 165, "password",
                           "Sua senha", not self.show_password, bool(error))
        show_active = self.focus == "show"
        g.fill(215, 236, 50, 39, (43, 53, 48, 255) if not show_active else (120, 57, 46, 255))
        g.border(215, 236, 50, 39, (245, 114, 84, 255) if show_active else (80, 100, 88, 255), 2 if show_active else 1)
        g.text("OCULTAR" if self.show_password else "VER", 240, 250, 7, (245, 244, 236, 255), "bold", True)

        mode_active = self.focus == "mode"
        g.fill(45, 300, 220, 33, (45, 53, 47, 255) if not mode_active else (88, 48, 39, 255))
        g.border(45, 300, 220, 33, (245, 114, 84, 255) if mode_active else (80, 100, 88, 255), 2 if mode_active else 1)
        g.text("MODO", 56, 310, 9, (158, 177, 164, 255), "bold")
        mode_label = "CRIAR CONTA" if self.auth_mode == "register" else "ENTRAR"
        g.text(mode_label, 254, 310, 8, (245, 244, 236, 255), "bold", True)

        submit_active = self.focus == "submit"
        g.fill(45, 346, 220, 39, (222, 70, 56, 255) if submit_active else (91, 48, 40, 255))
        g.border(45, 346, 220, 39, (255, 232, 219, 255) if submit_active else (145, 78, 61, 255), 2 if submit_active else 1)
        cta = "CRIAR CONTA" if self.auth_mode == "register" else "ENTRAR"
        g.text(cta, 155, 358, 13, (255, 255, 255, 255), "bold", True)

        if busy:
            g.text("CONECTANDO AO DARK LOGIN...", 45, 395, 8, (231, 194, 167, 255), "bold")
        elif error:
            g.wrap(str(error)[:92], 45, 392, 218, 8, (255, 123, 111, 255), "manrope", 2, 3)
        else:
            g.text("SUA CONTA FICA SALVA NESTE R36S", 45, 400, 7, (128, 148, 139, 255), "bold")

        g.text("TECLADO VIRTUAL", 307, 105, 15, (245, 244, 236, 255), "barlow")
        target_label = "USUARIO" if self.target == "username" else "SENHA"
        g.text("CAMPO: " + target_label, 307, 126, 8, (222, 103, 79, 255), "bold")
        preview = self.username if self.target == "username" else self.password
        if self.target == "password" and not self.show_password:
            preview = "*" * len(preview)
        g.fill(306, 142, 289, 32, (9, 12, 14, 255))
        g.border(306, 142, 289, 32, (222, 103, 79, 255) if self.focus == "keyboard" else (65, 83, 77, 255), 1)
        g.text((preview[-30:] if preview else "Escolha uma tecla"), 316, 151, 10,
               (241, 244, 238, 255) if preview else (112, 124, 119, 255), "manrope")

        rows = self.keyboard_rows
        top, left, key_w, key_h, gap_x, gap_y = 184, 303, 27, 29, 2, 5
        for row_index, row in enumerate(rows):
            col = 0
            y = top + row_index * (key_h + gap_y)
            for key, span in row:
                x = left + col * (key_w + gap_x)
                width = span * key_w + (span - 1) * gap_x
                selected = self.focus == "keyboard" and row_index == self.key_row and col <= self.key_col < col + span
                fill = (222, 70, 56, 255) if selected else (37, 48, 46, 255)
                edge = (255, 235, 224, 255) if selected else (72, 91, 82, 255)
                g.fill(x, y, width, key_h, fill)
                g.border(x, y, width, key_h, edge, 2 if selected else 1)
                label = (key.upper() if self.shift else key.lower()) if len(key) == 1 and key.isalpha() else key
                if key == "BKSP":
                    label = "APG"
                label = {"BKSP":"APG", "SHIFT":"MAIUSC", "SYM":"SIMB", "SPACE":"ESPACO", "CLEAR":"LIMP", "DONE":"OK", "ABC":"ABC"}.get(key, label)
                font = 10 if len(label) == 1 else (7 if len(label) > 4 else 8)
                g.text(label, x + width // 2, y + 9, font,
                       (255, 255, 255, 255) if selected else (210, 221, 213, 255), "bold", True)
                col += span

        g.text("SETAS / ANALOGICO: MOVER   B: OK   A: VOLTAR", 307, 373, 7, (162, 179, 168, 255), "bold")
        g.text("L1: MAIUSCULAS   R1: SIMBOLOS   L2: USUARIO", 307, 386, 7, (162, 179, 168, 255), "bold")
        g.text("R2: SENHA   START + SELECT: SAIR", 307, 399, 7, (222, 129, 103, 255), "bold")

        g.text("B: CONFIRMAR   A: VOLTAR   X: MOSTRAR SENHA   Y: CRIAR CONTA", 31, 451, 7, (149, 166, 156, 255), "bold")
        g.text("L1: MAIUSCULAS   R1: SIMBOLOS   START + SELECT: SAIR", 31, 461, 7, (149, 166, 156, 255), "bold")
