#!/usr/bin/env python3
"""Mostra no terminal a tela do OLED do Localfy, recebida pela serial.

O ESP32 precisa estar com o firmware do ambiente esp32dev-espelho:
    pio run -e esp32dev-espelho -t upload

Uso:
    ~/.platformio-venv/bin/python3 tools/oled_espelho.py [porta]   (padrao /dev/ttyUSB0)

Precisa do pyserial (ja vem no Python do PlatformIO). Ctrl+C para sair.
O resto da serial (os logs) aparece embaixo da tela.
"""

import sys
from collections import deque

try:
    import serial
except ImportError:
    sys.exit("Falta o pyserial. Rode com o Python do PlatformIO:\n"
             "  ~/.platformio-venv/bin/python3 tools/oled_espelho.py")

WIDTH, HEIGHT = 128, 64
FRAME_BYTES = WIDTH * HEIGHT // 8
MARKER = b"#FB"
LOG_LINES = 12

# Dois pixels verticais por caractere: cima, baixo.
HALF = {(0, 0): " ", (1, 0): "▀", (0, 1): "▄", (1, 1): "█"}


def pixel(buf, x, y):
    # Layout do SSD1306: cada byte e uma coluna de 8 pixels de uma "pagina".
    return (buf[x + (y // 8) * WIDTH] >> (y & 7)) & 1


def draw(buf, inverted, logs):
    out = ["\033[H"]   # cursor no topo, sem limpar (evita piscar)
    out.append("┌" + "─" * WIDTH + "┐\033[K\n")
    for y in range(0, HEIGHT, 2):
        row = []
        for x in range(WIDTH):
            top, bottom = pixel(buf, x, y), pixel(buf, x, y + 1)
            if inverted:
                top, bottom = 1 - top, 1 - bottom
            row.append(HALF[(top, bottom)])
        out.append("│\033[96m" + "".join(row) + "\033[0m│\033[K\n")
    out.append("└" + "─" * WIDTH + "┘\033[K\n")
    for line in list(logs) + [""] * (LOG_LINES - len(logs)):
        out.append(line[:WIDTH + 2] + "\033[K\n")
    sys.stdout.write("".join(out))
    sys.stdout.flush()


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyUSB0"
    ser = serial.Serial()
    ser.port, ser.baudrate, ser.timeout = port, 115200, 0.1
    ser.dtr = ser.rts = False   # abrir a porta sem reiniciar o ESP32
    ser.open()

    logs = deque(maxlen=LOG_LINES)
    frame, inverted = bytes(FRAME_BYTES), False
    pending = b""
    sys.stdout.write("\033[2J")
    draw(frame, inverted, logs)
    try:
        while True:
            pending += ser.read(4096)
            changed = False
            while True:
                i = pending.find(MARKER)
                text = pending if i < 0 else pending[:i]
                # Logs: so as linhas completas; o resto espera mais dados.
                *lines, rest = text.split(b"\n")
                for line in lines:
                    line = line.decode(errors="replace").rstrip("\r")
                    if line:
                        logs.append(line)
                        changed = True
                if i < 0:
                    pending = rest
                    break
                if rest:
                    logs.append(rest.decode(errors="replace"))
                end = i + len(MARKER) + 1 + FRAME_BYTES + 1
                if len(pending) < end:
                    pending = pending[i:]
                    break
                inverted = pending[i + len(MARKER)] == 1
                frame = pending[i + len(MARKER) + 1:end - 1]
                pending = pending[end:]
                changed = True
            if changed:
                draw(frame, inverted, logs)
    except KeyboardInterrupt:
        print()
    finally:
        ser.close()


if __name__ == "__main__":
    main()
