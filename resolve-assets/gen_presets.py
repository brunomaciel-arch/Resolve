"""
RESOLVE - gera os presets de regras no pk3 (resolve_padrao.cfg, resolve_treino.cfg,
resolve_hardcore.cfg) a partir dos valores padrao de codemp/game/rs_cvars.h.
Rodar: python3 resolve-assets/gen_presets.py
"""
import os
import re

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.dirname(here)
src = open(os.path.join(root, "codemp", "game", "rs_cvars.h"), encoding="utf-8").read()
cvars = re.findall(r'RS_CVAR\(\s*([a-zA-Z0-9_]+),\s*"([^"]*)",\s*(RS_[A-Z]+|[A-Z_|]+)', src)
rules = [(n, v) for n, v, f in cvars if n not in ("rs_version", "rs_debug",
         # 1.0.4: aparencia da morte e gosto de quem joga; trocar de preset nao mexe nela
         "rs_dismember", "rs_dismemberChance", "rs_deathPush", "rs_public", "rs_lang", "rs_restartHour") and f != "RS_HOST"]	# 1.3.4: o servidor não é regra

PRESETS = {
    "padrao": ("Regras padrao: perfeito em 150 ms.", {}, {}),
    "treino": ("Treino: perfeito em 250 ms, postura recupera mais rapido, bots Aprendiz, modo treino ligado.",
               {"rs_pbWindow": "250", "rs_blockNormalMax": "2500", "rs_postureDecay": "5", "rs_postureDelay": "1500", "rs_breakPosture": "0",
                "rs_botSkill": "1"},
               {"rs_hudTiming": "1"}),
    "hardcore": ("Hardcore: perfeito em 100 ms, postura recupera devagar, golpe decisivo +75%, bots Mestre.",
                 {"rs_pbWindow": "100", "rs_blockNormalMax": "1500", "rs_postureDecay": "1", "rs_postureDelay": "3500",
                  "rs_breakDamageBonus": "75", "rs_pbMashLock": "500", "rs_botSkill": "3"},
                 {"rs_hudTiming": "0"}),
}

for key, (msg, over, client) in PRESETS.items():
    for k in over:
        assert any(k == n for n, _ in rules), k
    lines = [f"// RESOLVE - preset {key} (gerado por resolve-assets/gen_presets.py)",
             "// Uso no console: exec resolve_" + key + ".cfg  (vale no servidor; no seu proprio jogo, na hora)"]
    for n, v in rules:
        lines.append(f'set {n} "{over.get(n, v)}"')
    for n, v in client.items():
        lines.append(f'seta {n} "{v}"')
    # o menu novo mostra qual preset foi usado por último
    lines.append(f'seta ui_rsPreset "{ {"treino": 1, "padrao": 2, "hardcore": 3}[key] }"')
    lines.append(f'echo "^3RESOLVE^7 {msg}"')
    path = os.path.join(here, "pk3", f"resolve_{key}.cfg")
    with open(path, "w", encoding="ascii", newline="\r\n") as f:
        f.write("\n".join(lines) + "\n")
    print(path)

# RESOLVE 1.0.4: presets de câmera em 3ª pessoa (/rs_cam <nome> ou o menu de câmera)
CAM = ["cg_thirdPersonRange", "cg_thirdPersonVertOffset", "cg_thirdPersonHorzOffset", "cg_thirdPersonAngle",
       "cg_thirdPersonPitchOffset", "cg_thirdPersonCameraDamp", "cg_thirdPersonTargetDamp", "cg_smoothCamera"]
CAM_PRESETS = {
    "padrao":     (1, "Camera padrao do JKA.",                       ["80", "16", "0", "0", "0", "0.3", "0.5", "0"]),
    "ombro":      (2, "Camera de ombro: perto e de lado.",           ["65", "6", "22", "0", "0", "0.35", "0.6", "1"]),
    "cinematica": (3, "Camera cinematica: mais longe e mais suave.", ["120", "8", "14", "0", "4", "0.15", "0.35", "1"]),
    "duelo":      (4, "Camera de duelo: alta, ve o adversario todo.", ["105", "22", "0", "0", "8", "0.4", "0.65", "1"]),
}
for key, (num, msg, vals) in CAM_PRESETS.items():
    lines = [f"// RESOLVE - camera {key} (gerado por resolve-assets/gen_presets.py)",
             f"// Uso no console: rs_cam {key}  (ou exec resolve_cam_{key}.cfg). O servidor limita distancia e ombro."]
    for n, v in zip(CAM, vals):
        lines.append(f'seta {n} "{v}"')
    lines.append(f'seta ui_rsCamPreset "{num}"')
    lines.append(f'echo "^3RESOLVE^7 {msg}"')
    path = os.path.join(here, "pk3", f"resolve_cam_{key}.cfg")
    with open(path, "w", encoding="ascii", newline="\r\n") as f:
        f.write("\n".join(lines) + "\n")
    print(path)
