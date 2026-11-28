from __future__ import annotations

import json
import re
import urllib.request
from pathlib import Path

SECRETS = Path(__file__).resolve().parents[1] / "firmware" / "include" / "secrets.h"

COMMANDS = [
    ("estado", "Temperaturas, humedad, ocupación y tapa"),
    ("abrir", "Abre la cerradura por 10 s"),
    ("silenciar", "Calla el buzzer por 5 min"),
    ("perfil_2_8", "Perfil refrigerado, de 2 a 8 °C"),
    ("perfil_15_25", "Perfil ambiente controlado, de 15 a 25 °C"),
    ("bloquear", "Cierra la cerradura ya"),
    ("sonido", "Reactiva el sonido de las alarmas"),
    ("ventilador_auto", "Ventilador en automático"),
    ("ventilador_encender", "Enciende el ventilador 30 min"),
    ("ventilador_apagar", "Apaga el ventilador 30 min"),
    ("localizar", "Hace sonar el termo 10 s"),
    ("autotest", "Revisa los componentes"),
    ("calibrar", "Toma el termo vacío como 0 %"),
    ("reiniciar_estadisticas", "Empieza una prueba nueva"),
    ("reiniciar", "Reinicia el termo"),
    ("ayuda", "Lista de comandos"),
]
DESCRIPTION = (
    "Bot del termo inteligente para medicamentos. Avisa alarmas, accesos y retiros, "
    "y permite consultar el estado, abrir o bloquear la cerradura, controlar el ventilador, "
    "localizar el termo, calibrar los sensores y cambiar el perfil de temperatura."
)
SHORT_DESCRIPTION = "Avisos y control del termo de medicamentos"


def read_token() -> str:
    match = re.search(
        r'TELEGRAM_BOT_TOKEN = "([^"]+)"', SECRETS.read_text(encoding="utf-8")
    )
    if not match:
        raise SystemExit(f"TELEGRAM_BOT_TOKEN vacío en {SECRETS}")
    return match.group(1)


def call(token: str, method: str, payload: dict) -> None:
    request = urllib.request.Request(
        f"https://api.telegram.org/bot{token}/{method}",
        data=json.dumps(payload).encode(),
        headers={"Content-Type": "application/json"},
    )
    with urllib.request.urlopen(request, timeout=15) as response:
        result = json.load(response)
    if not result.get("ok"):
        raise SystemExit(f"{method} falló: {result}")
    print(f"{method}: ok")


def main() -> None:
    token = read_token()
    commands = [{"command": name, "description": text} for name, text in COMMANDS]
    call(token, "setMyCommands", {"commands": commands})
    call(token, "setMyCommands", {"commands": commands, "language_code": "es"})
    call(token, "setMyDescription", {"description": DESCRIPTION})
    call(token, "setMyShortDescription", {"short_description": SHORT_DESCRIPTION})


if __name__ == "__main__":
    main()
