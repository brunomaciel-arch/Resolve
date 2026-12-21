"""
RESOLVE — gera resolve-assets/pk3/ui/jamp/resolve.menu (menu de opções do mod).

Escrever o .menu à mão é fácil de errar (posições, chaves, aspas); este
gerador monta as linhas e colunas. Rodar: python3 resolve-assets/gen_menu.py
O arquivo gerado vai no pk3 e é conferido por tests/resolve/menu_check.py.
Textos sem acento: as fontes do JKA não têm todos os caracteres.
"""
import os

OUT = os.path.join(os.path.dirname(__file__), "pk3", "ui", "jamp", "resolve.menu")

FORE = "0.95 0.96 0.98 1"
CYAN = "0.25 0.88 1 1"
AMBER = "1 0.69 0.13 1"
DIM = "0.95 0.96 0.98 0.45"
SOUND = 'play "sound/interface/button1.wav" ;'

items = []


def item(**kv):
    items.append(kv)


def header(name, text, x, y):
    item(name=name, type="ITEM_TYPE_TEXT", rect=f"{x} {y} 290 18", text=text, font=2, textscale=0.75,
         textalign="ITEM_ALIGN_LEFT", textalignx=0, textaligny=0, forecolor=CYAN, decoration=True)
    item(name=name + "_line", type="ITEM_TYPE_TEXT", rect=f"{x} {y + 19} 290 1", style="WINDOW_STYLE_FILLED",
         backcolor="0.25 0.88 1 0.45", decoration=True)


def multi(name, text, cvar, options, x, y, desc):
    lst = " ".join(f'"{label}" {value}' for label, value in options)
    item(name=name, type="ITEM_TYPE_MULTI", rect=f"{x} {y} 290 18", text=text, cvarFloatList=lst, cvar=cvar,
         font=2, textscale=0.6, textalign="ITEM_ALIGN_RIGHT", textalignx=150, textaligny=0, forecolor=FORE,
         desctext=desc, action=SOUND)


def onoff(name, text, cvar, x, y, desc):
    multi(name, text, cvar, [("Ligado", 1), ("Desligado", 0)], x, y, desc)


def bind(name, text, command, x, y, desc):
    item(name=name, type="ITEM_TYPE_BIND", rect=f"{x} {y} 290 18", text=text, cvar=command, font=2,
         textscale=0.6, textalign="ITEM_ALIGN_RIGHT", textalignx=150, textaligny=0, forecolor=FORE, desctext=desc)


def slider(name, text, cvar, default, lo, hi, x, y, desc):
    item(name=name, type="ITEM_TYPE_SLIDER", rect=f"{x} {y} 290 18", text=text, cvarFloat=f'"{cvar}" {default} {lo} {hi}',
         font=2, textscale=0.6, textalign="ITEM_ALIGN_RIGHT", textalignx=150, textaligny=0, forecolor=FORE,
         desctext=desc)


def button(name, text, x, y, w, action, desc, color=AMBER):
    item(name=name, type="ITEM_TYPE_BUTTON", rect=f"{x} {y} {w} 20", text=text, font=2, textscale=0.6,
         textalign="ITEM_ALIGN_CENTER", textalignx=w // 2, textaligny=1, forecolor=color,
         style="WINDOW_STYLE_FILLED", backcolor="0.04 0.06 0.08 0.9", border=1, bordersize=1,
         bordercolor="0.25 0.88 1 0.5", desctext=desc, action=SOUND + " " + action)


# ---------------------------------------------------------------- conteúdo
item(name="fundo", type="ITEM_TYPE_TEXT", rect="0 0 640 480", style="WINDOW_STYLE_FILLED",
     backcolor="0.043 0.059 0.078 0.94", decoration=True)
item(name="titulo", type="ITEM_TYPE_TEXT", rect="0 14 640 30", text="RESOLVE", font=3, textscale=1.1,
     textalign="ITEM_ALIGN_CENTER", textalignx=320, textaligny=0, forecolor=FORE, decoration=True)
item(name="subtitulo", type="ITEM_TYPE_TEXT", rect="0 46 640 16", text="opcoes do combate de sabre", font=2,
     textscale=0.55, textalign="ITEM_ALIGN_CENTER", textalignx=320, textaligny=0, forecolor=DIM, decoration=True)

L, R = 20, 330

# coluna da esquerda: controles e tela
y = 76
header("h_controles", "CONTROLES", L, y)
y += 26
bind("b_bloqueio", "Bloquear (segure):", "+rs_block", L, y,
     "Segure para erguer a guarda. Soltar no meio da aparada libera o ataque na hora.")
y += 20
bind("b_alt", "Ataque alternativo:", "+altattack", L, y,
     "Arremesso do sabre. No estilo bastao, com uma direcao, e o chute.")
y += 20
bind("b_finta", "Finta / ligar sabre:", "weapon 1", L, y,
     "No comeco do golpe (ate 0,6 s), cancela o ataque. Fora dele, liga e desliga o sabre.")
y += 20
bind("b_menu", "Este menu:", "rs_menu", L, y, "Tecla para abrir este menu dentro do jogo.")
y += 20
bind("b_photo", "Photo mode:", "rs_photo", L, y, "Camera livre para fotos e videos sem a interface (1.0.4).")

y += 30
header("h_tela", "TELA", L, y)
y += 28
button("t_desktop", "Resolucao da area de trabalho", L, y, 290, 'exec "rs_tela" ;',
       "Tela cheia no tamanho da sua area de trabalho (ex.: 1920x1080). Reinicia o video.")
y += 26
button("t_janela", "Janela sem borda", L, y, 290, 'exec "rs_tela janela" ;',
       "Janela do tamanho da tela, sem trocar o modo de video. Costuma ficar mais nitido.")
y += 26
button("t_nitida", "Imagem nitida (texturas no maximo)", L, y, 290, 'exec "rs_tela nitida" ;',
       "Texturas, filtro e detalhe no maximo, antisserrilhado 4x. Reinicia o video.")

# coluna da direita: HUD
y = 76
header("h_hud", "HUD", R, y)
y += 26
multi("m_estilo", "Estilo da HUD:", "rs_hudStyle",
      [("Resolve", 1), ("Resolve, postura no centro", 2), ("JKA, postura no centro", 0)], R, y,
      "Resolve: vida, escudo, Forca e postura no canto, como no Fallen Order. JKA: a HUD original.")
y += 20
onoff("m_anel", "Anel de guarda:", "rs_hudRing", R, y,
      "Anel em volta da mira enquanto segura o bloqueio: branco = perfeito, ciano = normal, vermelho = ruim.")
y += 20
onoff("m_postura", "Barra de postura:", "rs_hudPosture", R, y, "A sua barra de postura.")
y += 20
onoff("m_inimigo", "Postura dos outros:", "rs_hudEnemy", R, y,
      "Barra pequena de postura sobre a cabeca dos adversarios.")
y += 20
onoff("m_texto", "Etiquetas:", "rs_hudText", R, y, "PERFEITO, BLOQUEIO +15, RUIM +40 abaixo da mira.")
y += 20
onoff("m_flash", "Flash na borda:", "rs_hudFlash", R, y, "Borda da tela pisca no perfeito e na postura quebrada.")
y += 20
onoff("m_treino", "Modo treino:", "rs_hudTiming", R, y,
      "Mostra o tempo exato de cada bloqueio e os ultimos 10 em quadradinhos.")
y += 20
onoff("m_dalt", "Modo daltonico:", "rs_hudColorblind", R, y, "Padroes no lugar das cores.")
y += 20
slider("s_escala", "Tamanho:", "rs_hudScale", 1, 0.5, 2, R, y, "Tamanho de todos os elementos da HUD do Resolve.")
y += 20
slider("s_chat", "Tamanho do chat:", "rs_hudChatScale", 1, 0.5, 2, R, y, "Tamanho do texto do chat.")

# embaixo: regras do servidor e bots
y = 330
header("h_regras", "REGRAS DO COMBATE (servidor)", L, y)
item(name="h_regras_line2", type="ITEM_TYPE_TEXT", rect=f"{R} {y + 19} 290 1", style="WINDOW_STYLE_FILLED",
     backcolor="0.25 0.88 1 0.45", decoration=True)
y += 28
button("p_padrao", "Padrao", L, y, 92, 'exec "exec resolve_padrao.cfg" ;',
       "Volta todas as regras ao valor padrao (perfeito em 150 ms).")
button("p_treino", "Treino", L + 99, y, 92, 'exec "exec resolve_treino.cfg" ;',
       "Janela do perfeito maior (250 ms), postura recupera mais rapido e o modo treino ligado.")
button("p_hard", "Hardcore", L + 198, y, 92, 'exec "exec resolve_hardcore.cfg" ;',
       "Janela do perfeito menor (100 ms), postura recupera mais devagar e o golpe decisivo doi mais.")
multi("m_bots", "Bots:", "rs_botSkill",
      [("Nivel do /addbot", 0), ("Aprendiz", 1), ("Cavaleiro", 2), ("Mestre", 3), ("Grao-Mestre", 4)], R, y,
      "Dificuldade dos bots. Nivel do /addbot: 1-2 Aprendiz, 3 Cavaleiro, 4 Mestre, 5 Grao-Mestre.")
y += 24
item(name="aviso_regras", type="ITEM_TYPE_TEXT", rect=f"{L} {y} 600 14",
     text="As regras valem para o servidor: no seu proprio jogo (criar partida), mudam na hora.",
     font=2, textscale=0.5, textalign="ITEM_ALIGN_LEFT", textalignx=0, textaligny=0, forecolor=DIM, decoration=True)

button("fechar", "Fechar", 270, 444, 100, 'uiScript rs_close ;', "Fecha este menu.", color=FORE)


# ---------------------------------------------------------------- escrita
ORDER = ["name", "group", "type", "rect", "style", "backcolor", "border", "bordersize", "bordercolor", "text",
         "font", "textscale", "textalign", "textalignx", "textaligny", "forecolor", "cvar", "cvarFloat",
         "cvarFloatList", "desctext", "decoration", "action"]


# números no lugar dos nomes de codemp/ui/menudef.h: o menu também é lido fora
# do UI_LoadMenus (sem os defines globais), pelo /rs_menu
DEFS = {"ITEM_TYPE_TEXT": 0, "ITEM_TYPE_BUTTON": 1, "ITEM_TYPE_SLIDER": 10, "ITEM_TYPE_MULTI": 12,
        "ITEM_TYPE_BIND": 13, "ITEM_ALIGN_LEFT": 0, "ITEM_ALIGN_CENTER": 1, "ITEM_ALIGN_RIGHT": 2,
        "WINDOW_STYLE_FILLED": 1}


def num(v):
    return f"{DEFS[v]}\t// {v}" if isinstance(v, str) and v in DEFS else v


def emit(kv):
    out = ["\t\titemDef", "\t\t{"]
    for key in ORDER:
        if key not in kv:
            continue
        v = kv[key]
        if key == "decoration":
            out.append("\t\t\tdecoration")
        elif key == "action":
            out.append(f"\t\t\taction {{ {v} }}")
        elif key == "cvarFloatList":
            out.append(f"\t\t\tcvarFloatList {{ {v} }}")
        elif key in ("name", "text", "cvar", "desctext"):
            out.append(f'\t\t\t{key} "{v}"')
        else:
            out.append(f"\t\t\t{key} {num(v)}")
    out.append("\t\t\tvisible 1")
    out.append("\t\t}")
    return "\n".join(out)


head = """// RESOLVE - menu de opcoes do mod (gerado por resolve-assets/gen_menu.py; nao editar a mao)
// Abrir: /rs_menu (no menu principal ou no jogo), ou a tecla escolhida em "Este menu".
{
\tmenuDef
\t{
\t\tname "resolve"
\t\tfullScreen 1
\t\trect 0 0 640 480
\t\tvisible 1
\t\tfocusColor 1 0.69 0.13 1
\t\tdescX 320
\t\tdescY 420
\t\tdescScale 0.55
\t\tdescColor 0.95 0.96 0.98 0.8
\t\tdescAlignment 1
\t\tonOpen { setfocus m_estilo ; }
\t\tonESC { play "sound/interface/esc.wav" ; uiScript rs_close ; }
"""
body = "\n\n".join(emit(i) for i in items)
os.makedirs(os.path.dirname(OUT), exist_ok=True)
with open(OUT, "w", encoding="ascii", newline="\r\n") as f:
    f.write(head + "\n" + body + "\n\t}\n}\n")
print(OUT)
