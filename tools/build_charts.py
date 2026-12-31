"""Draws the charts of the READMEs and of the release: docs/img/1.0/*.svg, three languages, light and dark.
Run: python tools/build_charts.py. Every number comes from a recorded run (see the captions)."""
from pathlib import Path

from build_site import BUILDS, num

OUT = Path(__file__).resolve().parent.parent / 'docs/img/1.0'
CODES = {'en': 'en', 'pt': 'pt-BR', 'es': 'es'}
THEMES = {'light': dict(ink='#1f2328', soft='#59636e', grid='#d1d9e0', new='#5a8a00', low='#2f7fd6', old='#9aa3ad'),
          'dark': dict(ink='#f0f6fc', soft='#9198a1', grid='#3d444d', new='#7da300', low='#4a90e2', old='#6e7681')}
X0, WIDTH = 190, 420  # where the bars start and how long the longest one is


def w(pt, en, es):
    return {'pt': pt, 'en': en, 'es': es}


HIGH, LOWER = w('quanto maior, melhor', 'higher is better', 'cuanto más alto, mejor'), w('quanto menor, melhor', 'lower is better', 'cuanto más bajo, mejor')
BEFORE, AFTER = w('Antes', 'Before', 'Antes'), w('Depois', 'After', 'Después')
AVG, LOW = w('Média', 'Average', 'Media'), w('1% piores', '1% low', '1% peores')

# (title, caption, panels); panel: (heading, direction, unit, [(label, value or (low, high), color)])
CHARTS = {
 'ally': (w('ROG Ally a 20 W: FPS na luta', 'ROG Ally at 20 W: FPS in fights', 'ROG Ally a 20 W: FPS en la pelea'),
  w('Ryzen Z1 Extreme, CachyOS · gráficos no alto, sem limite de FPS · 253 s em 1080p e 626 s em 720p', 'Ryzen Z1 Extreme, CachyOS · high graphics, no frame limit · 253 s at 1080p and 626 s at 720p', 'Ryzen Z1 Extreme, CachyOS · gráficos en alto, sin límite de FPS · 253 s en 1080p y 626 s en 720p'),
  [(w('720p', '720p', '720p'), HIGH, 'FPS', [(AVG, 91.6, 'new'), (LOW, 58.8, 'low')], 91.6),
   (w('1080p', '1080p', '1080p'), HIGH, 'FPS', [(AVG, 69.2, 'new'), (LOW, 48.6, 'low')], 91.6)]),
 'ally-builds': (w('ROG Ally a 20 W: o mesmo peso de cena, um dia depois', 'ROG Ally at 20 W: scenes of the same weight, one day later', 'ROG Ally a 20 W: escenas del mismo peso, un día después'),
  w('Builds 116 e 123 · 1080p, gráficos no alto · FPS médio por desenhos em cada quadro', 'Builds 116 and 123 · 1080p, high graphics · average FPS by draws in each frame', 'Builds 116 y 123 · 1080p, gráficos en alto · FPS medios por dibujos en cada cuadro'),
  [(w(n.replace('–', 'a') + ' desenhos', n.replace('–', 'to') + ' draws', n.replace('–', 'a') + ' dibujos'), HIGH, 'FPS', [(w('Build 116', 'Build 116', 'Build 116'), a, 'old'), (w('Build 123', 'Build 123', 'Build 123'), b, 'new')], 73.9) for n, a, b in BUILDS]),
 'pc': (w('No PC: cada correção, antes e depois', 'On the PC: each fix, before and after', 'En el PC: cada corrección, antes y después'),
  w('Ryzen 7 5700X, RTX 5060 Ti, Windows 11 · cada painel é uma medição própria', 'Ryzen 7 5700X, RTX 5060 Ti, Windows 11 · each panel is a measurement of its own', 'Ryzen 7 5700X, RTX 5060 Ti, Windows 11 · cada panel es una medición propia'),
  [(w('Cópias do jogo sem parar o quadro: média', 'Game copies without stopping the frame: average', 'Copias del juego sin parar el cuadro: media'), HIGH, 'FPS', [(BEFORE, 113.7, 'old'), (AFTER, 143.8, 'new')], None),
   (w('Cópias do jogo sem parar o quadro: 1% piores', 'Game copies without stopping the frame: 1% low', 'Copias del juego sin parar el cuadro: 1% peores'), HIGH, 'FPS', [(BEFORE, 62.6, 'old'), (AFTER, 82.1, 'new')], None),
   (w('Thread de desenhos espera só o necessário, 720p', 'Draw thread waits only for what it needs, 720p', 'El hilo de dibujos espera solo lo necesario, 720p'), HIGH, 'FPS', [(BEFORE, 160.2, 'old'), (AFTER, 191.7, 'new')], None),
   (w('Travada na primeira luta, sem cache', 'Freeze in the first fight, empty cache', 'Parón en la primera pelea, sin caché'), LOWER, 'ms', [(BEFORE, (1534, 1638), 'old'), (AFTER, (64, 191), 'new')], None),
   (w('Troca de lutador na seleção', 'Changing the fighter in the selection', 'Cambio de luchador en la selección'), LOWER, 'ms', [(BEFORE, 865, 'old'), (AFTER, 398, 'new')], None)]),
}


def value(v, unit, lang):
    d = 1 if unit == 'FPS' else 0
    return (f'{num(v[0], d, lang)} – {num(v[1], d, lang)}' if isinstance(v, tuple) else num(v, d, lang)) + ' ' + unit


def draw(name, lang, theme):
    title, caption, panels = CHARTS[name]
    c, y, out = THEMES[theme], 82, []
    peak = lambda v: v[1] if isinstance(v, tuple) else v
    for head, way, unit, bars, top in panels:
        top = top or max(peak(v) for _, v, _ in bars)
        out += [f'<text class="p" x="0" y="{y}">{head[lang]} <tspan class="s">· {way[lang]}</tspan></text>',
                f'<line x1="{X0}" y1="{y + 8}" x2="{X0}" y2="{y + 12 + 28 * len(bars)}" stroke="{c["grid"]}"/>']
        first = peak(bars[0][1])
        for i, (label, v, color) in enumerate(bars):
            by, length = y + 12 + 28 * i, max(6, peak(v) / top * WIDTH)
            gain = ''
            if i and bars[0][2] == 'old' and not isinstance(v, tuple):
                gain = f'<tspan class="s" dx="8">{num((v / first - 1) * 100, 0, lang) if v < first else "+" + num((v / first - 1) * 100, 0, lang)}%</tspan>'
            out += [f'<text class="l" x="{X0 - 10}" y="{by + 15}" text-anchor="end">{label[lang]}</text>',
                    f'<path d="M{X0},{by} h{length - 4:.1f} a4,4 0 0 1 4,4 v14 a4,4 0 0 1 -4,4 h-{length - 4:.1f} z" fill="{c[color]}"/>',
                    f'<text class="v" x="{X0 + length + 10:.1f}" y="{by + 15}">{value(v, unit, lang)}{gain}</text>']
        y += 46 + 28 * len(bars)
    font = '-apple-system,Segoe UI,Helvetica,Arial,sans-serif'
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="760" height="{y - 22}" viewBox="0 0 760 {y - 22}" role="img" aria-labelledby="t d"><title id="t">{title[lang]}</title><desc id="d">{caption[lang]}</desc>'
            f'<style>text{{font-family:{font};fill:{c["ink"]}}}.t{{font-size:17px;font-weight:600}}.s{{font-size:12px;font-weight:400;fill:{c["soft"]}}}.p{{font-size:13px;font-weight:600}}.l{{font-size:13px}}.v{{font-size:12px;font-weight:600}}</style>\n'
            f'<text class="t" x="0" y="22">{title[lang]}</text>\n<text class="s" x="0" y="42">{caption[lang]}</text>\n' + '\n'.join(out) + '\n</svg>\n')


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    for name in CHARTS:
        for lang, code in CODES.items():
            for theme in THEMES:
                (OUT / f'{name}.{code}.{theme}.svg').write_text(draw(name, lang, theme), encoding='utf8', newline='\n')
