/*
## v3.0.0 (Claude Opus 5.6 - Max) - 23/12/2026
- **Corrigido:** a bola às vezes entrava no tijolo e gastava os dois golpes do tijolo reforçado numa batida só; a velocidade do jogo dependia da taxa de quadros; ao perder uma vida, a bola nova já saía voando.
- **Adicionado:** modo em pé; 8 itens que caem dos tijolos; minas, baús e pedras; combo, bônus de tempo e vida extra; tubarão chefão na fase 10; pausa; recorde e fases liberadas gravados no cartão; música, vibração, controle por inclinação e demonstração automática.
- **Alterado:** gráficos em pixels coloridos no lugar do modo texto; as 10 fases refeitas em 10x7 tijolos, com os mesmos nomes; a raquete virou um peixe, mais larga e com aceleração, que também segue o dedo; o X virou botão de pausa.
*/
/*
 * FISHNOID - Criado por: wmo586 & Gemini (Google AI) - 22/11/2026
 * Atualizacao v3.0.0 por: wmo586 & Claude IA - 23/12/2026
 * Atualizacao v2.1 por: wmo586 & Claude IA - 25/11/2026
 *
 * v2.1 - controle Bluetooth detectado sozinho (direcional ou analogico move,
 *        A ou Start comeca, B sai no titulo); o toque continua funcionando.
 * v2.0 - tijolos mais altos (altura calculada pelo tamanho da tela, ocupando
 *        ~metade da arena) e setas desenhadas em pontos nos botoes laterais.
 * v1.9 - correcao real da colisao nas paredes e teto.
 *
 * COMO JOGAR
 *   toque    segure as setas da tela, ou arraste o dedo na arena;
 *            um toque curto na arena lanca a bola
 *   teclado  setas ou A/D movem, ENTER ou espaco lanca, P pausa, S troca o som
 *   controle direcional ou analogico move, A lanca, Start pausa, B volta
 *
 * PARA CRIAR FASES: edite stage_layouts, logo abaixo. Cada fase sao 7 linhas de
 * 10 letras, e a legenda das letras esta ali em cima dela.
 */
#define LAP_TARGET_API_25       /* o .lap abre em qualquer firmware com API 2.5 ou mais nova */
#include "lakeshark_app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ---- controle Bluetooth (API 2.5): procurado sozinho a cada segundo ---- */
static struct { bool on; float lx; int dx; uint32_t btn, prev, dev, scan; } PAD;
#define PB_A     (1u << 0)
#define PB_B     (1u << 1)
#define PB_START ((1u << 9) | (1u << 11))
static void pad_poll(void)
{
    PAD.prev = PAD.btn;
#if defined(LAP_API_25)
    if (!PAD.dev && lap_millis() - PAD.scan > 1000) {
        PAD.scan = lap_millis();
        lap_input_device_t dv[LAP_INPUT_DEVICES_MAX];
        memset(dv, 0, sizeof dv);
        for (int i = 0; i < LAP_INPUT_DEVICES_MAX; i++) { dv[i].size = sizeof dv[i]; dv[i].version = 1; }
        int n = lap_input_devices(dv, LAP_INPUT_DEVICES_MAX);
        for (int i = 0; i < n; i++)
            if (dv[i].connected && (dv[i].classes & LAP_DEVICE_GAMEPAD)) { PAD.dev = dv[i].id; break; }
    }
    if (PAD.dev) {
        lap_input_device_state_t st;
        memset(&st, 0, sizeof st);
        st.size = sizeof st;
        st.version = 1;
        if (lap_input_device_state(PAD.dev, &st, sizeof st) >= 0 && st.connected) {
            const bool was = PAD.on;
            const float lx = st.axes[0] / 32767.0f;
            PAD.on = true;
            PAD.lx = fabsf(lx) < 0.2f ? 0.0f : lx;
            PAD.dx = st.dpad_x;
            PAD.btn = st.gamepad_buttons;
            if (!was) PAD.prev = PAD.btn;
            return;
        }
        PAD.dev = 0;
    }
#endif
    PAD.on = false; PAD.btn = 0; PAD.dx = 0; PAD.lx = 0;
}
static bool pad_hit(uint32_t m) { return (PAD.btn & m) && !(PAD.prev & m); }

/* ------------------------------------------------------------------ */
/* Regras do jogo                                                     */
/* ------------------------------------------------------------------ */

#define BRICK_ROWS   7
#define BRICK_COLS   10
#define MAX_STAGES   10
#define BOSS_STAGE   10     /* na ultima fase quem manda e o tubarao */
#define START_LIVES  3
#define MAX_LIVES    6
#define EXTRA_LIFE   5000   /* uma vida a cada tantos pontos */

#define BALL_R       3.2f
#define PADDLE_H     8
#define MAX_BALLS    6
#define MAX_ITEMS    4
#define MAX_SHOTS    8
#define MAX_PARTS    64
#define MAX_POPS     6
#define MAX_RINGS    6
#define MAX_BLASTS   12
#define TRAIL_LEN    5
#define BOSS_HP      24

enum {
    STATE_TITLE = 0,
    STATE_READY,            /* bola presa na raquete, esperando o lancamento */
    STATE_PLAYING,
    STATE_LOST,             /* perdeu uma vida */
    STATE_CLEAR,            /* fase concluida */
    STATE_GAMEOVER,
    STATE_VICTORY
};

/* Itens que caem dos tijolos */
enum { IT_WIDE = 0, IT_MULTI, IT_HARPOON, IT_STICKY, IT_SLOW, IT_NET, IT_LIFE, IT_HOOK, IT_COUNT };

/* Matrizes de chars (sem ponteiros) para nao exigir relocacao no .lap.
   O texto do jogo aceita acentos: o arquivo deve ficar em UTF-8. */
static const char item_names[IT_COUNT][20] = {
    "RAQUETE LARGA", "CARDUME", "ARPÃO", "GRUDA", "MARÉ LENTA", "REDE", "VIDA EXTRA", "ANZOL!"
};
static const char item_help[IT_COUNT][32] = {
    "PEIXE MAIS COMPRIDO", "CADA BOLA VIRA TRÊS", "DISPARA SOZINHO", "A BOLA COLA NO PEIXE",
    "BOLA MAIS DEVAGAR", "SALVA UMA BOLA PERDIDA", "GANHA UM PEIXINHO", "CUIDADO: ENCOLHE O PEIXE"
};
static const uint32_t item_color[IT_COUNT] = {
    0x4CD97B, 0x3DD6E8, 0xFF5A5F, 0x9BE15D, 0x5B8CFF, 0xFFD93D, 0xFF6FB5, 0x9A5BD6
};
/* chance de cada item sair (soma 100) */
static const uint8_t item_odds[IT_COUNT] = { 18, 17, 14, 10, 12, 12, 3, 14 };
static const uint8_t item_icon[IT_COUNT][7] = {      /* 7x7, bit 6 = coluna da esquerda */
    {0x00, 0x22, 0x63, 0x7F, 0x63, 0x22, 0x00},
    {0x08, 0x1C, 0x08, 0x22, 0x77, 0x22, 0x00},
    {0x08, 0x1C, 0x3E, 0x08, 0x08, 0x08, 0x08},
    {0x63, 0x63, 0x63, 0x63, 0x77, 0x3E, 0x1C},
    {0x7F, 0x22, 0x14, 0x08, 0x14, 0x3E, 0x7F},
    {0x55, 0x2A, 0x55, 0x2A, 0x55, 0x2A, 0x55},
    {0x36, 0x7F, 0x7F, 0x7F, 0x3E, 0x1C, 0x08},
    {0x0C, 0x0C, 0x08, 0x08, 0x48, 0x68, 0x30}
};

static const char stage_names[MAX_STAGES][16] = {
    "CLÁSSICA", "XADREZ", "ONDAS", "PIRÂMIDE", "CARDUME",
    "FORTALEZA", "PILARES", "TÚNEL", "RECIFE", "DESAFIO FINAL"
};
static const uint16_t stage_depth[MAX_STAGES] = { 10, 25, 40, 80, 150, 300, 600, 1000, 2000, 4000 };

/* '.' vazio | R O Y G C B P W = tijolo da cor (1 golpe) | '2' prata (2 golpes)
   '3' bau (3 golpes, sempre solta item) | '#' pedra (so explosao quebra)
   '*' mina (explode os vizinhos) */
static const char stage_layouts[MAX_STAGES][BRICK_ROWS][BRICK_COLS + 1] = {
    /* Fase 1: Classica */
    { "..........", "RRRRRRRRRR", "YYYY33YYYY", "GGGGGGGGGG", "CCCCCCCCCC", "..........", ".........." },
    /* Fase 2: Xadrez */
    { "C.C.C.C.C.", ".P.P.P.P.P", "C.C.*.C.C.", ".P.P.P.P.P", "C.C.C.*.C.", ".P.P.P.P.P", ".........." },
    /* Fase 3: Ondas */
    { ".WW....WW.", "WCCW..WCCW", "CBBCWWCBBC", "B..BCCB..B", ".WW.*B.WW.", "WCCW..WCCW", "C*.CWWC.*C" },
    /* Fase 4: Piramide invertida */
    { "YYYYYYYYYY", "OOO*OO*OOO", ".RRRRRRRR.", "..PPPPPP..", "...2332...", "....22....", ".........." },
    /* Fase 5: Cardume */
    { "O.OO..YY.Y", ".OOWOYWYY.", "O.OO..YY.Y", "..........", "G.GG..PP.P", ".GGWGPWPP.", "G.GG..PP.P" },
    /* Fase 6: Fortaleza */
    { "2.2.22.2.2", "RRRRRRRRRR", "R.*YYYY*.R", "R.#Y33Y#.R", "R..YYYY..R", "R........R", "2R*....*R2" },
    /* Fase 7: Pilares */
    { "#.2.#.2.#.", "R.O.Y.G.C.", "R.O.3.G.C.", "R.O.Y.G.C.", "R.*.Y.*.C.", "R.O.Y.G.C.", "2.2.2.2.2." },
    /* Fase 8: Tunel */
    { "BBBB33BBBB", "CCCCCCCCCC", "#*#....#*#", "PPP....PPP", "PPP....PPP", "#*#....#*#", ".........." },
    /* Fase 9: Recife de coral */
    { "P.PR..RO.O", "P.PRR.ROO.", "PPP.RRR.OO", ".P..3R..O.", ".P*.R..*O.", "GGGGGGGGGG", "2#22**22#2" },
    /* Fase 10: Desafio Final (o tubarao nada nas linhas de cima) */
    { "..........", "..........", "..........", "..........", "..........", "2#.2**2.#2", "..2....2.." }
};

/* ------------------------------------------------------------------ */
/* Utilidades                                                         */
/* ------------------------------------------------------------------ */

#define PI_F 3.14159265f

static uint32_t rng = 1;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static int irnd(int n) { return n > 0 ? (int)(rnd() % (uint32_t)n) : 0; }
static float frnd(float a, float b) { return a + (b - a) * (float)(rnd() & 0xFFFF) / 65535.0f; }
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }

/* Cosseno a partir do seno: pedir sinf e cosf do mesmo angulo pode fazer o compilador
   juntar os dois em sincosf ou cexpf, que o firmware nao oferece aos aplicativos. */
static float cosine(float a) { return sinf(a + PI_F * 0.5f); }

/* Seno em tabela (256 passos por volta): serve ao cenario e ao som */
static int16_t sin_tab[256];
static int isin(int a) { return sin_tab[a & 255]; }

/* 2 elevado a (n / 12): a razao entre duas notas a n semitons. Em tabela porque o
   compilador pode trocar powf(2, x) por exp2f, que o firmware nao oferece. */
static float semitones(int n)
{
    static const float k[12] = { 1, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.334840f, 1.414214f, 1.498307f, 1.587401f, 1.681793f, 1.781797f, 1.887749f };
    float f = 1;
    while (n < 0) { n += 12; f *= 0.5f; }
    while (n >= 12) { n -= 12; f *= 2; }
    return f * k[n];
}

/* Posicao de um caractere num texto, ou -1. Nao usar strchr: em texto constante o
   compilador pode trocar por memchr, que o firmware nao oferece aos aplicativos. */
static int find_char(const char *s, char ch)
{
    for (int i = 0; s[i]; i++) if (s[i] == ch) return i;
    return -1;
}

/* ------------------------------------------------------------------ */
/* Desenho em pixels                                                  */
/*                                                                    */
/* O quadro e uma imagem RGB565 de ate 64 mil pixels, que o firmware  */
/* estica para a tela. Ate esse tamanho ele so reenvia as celulas que */
/* mudaram, por isso o fundo fica parado e so o que se mexe custa.    */
/* ------------------------------------------------------------------ */

#define MAX_PX 65000.0f         /* o limite e 65536; sobra para o arredondamento */
#define MAX_W  1024

static uint16_t *fb, *bg, *scene;       /* quadro, cenario com tijolos, cenario limpo */
static uint16_t *cv;                    /* onde as funcoes abaixo desenham */
static int W, H;                        /* tamanho do quadro */
static int cx0, cy0, cx1, cy1;          /* recorte */
static float cov[MAX_W + 2];            /* cobertura de uma linha, para bordas suaves */

static void clip(int x0, int y0, int x1, int y1)
{
    cx0 = x0 < 0 ? 0 : x0; cy0 = y0 < 0 ? 0 : y0;
    cx1 = x1 > W ? W : x1; cy1 = y1 > H ? H : y1;
}
static void clip_all(void) { clip(0, 0, W, H); }

/* Cores sao escritas em 0xRRGGBB e viram RGB565 na hora de pintar */
static inline uint16_t c565(uint32_t c)
{
    return (uint16_t)(((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F));
}
static uint32_t lerp24(uint32_t a, uint32_t b, float t)
{
    if (t <= 0) return a;
    if (t >= 1) return b;
    const int k = (int)(t * 256);
    const int r = (int)(a >> 16 & 255) + ((((int)(b >> 16 & 255) - (int)(a >> 16 & 255)) * k) >> 8);
    const int g = (int)(a >> 8 & 255) + ((((int)(b >> 8 & 255) - (int)(a >> 8 & 255)) * k) >> 8);
    const int l = (int)(a & 255) + ((((int)(b & 255) - (int)(a & 255)) * k) >> 8);
    return (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)l;
}
/* Mistura s sobre d; a vai de 0 a 32 */
static inline uint16_t mix(uint16_t d, uint16_t s, unsigned a)
{
    uint32_t dd = (d | (uint32_t)d << 16) & 0x07E0F81Fu;
    const uint32_t ss = (s | (uint32_t)s << 16) & 0x07E0F81Fu;
    dd = (dd + (((ss - dd) * a) >> 5)) & 0x07E0F81Fu;
    return (uint16_t)(dd | dd >> 16);
}
/* x e y ja dentro do recorte */
static inline void put(int x, int y, uint16_t c, float al)
{
    uint16_t *p = cv + y * W + x;
    const int a = (int)(al * 32 + 0.5f);
    if (a >= 32) *p = c;
    else if (a > 0) *p = mix(*p, c, (unsigned)a);
}
static void pset(int x, int y, uint32_t c, float al)
{
    if (x >= cx0 && x < cx1 && y >= cy0 && y < cy1) put(x, y, c565(c), al);
}
static void fill(int x, int y, int w, int h, uint16_t k, float al)
{
    const int x0 = x < cx0 ? cx0 : x, y0 = y < cy0 ? cy0 : y;
    const int x1 = x + w > cx1 ? cx1 : x + w, y1 = y + h > cy1 ? cy1 : y + h;
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++) put(i, j, k, al);
}
static void rect(int x, int y, int w, int h, uint32_t c, float al) { fill(x, y, w, h, c565(c), al); }

/* Disco cheio, borda suave */
static void disc(float x, float y, float r, uint32_t c, float al)
{
    const int x0 = clampi((int)floorf(x - r - 0.5f), cx0, cx1), x1 = clampi((int)ceilf(x + r + 0.5f), cx0, cx1);
    const int y0 = clampi((int)floorf(y - r - 0.5f), cy0, cy1), y1 = clampi((int)ceilf(y + r + 0.5f), cy0, cy1);
    const uint16_t k = c565(c);
    const float in = r > 0.5f ? (r - 0.5f) * (r - 0.5f) : 0, out = (r + 0.5f) * (r + 0.5f);
    for (int j = y0; j < y1; j++) {
        const float dy = (float)j + 0.5f - y;
        for (int i = x0; i < x1; i++) {
            const float dx = (float)i + 0.5f - x, d2 = dx * dx + dy * dy;
            if (d2 >= out) continue;
            put(i, j, k, d2 <= in ? al : al * (r + 0.5f - sqrtf(d2)));
        }
    }
}
/* Anel de espessura w */
static void ring(float x, float y, float r, float w, uint32_t c, float al)
{
    const float e = r + w * 0.5f + 0.5f;
    const int x0 = clampi((int)floorf(x - e), cx0, cx1), x1 = clampi((int)ceilf(x + e), cx0, cx1);
    const int y0 = clampi((int)floorf(y - e), cy0, cy1), y1 = clampi((int)ceilf(y + e), cy0, cy1);
    const uint16_t k = c565(c);
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++) {
            const float dx = (float)i + 0.5f - x, dy = (float)j + 0.5f - y;
            const float v = w * 0.5f + 0.5f - fabsf(sqrtf(dx * dx + dy * dy) - r);
            if (v > 0) put(i, j, k, v < 1 ? al * v : al);
        }
}
/* Brilho que some do centro para fora */
static void glow(float x, float y, float r, uint32_t c, float al)
{
    const int x0 = clampi((int)floorf(x - r), cx0, cx1), x1 = clampi((int)ceilf(x + r), cx0, cx1);
    const int y0 = clampi((int)floorf(y - r), cy0, cy1), y1 = clampi((int)ceilf(y + r), cy0, cy1);
    const uint16_t k = c565(c);
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++) {
            const float dx = (float)i + 0.5f - x, dy = (float)j + 0.5f - y;
            const float v = 1 - (dx * dx + dy * dy) / (r * r);
            if (v > 0) put(i, j, k, al * v * v);
        }
}
/* Traco grosso de pontas redondas */
static void stroke(float ax, float ay, float bx, float by, float r, uint32_t c, float al)
{
    const float e = r + 1;
    const int x0 = clampi((int)floorf(fminf(ax, bx) - e), cx0, cx1), x1 = clampi((int)ceilf(fmaxf(ax, bx) + e), cx0, cx1);
    const int y0 = clampi((int)floorf(fminf(ay, by) - e), cy0, cy1), y1 = clampi((int)ceilf(fmaxf(ay, by) + e), cy0, cy1);
    const float dx = bx - ax, dy = by - ay, len = dx * dx + dy * dy;
    const uint16_t k = c565(c);
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++) {
            const float px = (float)i + 0.5f - ax, py = (float)j + 0.5f - ay;
            const float t = len > 0 ? clampf((px * dx + py * dy) / len, 0, 1) : 0;
            const float ex = px - t * dx, ey = py - t * dy;
            const float v = r + 0.5f - sqrtf(ex * ex + ey * ey);
            if (v > 0) put(i, j, k, v < 1 ? al * v : al);
        }
}
/* Retangulo de cantos redondos com degrade de cima para baixo */
static void rrect(int x, int y, int w, int h, float rad, uint32_t c0, uint32_t c1, float al)
{
    const int x0 = x < cx0 ? cx0 : x, y0 = y < cy0 ? cy0 : y;
    const int x1 = x + w > cx1 ? cx1 : x + w, y1 = y + h > cy1 ? cy1 : y + h;
    for (int j = y0; j < y1; j++) {
        const uint16_t k = c565(lerp24(c0, c1, h > 1 ? (float)(j - y) / (float)(h - 1) : 0));
        const float fy = (float)(j - y) + 0.5f;
        const float dy = fy < rad ? rad - fy : (fy > (float)h - rad ? fy - ((float)h - rad) : 0);
        for (int i = x0; i < x1; i++) {
            const float fx = (float)(i - x) + 0.5f;
            const float dx = fx < rad ? rad - fx : (fx > (float)w - rad ? fx - ((float)w - rad) : 0);
            float v = 1;
            if (dx > 0 && dy > 0) {
                v = rad + 0.5f - sqrtf(dx * dx + dy * dy);
                if (v <= 0) continue;
                if (v > 1) v = 1;
            }
            put(i, j, k, al * v);
        }
    }
}

/* Poligono cheio com bordas suaves (4 sublinhas) e degrade vertical */
static void poly(const float *p, int n, uint32_t c0, uint32_t c1, float al)
{
    float ya = 1e9f, yb = -1e9f, xa = 1e9f, xb = -1e9f;
    for (int i = 0; i < n; i++) {
        xa = fminf(xa, p[2 * i]); xb = fmaxf(xb, p[2 * i]);
        ya = fminf(ya, p[2 * i + 1]); yb = fmaxf(yb, p[2 * i + 1]);
    }
    const int x0 = clampi((int)floorf(xa), cx0, cx1), x1 = clampi((int)ceilf(xb), cx0, cx1);
    const int y0 = clampi((int)floorf(ya), cy0, cy1), y1 = clampi((int)ceilf(yb), cy0, cy1);
    if (x0 >= x1 || y0 >= y1) return;
    const float inv = yb > ya ? 1 / (yb - ya) : 0;
    for (int y = y0; y < y1; y++) {
        memset(cov + x0, 0, (size_t)(x1 - x0) * sizeof(cov[0]));
        for (int s = 0; s < 4; s++) {
            const float sy = (float)y + 0.125f + 0.25f * (float)s;
            float xs[16];
            int nx = 0;
            for (int i = 0, j = n - 1; i < n; j = i++) {
                const float ay = p[2 * j + 1], by = p[2 * i + 1];
                if ((ay <= sy) == (by <= sy) || nx == 16) continue;
                const float x = p[2 * j] + (sy - ay) * (p[2 * i] - p[2 * j]) / (by - ay);
                int k = nx++;
                while (k > 0 && xs[k - 1] > x) { xs[k] = xs[k - 1]; k--; }
                xs[k] = x;
            }
            for (int k = 0; k + 1 < nx; k += 2) {
                const float a = clampf(xs[k], (float)x0, (float)x1), b = clampf(xs[k + 1], (float)x0, (float)x1);
                const int l = (int)a, r = (int)b;
                if (l == r) { if (l < x1) cov[l] += (b - a) * 0.25f; continue; }
                cov[l] += ((float)(l + 1) - a) * 0.25f;
                for (int i = l + 1; i < r; i++) cov[i] += 0.25f;
                if (r < x1) cov[r] += (b - (float)r) * 0.25f;
            }
        }
        const uint16_t k = c565(lerp24(c0, c1, ((float)y + 0.5f - ya) * inv));
        for (int x = x0; x < x1; x++)
            if (cov[x] > 0.01f) put(x, y, k, cov[x] >= 0.99f ? al : al * cov[x]);
    }
}

/* Posicao, escala (sx negativo espelha) e rotacao de um desenho */
typedef struct { float x, y, sx, sy, c, s; } xf_t;
static xf_t xform(float x, float y, float sx, float sy, float ang)
{
    const xf_t t = { x, y, sx, sy, cosine(ang), sinf(ang) };
    return t;
}
static void xf_pt(const xf_t *t, float px, float py, float *ox, float *oy)
{
    px *= t->sx; py *= t->sy;
    *ox = t->x + px * t->c - py * t->s;
    *oy = t->y + px * t->s + py * t->c;
}
#define SHAPE_MAX 24
/* Forma de cantos vivos */
static void shape(const float *c, int n, const xf_t *t, uint32_t c0, uint32_t c1, float al)
{
    float p[2 * SHAPE_MAX];
    if (n > SHAPE_MAX) return;
    for (int i = 0; i < n; i++) xf_pt(t, c[2 * i], c[2 * i + 1], &p[2 * i], &p[2 * i + 1]);
    poly(p, n, c0, c1, al);
}
/* Forma curva: passa uma curva fechada (Catmull-Rom) pelos pontos */
static void blob(const float *c, int n, const xf_t *t, uint32_t c0, uint32_t c1, float al)
{
    enum { SUB = 5 };
    static float p[2 * SHAPE_MAX * SUB];        /* fora da pilha, que e curta */
    if (n > SHAPE_MAX) return;
    int m = 0;
    for (int i = 0; i < n; i++) {
        const float *a = c + 2 * ((i + n - 1) % n), *b = c + 2 * i, *d = c + 2 * ((i + 1) % n), *e = c + 2 * ((i + 2) % n);
        for (int k = 0; k < SUB; k++, m++) {
            const float u = (float)k / SUB, u2 = u * u, u3 = u2 * u;
            const float w0 = -0.5f * u3 + u2 - 0.5f * u, w1 = 1.5f * u3 - 2.5f * u2 + 1;
            const float w2 = -1.5f * u3 + 2 * u2 + 0.5f * u, w3 = 0.5f * u3 - 0.5f * u2;
            xf_pt(t, a[0] * w0 + b[0] * w1 + d[0] * w2 + e[0] * w3,
                     a[1] * w0 + b[1] * w1 + d[1] * w2 + e[1] * w3, &p[2 * m], &p[2 * m + 1]);
        }
    }
    poly(p, m, c0, c1, al);
}
#define PTS(a) (a), (int)(sizeof(a) / sizeof((a)[0]) / 2)

/* ------------------------------------------------------------------ */
/* Letras                                                             */
/* ------------------------------------------------------------------ */

static const char font_set[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:!?-+/x%'()";
static const uint8_t font_px[][7] = {     /* 5x7, bit 4 = coluna da esquerda */
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E},
    {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}, {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10},
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E},
    {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, {0x10,0x10,0x10,0x10,0x10,0x10,0x1F},
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, {0x11,0x19,0x19,0x15,0x13,0x13,0x11}, {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11},
    {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, {0x11,0x11,0x11,0x11,0x11,0x11,0x0E},
    {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}, {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11},
    {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F},
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F},
    {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}, {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E},
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E},
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C},
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}, {0x00,0x00,0x00,0x00,0x0C,0x04,0x08}, {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00},
    {0x04,0x04,0x04,0x04,0x04,0x00,0x04}, {0x0E,0x11,0x01,0x06,0x04,0x00,0x04}, {0x00,0x00,0x00,0x0E,0x00,0x00,0x00},
    {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}, {0x01,0x01,0x02,0x04,0x08,0x10,0x10}, {0x00,0x00,0x11,0x0A,0x04,0x0A,0x11},
    {0x18,0x19,0x02,0x04,0x08,0x13,0x03}, {0x0C,0x04,0x08,0x00,0x00,0x00,0x00}, {0x02,0x04,0x08,0x08,0x08,0x04,0x02},
    {0x08,0x04,0x02,0x02,0x02,0x04,0x08}
};
/* acentos, em duas linhas acima da letra: agudo, grave, circunflexo, til */
static const uint8_t accent_px[4][2] = { {0x02, 0x04}, {0x08, 0x04}, {0x04, 0x0A}, {0x0D, 0x16} };

/* Le um caractere (UTF-8 nas letras acentuadas). ac: 0 sem acento, 1..4 acentos, 5 cedilha */
static char next_char(const char **s, int *ac)
{
    static const char base[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUU";       /* de U+00C0 a U+00DC */
    static const uint8_t kind[29] = { 2,1,3,4,0,0,0, 5, 2,1,3,0, 2,1,3,0, 0,4, 2,1,3,4,0,0,0, 2,1,3,0 };
    const unsigned char *p = (const unsigned char *)*s;
    *ac = 0;
    if (p[0] == 0xC3 && p[1] >= 0x80 && p[1] <= 0x9C) {
        const int i = p[1] - 0x80;
        *ac = kind[i];
        *s += 2;
        return base[i];
    }
    *s += 1;
    return (char)p[0];
}
static int text_w(const char *s, int e)
{
    int n = 0, ac;
    while (*s) { next_char(&s, &ac); n++; }
    return n ? (n * 6 - 1) * e : 0;
}
/* Texto com degrade c0 -> c1; e = tamanho */
static void text2(int x, int y, const char *s, int e, uint32_t c0, uint32_t c1, float al)
{
    while (*s) {
        int ac;
        const char ch = next_char(&s, &ac);
        const int at = ch == ' ' ? -1 : find_char(font_set, ch);
        if (at >= 0) {
            const uint8_t *g = font_px[at];
            for (int r = 0; r < 7; r++) {
                const uint16_t k5 = c565(lerp24(c0, c1, (float)r / 6));
                for (int k = 0; k < 5; k++)
                    if (g[r] >> (4 - k) & 1) fill(x + k * e, y + r * e, e, e, k5, al);
            }
            for (int r = 0; r < 2 && ac; r++) {
                const int bits = ac == 5 ? (r ? 0x08 : 0x04) : accent_px[ac - 1][r];
                const int oy = ac == 5 ? 7 + r : r - 3;
                for (int k = 0; k < 5; k++)
                    if (bits >> (4 - k) & 1) rect(x + k * e, y + oy * e, e, e, ac == 5 ? c1 : c0, al);
            }
        }
        x += 6 * e;
    }
}
/* Texto simples com sombra escura */
static void text(int x, int y, const char *s, int e, uint32_t c)
{
    text2(x + 1, y + 1, s, e, 0x020B18, 0x020B18, 0.75f);
    text2(x, y, s, e, c, c, 1);
}
static void text_c(int xc, int y, const char *s, int e, uint32_t c) { text(xc - text_w(s, e) / 2, y, s, e, c); }
/* Texto com contorno escuro e degrade: titulos e avisos que sobem */
static void head_c(int xc, int y, const char *s, int e, uint32_t c0, uint32_t c1)
{
    const int x = xc - text_w(s, e) / 2;
    for (int j = -1; j <= 2; j++)
        for (int i = -1; i <= 1; i++)
            if (i || j) text2(x + i, y + j, s, e, 0x03101F, 0x03101F, 1);
    text2(x, y, s, e, c0, c1, 1);
}

/* ------------------------------------------------------------------ */
/* Estado da partida                                                  */
/* ------------------------------------------------------------------ */

typedef struct { uint8_t kind, hp, max, col; uint32_t hit; } brick_t;    /* kind: a letra do mapa */
typedef struct { bool on, stuck; float x, y, vx, vy, off; float tx[TRAIL_LEN], ty[TRAIL_LEN]; } ball_t;
typedef struct { bool on; uint8_t kind; float x, y, ph; } item_t;
typedef struct { bool on; float x, y, vy; uint8_t kind; } shot_t;        /* kind 0: arpao, 1: espinha do tubarao */
typedef struct { float x, y, vx, vy, life, max; uint32_t col; uint8_t kind; } part_t;  /* 0 caco, 1 bolha, 2 faisca */
typedef struct { float x, y, life; uint32_t col; char s[16]; } pop_t;
typedef struct { float x, y, life, size; uint32_t col; } ring_t;
typedef struct { bool on; uint8_t r, c; float t; } blast_t;

static int state, stage, score, lives, combo, next_life, start_stage = 1;
static float state_t;                   /* segundos no estado atual */
static float stage_t;                   /* segundos de jogo na fase */
static bool paused, demo, new_best;
static brick_t bricks[BRICK_ROWS][BRICK_COLS];
static ball_t balls[MAX_BALLS];
static item_t items[MAX_ITEMS];
static shot_t shots[MAX_SHOTS];
static part_t parts[MAX_PARTS];
static pop_t pops[MAX_POPS];
static ring_t rings[MAX_RINGS];
static blast_t blasts[MAX_BLASTS];
static float paddle_x, paddle_w, paddle_v;      /* centro, largura e velocidade da raquete */
static int paddle_dir = 1;
static float paddle_flash, stun_t;
static float wide_t, hook_t, harpoon_t, sticky_t, slow_t, stuck_t, fire_t, idle_hit_t;
static bool net_on;
static float ball_speed, shake_t, reveal_t;
static int since_item, bonus_pts;
static struct { bool on; float x, y, vx, ph; } guest;       /* peixe bonus */
static float guest_t;
static struct { bool on; float x, y, dir, ph, hit, shot, bite, die; int hp; } boss;
static uint32_t now_ms;                 /* relogio do quadro */
static float clock_s;                   /* o mesmo, em segundos, para animacoes */

/* ---- medidas da tela ---- */
static int cols, rows, cell_w, cell_h;
static struct {
    bool tall;                  /* aparelho em pe */
    int x0, y0, x1, y1;         /* miolo da arena: paredes, teto e fundo */
    int cw, ch, bx, by;         /* passo dos tijolos e canto do primeiro */
    int py, pw;                 /* topo e largura normal da raquete */
    int lx, rx, by0, bw, bh;    /* botoes de direcao: esquerdo em lx, direito em rx */
    int px, pyy, ppw, pph;      /* botao de pausa */
    float speed;                /* escala da velocidade pela altura do campo */
} L;

/* ---- o que fica gravado no cartao ---- */
static struct { uint32_t best; uint8_t max_stage, sound, tilt, spare[5]; } sv = { 0, 1, 2, 0, {0} };
static int save_job = -1;
static bool save_dirty;

/* ------------------------------------------------------------------ */
/* Cenario                                                            */
/* ------------------------------------------------------------------ */

/* agua de cada fase, do alto para o fundo: quanto mais funda, mais escura */
static const uint32_t water[MAX_STAGES + 1][2] = {
    {0x2FA8D8, 0x06263F},   /* titulo */
    {0x1F9AC2, 0x05283F}, {0x1C86BE, 0x04223C}, {0x1A74B4, 0x041D38}, {0x2563A8, 0x07183A}, {0x138488, 0x03252D},
    {0x28549A, 0x060F2E}, {0x3B469A, 0x090D30}, {0x263A78, 0x050920}, {0x7A3580, 0x160824}, {0x143A60, 0x01040B}
};

static void paint_water(uint32_t top, uint32_t bot, float light)
{
    static const uint8_t bayer[4][4] = { {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5} };
    static float ray[MAX_W + 512];
    const int nray = W + H / 2 + 1 < (int)(sizeof(ray) / sizeof(ray[0])) ? W + H / 2 + 1 : (int)(sizeof(ray) / sizeof(ray[0]));
    for (int u = 0; u < nray; u++) {
        const float f = (float)u, v = sinf(f * 0.052f + 0.7f) * 0.5f + sinf(f * 0.117f + 2) * 0.32f + sinf(f * 0.021f + 1) * 0.42f;
        ray[u] = v > 0 ? v : 0;
    }
    const float r0 = (float)(top >> 16 & 255), g0 = (float)(top >> 8 & 255), b0 = (float)(top & 255);
    const float r1 = (float)(bot >> 16 & 255), g1 = (float)(bot >> 8 & 255), b1 = (float)(bot & 255);
    for (int y = 0; y < H; y++) {
        const float t = (float)y / (float)(H - 1), s = sqrtf(t);        /* escurece logo abaixo da superficie */
        const float fade = (1 - t) * (1 - t) * light;
        const float r = r0 + (r1 - r0) * s, g = g0 + (g1 - g0) * s, b = b0 + (b1 - b0) * s;
        const int wy = isin(y * 5) >> 9;
        for (int x = 0; x < W; x++) {
            int u = x + y / 2;
            if (u >= nray) u = nray - 1;
            const float net = (float)(isin(x * 6 + wy) + isin(x * 3 - y * 4)) * (1 / 65536.0f);     /* luz ondulando */
            const float k = fade * (ray[u] * 58 + net * 13);
            const float d = ((float)bayer[y & 3][x & 3] + 0.5f) / 16;       /* pontilhado: esconde os degraus do RGB565 */
            const int R = clampi((int)((r + k * 0.7f) / 8.2258f + d), 0, 31);
            const int G = clampi((int)((g + k) / 4.0476f + d), 0, 63);
            const int B = clampi((int)((b + k) / 8.2258f + d), 0, 31);
            cv[y * W + x] = (uint16_t)(R << 11 | G << 5 | B);
        }
    }
}
/* Coral: galhos que se dividem */
static void coral(float x, float y, float len, float ang, float r, int depth, uint32_t c, float al)
{
    const float x2 = x + sinf(ang) * len, y2 = y - cosine(ang) * len;
    stroke(x, y, x2, y2, r, c, al);
    if (depth <= 0) { disc(x2, y2, r * 1.25f, lerp24(c, 0xFFFFFF, 0.25f), al); return; }
    coral(x2, y2, len * 0.76f, ang - 0.46f, r * 0.8f, depth - 1, c, al);
    coral(x2, y2, len * 0.70f, ang + 0.40f, r * 0.8f, depth - 1, c, al);
}
static void seaweed(float x, float y, float h, float ph, uint32_t c, float al)
{
    float px = x, py = y;
    for (int i = 1; i <= 8; i++) {
        const float t = (float)i / 8, nx = x + sinf(t * 4.5f + ph) * h * 0.09f, ny = y - h * t;
        stroke(px, py, nx, ny, 1.9f * (1 - t * 0.75f), lerp24(c, 0xC8F08A, t * 0.35f), al);
        px = nx; py = ny;
    }
}
/* Fundo do mar: dunas e, no titulo, um jardim de corais e algas */
static void paint_seabed(int x0, int x1, int base, uint32_t sand, uint32_t deep, bool garden)
{
    for (int x = x0; x < x1; x++) {
        const float f = (float)(x - x0);
        const int top = base - (int)(4 * sinf(f * 0.035f + 0.6f) + 2.5f * sinf(f * 0.08f + 1.2f));
        for (int y = top; y < H; y++) pset(x, y, lerp24(sand, deep, (float)(y - top) / 16), 1);
        pset(x, top, lerp24(sand, 0xFFFFFF, 0.3f), 0.6f);
    }
    if (!garden) return;
    static const uint32_t ink[4] = { 0xFF6B6B, 0xE46BFF, 0xFF9F43, 0xFF6FB5 };
    const float b = (float)base + 6, u = (float)H / 155 * (L.tall ? 0.48f : 1);
    for (int k = 0; k < 2; k++) {               /* um canteiro em cada lado, de costas para o meio */
        const float m = k ? -1 : 1, x = k ? (float)x1 : (float)x0;
        for (int i = 0; i < 4; i++) seaweed(x + m * (float)(5 + i * 5) * u, b, (float)(34 + (i * 13 + k * 7) % 21) * u, (float)(i * 2 + k), 0x2FA866, 0.95f);
        coral(x + m * 31 * u, b, 13 * u, m * 0.10f, 2.1f * u, 3, ink[k], 0.97f);
        coral(x + m * 13 * u, b, 8 * u, m * -0.15f, 1.7f * u, 3, ink[k + 2], 0.97f);
    }
}

/* ------------------------------------------------------------------ */
/* Bichos (tudo desenhado com formas, sem figuras prontas)            */
/* ------------------------------------------------------------------ */

typedef struct { uint32_t back, belly, fin; } skin_t;
static const skin_t skins[5] = {
    {0xFFC93C, 0xFF8A1F, 0xF2601D}, {0x46D9F0, 0x1C78D0, 0xFFD93D}, {0xFF7A9C, 0xE0336E, 0xFFB3C7},
    {0x8BE36B, 0x2B9C58, 0xE8F58A}, {0xC79BFF, 0x7440C9, 0xFF9FE5}
};
/* s = meio comprimento; dir = 1 olha para a direita */
static void draw_fish(float x, float y, float s, int dir, float ph, const skin_t *k, float al)
{
    static const float body[] = { 1.00f,0.06f, 0.62f,-0.34f, 0.10f,-0.46f, -0.38f,-0.24f, -0.66f,-0.05f, -0.66f,0.06f, -0.36f,0.25f, 0.12f,0.44f, 0.66f,0.33f };
    static const float belly[] = { 0.90f,0.12f, 0.40f,0.10f, -0.20f,0.12f, -0.56f,0.06f, -0.34f,0.23f, 0.12f,0.42f, 0.62f,0.32f };
    static const float dorsal[] = { 0.34f,-0.36f, 0.05f,-0.76f, -0.34f,-0.60f, -0.36f,-0.20f };
    static const float pelvic[] = { 0.18f,0.36f, -0.12f,0.70f, -0.22f,0.26f };
    static const float side[] = { 0.22f,0.04f, -0.14f,0.30f, -0.18f,0.02f };
    const float wag = 0.80f + 0.24f * sinf(ph);         /* a cauda abre e fecha */
    const float tail[] = { -0.52f,0.0f, -0.70f - 0.36f * wag,-0.44f, -0.62f - 0.24f * wag,0.0f, -0.70f - 0.36f * wag,0.44f };
    const xf_t t = xform(x, y, s * (float)dir, s, 0.05f * sinf(ph * 0.5f));
    shape(PTS(tail), &t, k->fin, lerp24(k->fin, 0x000000, 0.25f), al);
    shape(PTS(dorsal), &t, k->fin, lerp24(k->fin, 0x000000, 0.2f), al);
    shape(PTS(pelvic), &t, k->fin, lerp24(k->fin, 0x000000, 0.25f), al);
    blob(PTS(body), &t, k->back, k->belly, al);
    blob(PTS(belly), &t, 0xFFFFFF, 0xFFFFFF, al * 0.28f);
    if (s >= 8) shape(PTS(side), &t, k->fin, k->belly, al * 0.9f);
    float ex, ey;
    xf_pt(&t, 0.60f, -0.08f, &ex, &ey);
    disc(ex, ey, s * 0.15f + 0.3f, 0xFFFFFF, al);
    disc(ex + (float)dir * s * 0.04f, ey, s * 0.075f + 0.25f, 0x06121E, al);
}
/* Peixinho das vidas */
static void draw_mini_fish(float x, float y, bool lit)
{
    static const skin_t off = { 0x35506A, 0x274058, 0x2F4A62 };
    draw_fish(x, y, 5.6f, 1, 0.6f, lit ? &skins[0] : &off, 1);
}

/* A raquete e um dourado comprido: as costas retas batem na bola */
static void draw_paddle(float x, float y, float w, int dir, float al)
{
    const float hw = w * 0.5f, h = PADDLE_H, wag = sinf(clock_s * (stun_t > 0 ? 40 : 9 + fabsf(paddle_v) * 0.06f)) * 1.6f;
    const xf_t t = xform(x, y, (float)dir, 1, 0);
    uint32_t back = 0xFFE27A, mid = 0xFFAE1F, low = 0xD9680C, fin = 0xF2601D;
    if (hook_t > 0) { back = 0xD9B8FF; mid = 0x9A5BD6; low = 0x5B2C94; fin = 0x7A3FC0; }
    if (wide_t > 0 && wide_t < 2 && ((int)(wide_t * 8) & 1)) back = mid = 0xFFFFFF;       /* vai encolher ja, ja */
    if (stun_t > 0) { back = 0xB9C6D2; mid = 0x7C8E9E; low = 0x4A5A68; fin = 0x5E7080; }
    if (paddle_flash > 0) { back = lerp24(back, 0xFFFFFF, paddle_flash * 5); mid = lerp24(mid, 0xFFF3C0, paddle_flash * 5); }
    const float tail[] = { -hw + 9, h * 0.5f, -hw + 0.5f, -2 + wag * 0.5f, -hw + 3.5f, h * 0.5f + wag * 0.4f, -hw + 0.5f, h + 2 + wag * 0.5f };
    const float finb[] = { hw * 0.30f, h - 1, hw * 0.02f, h + 3.5f, -hw * 0.12f, h - 1 };
    const float body[] = { -hw + 6, h * 0.36f, -hw + 10, 0.6f, -hw + 15, 0, hw - 9, 0, hw - 4, 0.8f, hw - 0.8f, h * 0.42f,
                           hw - 0.4f, h * 0.60f, hw - 3.4f, h - 1.2f, hw - 9, h, -hw + 14, h, -hw + 9, h - 0.8f, -hw + 6, h * 0.66f };
    const float band[] = { -hw + 11, h * 0.62f, hw - 5, h * 0.62f, hw - 6, h - 1.5f, hw - 10, h - 0.6f, -hw + 14, h - 0.6f };
    rect((int)(x - hw + 3), (int)(y + h + 3), (int)w - 6, 1, 0x000814, 0.35f * al);
    shape(PTS(tail), &t, fin, lerp24(fin, 0, 0.3f), al);
    shape(PTS(finb), &t, fin, lerp24(fin, 0, 0.3f), al);
    shape(PTS(body), &t, back, low, al);
    shape(PTS(band), &t, mid, low, al * 0.55f);
    /* brilho nas costas e escamas */
    rect((int)(x - hw + 12), (int)y + 1, (int)w - 22, 1, 0xFFFFFF, 0.55f * al);
    for (float sx = -hw + 16; sx < hw - 14; sx += 5) {
        float a, b;
        xf_pt(&t, sx, 4.6f, &a, &b);
        ring(a, b, 1.6f, 0.6f, low, 0.45f * al);
    }
    float ex, ey;
    xf_pt(&t, hw - 6.5f, 3.2f, &ex, &ey);
    disc(ex, ey, 1.9f, 0xFFFFFF, al);
    if (stun_t > 0) { stroke(ex - 1, ey - 1, ex + 1, ey + 1, 0.3f, 0x10202E, al); stroke(ex - 1, ey + 1, ex + 1, ey - 1, 0.3f, 0x10202E, al); }
    else disc(ex + (float)dir * 0.4f, ey, 1.0f, 0x10202E, al);
    if (harpoon_t > 0 && (harpoon_t > 2 || ((int)(harpoon_t * 8) & 1)))
        for (int k = -1; k <= 1; k += 2) {
            const float gx = x + (float)k * (hw - 11);
            stroke(gx, y + 1, gx, y - 3, 1.5f, 0x8FA6BA, al);
            stroke(gx, y - 3, gx, y - 6, 0.7f, 0xF2F7FF, al);
        }
    if (sticky_t > 0 && (sticky_t > 2 || ((int)(sticky_t * 8) & 1))) {
        rect((int)(x - hw + 10), (int)y - 1, (int)w - 18, 2, 0x9BE15D, 0.8f * al);
        for (int k = 0; k < 3; k++) disc(x + ((float)k - 1) * hw * 0.5f, y - 0.5f, 1.7f, 0xB9F27C, 0.9f * al);
    }
}

static void draw_shark(float x, float y, float s, int dir, float ph, float bite, float flash, float al)
{
    static const float body[] = { 1.00f,-0.02f, 0.80f,-0.17f, 0.40f,-0.27f, -0.05f,-0.27f, -0.45f,-0.16f, -0.80f,-0.06f, -0.80f,0.03f,
                                  -0.45f,0.12f, -0.05f,0.22f, 0.40f,0.22f, 0.74f,0.15f };
    static const float white[] = { 0.86f,0.08f, 0.50f,0.06f, 0.10f,0.08f, -0.30f,0.06f, -0.60f,0.04f, -0.40f,0.11f, -0.05f,0.21f, 0.40f,0.21f, 0.72f,0.14f };
    static const float dorsal[] = { 0.18f,-0.24f, -0.10f,-0.62f, -0.18f,-0.60f, -0.20f,-0.22f };
    static const float back2[] = { -0.46f,-0.14f, -0.60f,-0.27f, -0.62f,-0.10f };
    static const float pect[] = { 0.34f,0.14f, 0.02f,0.52f, -0.06f,0.50f, 0.06f,0.16f };
    const float wag = 0.82f + 0.22f * sinf(ph);
    const float tail[] = { -0.74f,-0.02f, -0.80f - 0.26f * wag,-0.46f, -0.82f - 0.10f * wag,-0.02f, -0.80f - 0.18f * wag,0.28f };
    const xf_t t = xform(x, y, s * (float)dir, s, 0.04f * sinf(ph * 0.5f) * (float)dir);
    const uint32_t up = lerp24(0x7C93A8, 0xFFFFFF, flash), dn = lerp24(0x3D5166, 0xFFFFFF, flash);
    shape(PTS(tail), &t, up, dn, al);
    shape(PTS(back2), &t, up, dn, al);
    shape(PTS(dorsal), &t, up, dn, al);
    blob(PTS(body), &t, up, dn, al);
    blob(PTS(white), &t, 0xE6EEF4, 0xB9C7D3, al * 0.92f);
    shape(PTS(pect), &t, dn, lerp24(dn, 0, 0.35f), al);
    /* boca: abre com bite de 0 a 1 */
    const float o = 0.03f + 0.13f * bite;
    const float mouth[] = { 0.86f,0.06f, 0.52f,0.05f, 0.46f,0.10f, 0.56f,0.11f + o, 0.78f,0.10f + o * 0.8f };
    shape(PTS(mouth), &t, 0x5A0F1C, 0x2A0610, al);
    for (int k = 0; k < 5; k++) {
        const float a = 0.55f + 0.06f * (float)k;
        const float up_t[] = { a, 0.055f, a + 0.05f, 0.055f, a + 0.025f, 0.055f + 0.05f + 0.03f * bite };
        shape(PTS(up_t), &t, 0xFFFFFF, 0xFFFFFF, al);
    }
    for (int k = 0; k < 3; k++) {       /* guelras */
        float ax, ay, bx, by;
        xf_pt(&t, 0.30f - 0.07f * (float)k, -0.08f, &ax, &ay);
        xf_pt(&t, 0.27f - 0.07f * (float)k, 0.06f, &bx, &by);
        stroke(ax, ay, bx, by, s * 0.008f + 0.2f, 0x263747, al * 0.8f);
    }
    float ex, ey, bx, by;
    xf_pt(&t, 0.66f, -0.09f, &ex, &ey);
    disc(ex, ey, s * 0.040f + 0.4f, 0xFFF1C9, al);
    disc(ex + (float)dir * s * 0.01f, ey + s * 0.005f, s * 0.020f + 0.35f, 0x9C1010, al);
    xf_pt(&t, 0.56f, -0.155f, &ex, &ey);
    xf_pt(&t, 0.76f, -0.10f, &bx, &by);
    stroke(ex, ey, bx, by, s * 0.012f + 0.3f, 0x1B2935, al);
}

/* ------------------------------------------------------------------ */
/* Som: dois canais do misturador do firmware, a 16 kHz               */
/*                                                                    */
/* lap_tone poe as notas em fila, uma atras da outra, e o efeito sai  */
/* atrasado quando a bola bate em varias coisas seguidas. Aqui cada   */
/* efeito e somado na hora; a musica vai no canal dela.               */
/* ------------------------------------------------------------------ */

#define RATE 16000
enum { WV_SQUARE = 0, WV_TRI, WV_SAW, WV_SINE, WV_NOISE, WV_PULSE };
typedef struct { uint8_t wave, vol; uint16_t f0, f1, ms, wait; } note_t;     /* f0 desliza ate f1 */

#define VOICES 8
static struct { uint8_t wave; int vol, wait, pos, len; uint32_t ph, inc, noise; float f0, f1; int env; } vox[VOICES];
static bool has_speaker, fx_ready, mus_ready, music_on;
static uint32_t fx_until;               /* ate que instante ja ha efeito escrito */

static void play(const note_t *n, int count)
{
    if (demo || sv.sound == 0 || !has_speaker) return;
    if (!fx_ready) {                    /* misturador ainda abrindo: um bip simples */
        lap_tone(n->f0, n->ms > 60 ? 60 : n->ms, n->vol / 2, LAP_WAVE_SQUARE);
        return;
    }
    for (int i = 0; i < count; i++) {
        int k = 0;                      /* voz livre, ou a que esta mais perto do fim */
        for (int v = 0; v < VOICES; v++) {
            if (vox[v].pos >= vox[v].len) { k = v; break; }
            if (vox[v].len + vox[v].wait - vox[v].pos < vox[k].len + vox[k].wait - vox[k].pos) k = v;
        }
        vox[k].wave = n[i].wave; vox[k].vol = n[i].vol; vox[k].wait = n[i].wait * (RATE / 1000);
        vox[k].pos = 0; vox[k].len = n[i].ms * (RATE / 1000);
        vox[k].f0 = n[i].f0; vox[k].f1 = n[i].f1;
        vox[k].ph = 0; vox[k].noise = rnd() | 1;
    }
}
#define SFX(...) do { static const note_t n_[] = { __VA_ARGS__ }; play(n_, (int)(sizeof(n_) / sizeof(n_[0]))); } while (0)

static bool fx_busy(void)
{
    for (int v = 0; v < VOICES; v++) if (vox[v].pos < vox[v].len) return true;
    return false;
}
static int wave_at(int wave, uint32_t ph, uint32_t noise)      /* -256..256 */
{
    const int p = (int)(ph >> 23);      /* 0..511 */
    switch (wave) {
    case WV_SQUARE: return p < 256 ? 150 : -150;
    case WV_PULSE:  return p < 128 ? 225 : -75;
    case WV_TRI:    return p < 256 ? 2 * p - 256 : 768 - 2 * p;
    case WV_SAW:    return (p - 256) * 3 / 4;
    case WV_NOISE:  return (int)(noise >> 23) - 256;
    default:        return isin(p >> 1) >> 7;
    }
}
static void fx_render(int16_t *out, int n)
{
    static int32_t sum[256];
    memset(sum, 0, sizeof sum);
    for (int v = 0; v < VOICES; v++) {
        for (int i = 0; i < n && vox[v].pos < vox[v].len; i++) {
            if (vox[v].wait > 0) { vox[v].wait--; continue; }
            if ((vox[v].pos & 31) == 0) {
                const float t = (float)vox[v].pos / (float)vox[v].len;
                vox[v].inc = (uint32_t)((vox[v].f0 + (vox[v].f1 - vox[v].f0) * t) * (4294967296.0f / RATE));
                vox[v].env = (int)((float)vox[v].vol * (1 - t) * (vox[v].pos ? 1 : 0.4f));
            }
            const uint32_t was = vox[v].ph;
            vox[v].ph += vox[v].inc;
            if (vox[v].ph < was) vox[v].noise = vox[v].noise * 1664525u + 1013904223u;
            sum[i] += wave_at(vox[v].wave, vox[v].ph, vox[v].noise) * vox[v].env;
            vox[v].pos++;
        }
    }
    for (int i = 0; i < n; i++) out[i] = (int16_t)clampi(sum[i] / 2, -32000, 32000);
}

/* ---- musica ---- */

/* Cada letra e um passo (semicolcheia): 0-9 e a-e sao os graus da escala de
   do maior, da nota do central para cima; ponto segura. Uma linha por compasso. */
#define BARS 16
static const char mus_lead[2][BARS][17] = {
    {   /* no recife */
        "9...b...9.7.....", "7.8.9...7.5.....", "a...9...7.5.....", "8...6...4...6.8.",
        "9...b...9.7.....", "6.7.9...b.9.....", "c...b...9.a.....", "8.9.8...6.......",
        "5.7.a...9...7...", "6.8.b...a...8...", "9.......6.7.9...", "7.......5.......",
        "8.a.c...b.a.....", "b.a.8...6.8.....", "7...............", "....4.6.7......."
    },
    {   /* o tubarao */
        "5.....7.5.....9.", "8.....7.5.......", "3.....5.3.....8.", "7.....5.6.......",
        "5.....7.5.....9.", "b.....a.9.......", "a.....9.8.....7.", "6...8...b.......",
        "c...c.b.c.......", "b...b.a.b.......", "a...a.9.a...9.8.", "9...8...6.......",
        "c...c.b.c...e...", "b...a...9...8...", "a...8...9...6...", "5..............."
    }
};
static const uint8_t mus_root[2][BARS] = {
    { 0, 5, 3, 4, 0, 2, 3, 4, 3, 4, 2, 5, 1, 4, 0, 0 },
    { 5, 5, 3, 4, 5, 5, 3, 4, 5, 4, 3, 2, 5, 4, 3, 5 }
};
static const uint8_t mus_arp[16] = { 0, 2, 1, 3, 2, 1, 3, 2, 0, 2, 1, 3, 4, 3, 2, 1 };

static struct { uint32_t ph, inc; int32_t amp; int att; uint8_t wave, dec; } mv[6];    /* baixo, arpejo x2, melodia, chimbal, bumbo */
static int mus_song, mus_step, mus_left;
static uint32_t mus_noise = 1;
static int16_t mus_buf[256];
static int mus_off = 256;

static float deg_hz(int deg)            /* grau da escala -> hertz (0 = do central) */
{
    static const uint8_t maj[7] = { 0, 2, 4, 5, 7, 9, 11 };
    int oct = 0;
    while (deg < 0) { deg += 7; oct--; }
    return 261.63f * semitones(12 * (oct + deg / 7) + maj[deg % 7]);
}
static void mus_note(int v, float hz, int amp, int dec, int wave)
{
    mv[v].inc = (uint32_t)(hz * (4294967296.0f / RATE));
    mv[v].amp = amp << 8; mv[v].dec = (uint8_t)dec; mv[v].wave = (uint8_t)wave; mv[v].att = 0;
}
static void mus_next(void)
{
    const int bar = mus_step / 16 % BARS, s = mus_step % 16, root = mus_root[mus_song][bar];
    const char ch = mus_lead[mus_song][bar][s];
    if (ch != '.') mus_note(3, deg_hz(ch <= '9' ? ch - '0' : ch - 'a' + 10), 6200, 12, 6);
    if (mus_song == 0) {
        if (s == 0 || s == 6) mus_note(0, deg_hz(root - 7), 6800, 12, WV_TRI);
        if (s == 10) mus_note(0, deg_hz(root - 3), 5600, 12, WV_TRI);
        if (!(s & 1)) mus_note(1 + (s >> 1 & 1), deg_hz(root + 2 * mus_arp[s >> 1]), 2500, 11, WV_SINE);
        if (s % 4 == 2) mus_note(4, 8000, 700, 9, WV_NOISE);
        mus_left = RATE * 60 / 108 / 4;
    } else {
        if (!(s & 1)) mus_note(0, deg_hz(root - 7 + (s == 6 || s == 14 ? 4 : (s == 10 ? 7 : 0))), 6800, 11, WV_PULSE);
        if (s & 1) mus_note(1 + (s >> 1 & 1), deg_hz(root + 2 * mus_arp[s]), 1800, 10, WV_SINE);
        if (s % 4 == 0) mus_note(5, 130, 9000, 10, 7);
        if (s % 4 == 2) mus_note(4, 8000, 1300, 9, WV_NOISE);
        mus_left = RATE * 60 / 138 / 4;
    }
    mus_step = (mus_step + 1) % (16 * BARS);
}
static void music_render(int16_t *out, int n)
{
    for (int i = 0; i < n; i++) {
        if (mus_left <= 0) mus_next();
        mus_left--;
        int32_t sum = 0;
        for (int v = 0; v < 6; v++) {
            if (mv[v].amp < 256) continue;
            mv[v].ph += mv[v].inc;
            int s;
            if (mv[v].wave == WV_NOISE) { mus_noise = mus_noise * 1664525u + 1013904223u; s = (int)(mus_noise >> 23) - 256; }
            else if (mv[v].wave == 6) {         /* marimba: fundamental e quarto harmonico curto */
                const int k = clampi((mv[v].amp >> 8) - 3200, 0, 3000);
                s = (isin((int)(mv[v].ph >> 24)) >> 7) + (((isin((int)(mv[v].ph >> 22)) >> 7) * k) >> 13);
            } else if (mv[v].wave == 7) {       /* bumbo: o tom cai com o volume */
                mv[v].inc -= mv[v].inc >> 11;
                s = isin((int)(mv[v].ph >> 24)) >> 7;
            } else s = wave_at(mv[v].wave, mv[v].ph, 0);
            const int att = mv[v].att < 64 ? ++mv[v].att : 64;
            sum += (((s * (mv[v].amp >> 8)) >> 8) * att) >> 6;
            mv[v].amp -= mv[v].amp >> mv[v].dec;
        }
        out[i] = (int16_t)clampi(sum, -32000, 32000);
    }
}
static void music_start(int song)
{
    if (music_on && song == mus_song) return;
    mus_song = song; mus_step = 0; mus_left = 0; mus_off = 256;
    memset(mv, 0, sizeof mv);
    music_on = true;
}
static void music_stop(void)
{
    if (mus_ready) lap_mixer_clear(LAP_MIX_MUSIC);
    music_on = false;
}
static void audio_pump(void)
{
    static int16_t buf[256];
    if (!has_speaker) return;
    if (!fx_ready) fx_ready = lap_mixer_config(LAP_MIX_EFFECTS, 80, 60) == 0;
    if (!mus_ready) mus_ready = lap_mixer_config(LAP_MIX_MUSIC, 42, 40) == 0;
    if (fx_ready && fx_busy()) {
        if ((int32_t)(fx_until - now_ms) < 0) fx_until = now_ms;
        for (int n = 72 - (int)(fx_until - now_ms); n > 0 && fx_busy(); n -= 16) {     /* blocos de 16 ms */
            fx_render(buf, 256);
            if (lap_mixer_write(LAP_MIX_EFFECTS, buf, 256) < 256) break;
            fx_until += 16;
        }
    }
    if (mus_ready && music_on && !paused && !demo && sv.sound == 2)
        for (int guard = 0; guard < 9; guard++) {
            if (mus_off >= 256) { music_render(mus_buf, 256); mus_off = 0; }
            const int w = lap_mixer_write(LAP_MIX_MUSIC, mus_buf + mus_off, 256 - mus_off);
            if (w <= 0) break;
            mus_off += w;
        }
}
static void buzz(int effect) { if (!demo) lap_haptic(effect); }

/* ------------------------------------------------------------------ */
/* Recorde e opcoes no cartao                                         */
/* ------------------------------------------------------------------ */

static void save_load(void)
{
    if (lap_load("dados", &sv, sizeof sv) != (int)sizeof sv) {
        memset(&sv, 0, sizeof sv);
        sv.sound = 2;
    }
    sv.max_stage = (uint8_t)clampi(sv.max_stage, 1, MAX_STAGES);
    if (sv.sound > 2) sv.sound = 2;
    if (sv.tilt > 1) sv.tilt = 0;
}
static void save_pump(void)
{
    if (save_job >= 0 && lap_sd_poll(save_job) != LAP_SD_PENDING) save_job = -1;
    if (save_dirty && save_job < 0) {
        save_job = lap_save("dados", &sv, sizeof sv);
        /* cartao ocupado: tenta no proximo quadro; sem cartao: desiste e segue o jogo */
        if (save_job != LAP_SD_EBUSY) save_dirty = false;
        if (save_job < 0) save_job = -1;
    }
}

/* ------------------------------------------------------------------ */
/* Medidas                                                            */
/* ------------------------------------------------------------------ */

static void logo_make(int w);
static void paint_scene(void);

static void free_buffers(void)
{
    free(fb); free(bg); free(scene);
    fb = bg = scene = cv = NULL;
}

/* Mede a tela e escolhe o tamanho do quadro: o maior que cabe em 64 mil pixels,
   na mesma proporcao da tela para que circulo continue circulo. */
static bool tiny;                       /* janela pequena demais para o jogo */
static bool compute_layout(void)
{
    cols = lap_cols();
    rows = lap_rows();
    cell_w = 10; cell_h = 17;
    lap_cell_px(&cell_w, &cell_h);
    if (cell_w < 1) cell_w = 1;
    if (cell_h < 1) cell_h = 1;
    free_buffers();
    tiny = true;
    if (cols < 8 || rows < 4) return false;

    /* Em tela cheia o firmware estica a imagem alem da grade de celulas, ate a borda do
       vidro. No T-Display P4 (tela comprida) o vidro tem uns 50 x 41 pixels a mais. */
    float sw = (float)(cols * cell_w), sh = (float)(rows * cell_h);
    if (cell_w == 10 && (sw > sh * 2.1f || sh > sw * 2.1f)) { sw += 50; sh += 41; }
    const float s = fmaxf(1, sqrtf(sw * sh / MAX_PX));
    W = (int)(sw / s);
    H = (int)(sh / s);
    if (W > MAX_W || H > MAX_W) return false;
    if (W < 140 || H < 100) return false;
    tiny = false;

    fb = malloc((size_t)W * (size_t)H * sizeof(*fb));
    bg = malloc((size_t)W * (size_t)H * sizeof(*bg));
    scene = malloc((size_t)W * (size_t)H * sizeof(*scene));
    if (!fb || !bg || !scene) { free_buffers(); return false; }

    /* a arena mede dez tijolos exatos, para nao sobrar vao junto da parede */
    L.tall = W * 10 < H * 11;
    L.cw = L.tall ? (W - 8) / BRICK_COLS : (W * 73 / 100 - 2 + BRICK_COLS / 2) / BRICK_COLS;
    const int aw = L.cw * BRICK_COLS + 2;
    L.x0 = (W - aw) / 2; L.x1 = L.x0 + aw;
    L.bx = L.x0 + 1;
    if (L.tall) {               /* em pe: placar em cima, botoes embaixo */
        const int foot = clampi(H * 15 / 100, 36, 64);      /* longe dos cantos: o vidro e arredondado */
        L.y0 = 35; L.y1 = H - foot - 2;
        L.bw = W / 2 - 7; L.bh = foot - 8;
        L.lx = 5; L.rx = W - 5 - L.bw; L.by0 = H - foot + 2;
        L.ppw = 25; L.pph = 19; L.px = W - L.ppw - 7; L.pyy = 8;
    } else {                    /* deitado: placar e botoes nas laterais */
        const int side = L.x0 - 3;
        L.y0 = 3; L.y1 = H;
        L.by0 = 68; L.bw = side - 8; L.bh = H - 74;
        L.lx = 4; L.rx = W - 4 - L.bw;
        L.ppw = 32; L.pph = 19; L.px = W - side / 2 - L.ppw / 2; L.pyy = 43;
    }
    L.py = L.y1 - 14;
    const int field = L.py - L.y0;
    L.ch = clampi(field * 52 / 100 / BRICK_ROWS, 6, 14);
    L.by = L.y0 + clampi(field * 7 / 100, 6, 16);
    L.pw = clampi(aw * (L.tall ? 25 : 17) / 100, 30, 64);
    const float tallness = sqrtf((float)field / 138.0f);
    L.speed = tallness * sqrtf(tallness);           /* campo mais alto, bola mais rapida (potencia 0,75) */

    clip_all();
    logo_make(L.tall ? W - 14 : W * 54 / 100);
    paint_scene();
    return true;
}

/* ------------------------------------------------------------------ */
/* Enfeites: cacos, bolhas, textos que sobem                          */
/* ------------------------------------------------------------------ */

static void spawn_part(float x, float y, float vx, float vy, float life, uint32_t col, int kind)
{
    for (int i = 0; i < MAX_PARTS; i++)
        if (parts[i].life <= 0) {
            const part_t p = { x, y, vx, vy, life, life, col, (uint8_t)kind };
            parts[i] = p;
            return;
        }
}
static void burst(float x, float y, uint32_t col, int n, float force)
{
    for (int k = 0; k < n; k++) {
        const float a = frnd(0, 2 * PI_F), v = frnd(0.3f, 1) * force;
        spawn_part(x, y, cosine(a) * v, sinf(a) * v - force * 0.35f, frnd(0.35f, 0.7f), col, k % 4 == 3 ? 1 : 0);
    }
}
static void spawn_ring(float x, float y, float size, uint32_t col)
{
    int k = 0;
    for (int i = 0; i < MAX_RINGS; i++) if (rings[i].life < rings[k].life) k = i;
    const ring_t r = { x, y, 1, size, col };
    rings[k] = r;
}
static void spawn_pop(float x, float y, const char *s, uint32_t col)
{
    int k = 0;
    for (int i = 0; i < MAX_POPS; i++) {
        if (pops[i].life > 0 && !strncmp(pops[i].s, s, 5)) pops[i].life = 0;       /* COMBO x3 toma o lugar do x2 */
        if (pops[i].life < pops[k].life) k = i;
    }
    pops[k].x = x; pops[k].y = y; pops[k].life = 0.9f; pops[k].col = col;
    snprintf(pops[k].s, sizeof(pops[k].s), "%s", s);
}
static void update_effects(float dt)
{
    for (int i = 0; i < MAX_PARTS; i++) {
        part_t *p = &parts[i];
        if (p->life <= 0) continue;
        p->life -= dt;
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        if (p->kind == 1) { p->vy -= 60 * dt; p->vx *= 1 - 2 * dt; }        /* bolha sobe */
        else p->vy += 150 * dt;
    }
    for (int i = 0; i < MAX_RINGS; i++) if (rings[i].life > 0) rings[i].life -= dt * 3.2f;
    for (int i = 0; i < MAX_POPS; i++) if (pops[i].life > 0) { pops[i].life -= dt; pops[i].y -= 16 * dt; }
    if (shake_t > 0) shake_t -= dt;
    if (paddle_flash > 0) paddle_flash -= dt;
}

/* ------------------------------------------------------------------ */
/* Tijolos                                                            */
/* ------------------------------------------------------------------ */

static const uint32_t brick_color[8] = {    /* R O Y G C B P W */
    0xFF5A5F, 0xFF9A2E, 0xFFD23F, 0x4CD07D, 0x36CFE6, 0x4C8DFF, 0xD66BFF, 0xEAF3FF
};
static uint32_t brick_ink(const brick_t *b)
{
    switch (b->kind) {
    case '2': return 0xB9C8D6;
    case '3': return 0xFFC93C;
    case '#': return 0x7A8791;
    case '*': return 0xFF5A3C;
    default:  return brick_color[b->col];
    }
}
static int cell_x(int c) { return L.bx + c * L.cw; }
static int cell_y(int r) { return L.by + r * L.ch; }

static void paint_brick(int r, int c)
{
    const brick_t *b = &bricks[r][c];
    const int x = cell_x(c), y = cell_y(r), w = L.cw - 1, h = L.ch - 1;
    uint32_t ink = brick_ink(b);
    if (b->kind == '#') {                   /* pedra: cantos tortos e manchas */
        rrect(x, y, w, h, 2.4f, 0x8C99A3, 0x4A555E, 1);
        uint32_t s = (uint32_t)(r * 31 + c * 17 + 5) * 2654435761u;
        for (int k = 0; k < w * h / 9; k++) {
            s = s * 1664525u + 1013904223u;
            const int px = x + 1 + (int)(s >> 24) % (w - 2), py = y + 1 + (int)(s >> 16 & 255) % (h - 2);
            pset(px, py, s & 1 ? 0xA9B5BE : 0x36404A, 0.6f);
        }
        rect(x + 2, y, w - 4, 1, 0xC3CDD4, 0.7f);
        rect(x + 2, y + h - 1, w - 4, 1, 0x20282E, 0.8f);
        return;
    }
    if (b->kind == '*') ink = 0x4A5A78;     /* a mina fica numa base escura */
    rrect(x, y, w, h, 2.0f, lerp24(ink, 0xFFFFFF, 0.22f), lerp24(ink, 0x000000, 0.22f), 1);
    rect(x + 2, y, w - 4, 1, lerp24(ink, 0xFFFFFF, 0.62f), 1);                     /* quina clara */
    rect(x, y + 2, 1, h - 4, lerp24(ink, 0xFFFFFF, 0.40f), 1);
    rect(x + 1, y + h - 1, w - 2, 1, lerp24(ink, 0x000000, 0.52f), 1);             /* quina escura */
    rect(x + w - 1, y + 2, 1, h - 4, lerp24(ink, 0x000000, 0.34f), 1);
    rect(x + 2, y + 2, w / 4, 1, 0xFFFFFF, 0.55f);                                 /* brilho */
    if (b->kind == '2') {                   /* prata: rebites e, depois do 1o golpe, rachadura */
        pset(x + 2, y + h - 3, 0x5C6B79, 0.9f);
        pset(x + w - 3, y + h - 3, 0x5C6B79, 0.9f);
        pset(x + w - 3, y + 2, 0x5C6B79, 0.9f);
    } else if (b->kind == '3') {            /* bau do tesouro: tampa e fecho */
        rrect(x + 1, y + 1, w - 2, h - 2, 1.5f, 0xB56A1E, 0x7A4210, 1);
        rect(x + 1, y + h * 4 / 10, w - 2, 1, 0x4A2608, 1);
        rect(x + 3, y + 1, 2, h - 2, 0xFFD23F, 0.95f);
        rect(x + w - 5, y + 1, 2, h - 2, 0xFFD23F, 0.95f);
        rect(x + w / 2 - 1, y + h * 4 / 10 - 1, 3, 3, 0xFFF3B0, 1);
        pset(x + w / 2, y + h * 4 / 10, 0x4A2608, 1);
    } else if (b->kind == '*') {
        const float mx = (float)x + (float)w * 0.5f, my = (float)y + (float)h * 0.5f, mr = fminf((float)h * 0.36f, 4);
        for (int k = 0; k < 4; k++) {
            const float a = (float)k * PI_F / 4;
            stroke(mx - cosine(a) * (mr + 1.4f), my - sinf(a) * (mr + 1.4f), mx + cosine(a) * (mr + 1.4f), my + sinf(a) * (mr + 1.4f), 0.4f, 0x0B121B, 1);
        }
        disc(mx, my, mr, 0x18222E, 1);
        disc(mx - mr * 0.3f, my - mr * 0.35f, mr * 0.3f, 0x8FA3B8, 0.8f);
    }
    if (b->hp < b->max) {                   /* rachaduras: mais uma a cada golpe */
        static const int8_t crack[2][8] = { {30, 0, 42, 45, 34, 60, 48, 100}, {72, 0, 60, 35, 76, 62, 62, 100} };
        for (int k = 0; k < b->max - b->hp && k < 2; k++)
            for (int i = 0; i < 6; i += 2)
                stroke((float)x + (float)(w * crack[k][i]) / 100, (float)y + (float)(h * crack[k][i + 1]) / 100,
                       (float)x + (float)(w * crack[k][i + 2]) / 100, (float)y + (float)(h * crack[k][i + 3]) / 100, 0.35f, 0x101820, 0.9f);
    }
}
/* Repinta em bg a area de um tijolo (e a sombra dele), com os vizinhos */
static void refresh_cell(int r, int c)
{
    uint16_t *was = cv;
    cv = bg;
    clip(cell_x(c) - 1, cell_y(r) - 1, cell_x(c) + L.cw + 3, cell_y(r) + L.ch + 3);
    for (int y = cy0; y < cy1; y++) memcpy(bg + y * W + cx0, scene + y * W + cx0, (size_t)(cx1 - cx0) * sizeof(*bg));
    for (int pass = 0; pass < 2; pass++)
        for (int j = r - 1; j <= r + 1; j++)
            for (int i = c - 1; i <= c + 1; i++) {
                if (j < 0 || i < 0 || j >= BRICK_ROWS || i >= BRICK_COLS || !bricks[j][i].hp) continue;
                if ((float)(i + j) * 0.05f > reveal_t) continue;            /* ainda nao apareceu */
                if (pass) paint_brick(j, i);
                else rect(cell_x(i) + 2, cell_y(j) + 2, L.cw - 1, L.ch - 1, 0x000A16, 0.42f);
            }
    clip_all();
    cv = was;
}
static void refresh_all(void)
{
    memcpy(bg, scene, (size_t)W * (size_t)H * sizeof(*bg));
    if (state == STATE_TITLE) return;
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++) if (bricks[r][c].hp) refresh_cell(r, c);
}
static int bricks_left(void)
{
    int n = 0;
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++) if (bricks[r][c].hp && bricks[r][c].kind != '#') n++;
    return n;
}

/* ------------------------------------------------------------------ */
/* Regras                                                             */
/* ------------------------------------------------------------------ */

/* pixels por segundo: 82 na fase 1 e mais 6,5 a cada fase */
static float base_speed(void) { return (82.0f + 6.5f * (float)(stage - 1)) * L.speed; }
static int combo_mult(void) { return 1 + clampi(combo / 4, 0, 4); }

static void add_score(int pts)
{
    score += pts;
    if (demo || score < next_life) return;
    next_life += EXTRA_LIFE;
    if (lives >= MAX_LIVES) return;
    lives++;
    spawn_pop(paddle_x, (float)L.py - 14, "+1 VIDA", 0xFF6FB5);
    SFX({WV_PULSE, 60, 784, 784, 70, 0}, {WV_PULSE, 60, 988, 988, 70, 70}, {WV_PULSE, 60, 1319, 1319, 160, 140});
    buzz(LAP_HAPTIC_CONFIRM);
}

/* Normaliza a direcao da bola. Nunca deixa ela quase deitada (demoraria uma
   eternidade para descer) nem exatamente em pe (ficaria num vaivem so). */
static void aim(ball_t *b, float vx, float vy)
{
    float m = sqrtf(vx * vx + vy * vy);
    if (m < 0.0001f) { vx = 0.3f; vy = -1; m = 1.044f; }
    vx /= m; vy /= m;
    const float lo_y = 0.30f, lo_x = 0.06f;
    if (fabsf(vy) < lo_y) { vy = vy < 0 ? -lo_y : lo_y; vx = (vx < 0 ? -1.0f : 1.0f) * sqrtf(1 - lo_y * lo_y); }
    if (fabsf(vx) < lo_x) { vx = vx < 0 ? -lo_x : lo_x; vy = (vy < 0 ? -1.0f : 1.0f) * sqrtf(1 - lo_x * lo_x); }
    b->vx = vx * ball_speed;
    b->vy = vy * ball_speed;
}
static int balls_on(void)
{
    int n = 0;
    for (int i = 0; i < MAX_BALLS; i++) n += balls[i].on;
    return n;
}

static void drop_item(float x, float y, bool sure, int kind)       /* kind < 0: sorteia */
{
    int falling = 0, slot = -1;
    for (int i = 0; i < MAX_ITEMS; i++) { if (items[i].on) falling++; else slot = i; }
    since_item++;
    if (slot < 0 || (!sure && (falling >= 2 || (since_item < 9 && irnd(100) >= 12)))) return;
    if (kind < 0) {
        int k = irnd(100);
        for (kind = 0; kind < IT_COUNT - 1 && k >= item_odds[kind]; kind++) k -= item_odds[kind];
        if (sure && kind == IT_HOOK) kind = IT_MULTI;           /* bau nunca traz anzol */
    }
    if (kind == IT_LIFE && lives >= MAX_LIVES) kind = IT_WIDE;
    if (kind == IT_NET && net_on) kind = IT_SLOW;
    since_item = 0;
    const item_t it = { true, (uint8_t)kind, x, y, 0 };
    items[slot] = it;
}

static void boss_hit(int n);

static void hit_brick(int r, int c, int power)
{
    brick_t *b = &bricks[r][c];
    if (!b->hp) return;
    const float x = (float)cell_x(c) + (float)L.cw * 0.5f, y = (float)cell_y(r) + (float)L.ch * 0.5f;
    b->hit = now_ms;
    if (b->kind == '#' && power < 9) {
        SFX({WV_NOISE, 30, 900, 300, 45, 0}, {WV_TRI, 45, 190, 120, 60, 0});
        return;
    }
    idle_hit_t = 0;
    b->hp = (uint8_t)(power >= 9 ? 0 : b->hp - 1);
    if (b->hp) {                                                /* aguentou: so rachou */
        refresh_cell(r, c);
        add_score(5);
        SFX({WV_SQUARE, 34, 1480, 1400, 45, 0}, {WV_SQUARE, 26, 2217, 2100, 60, 12});
        for (int k = 0; k < 3; k++) spawn_part(x, y, frnd(-50, 50), frnd(-60, -10), 0.25f, 0xFFFFFF, 2);
        return;
    }
    const uint32_t ink = brick_ink(b);
    const uint8_t kind = b->kind;
    refresh_cell(r, c);
    combo++;
    add_score((kind == '3' ? 50 : kind == '2' || kind == '#' ? 20 : kind == '*' ? 30 : 10) * combo_mult());
    burst(x, y, ink, kind == '3' ? 12 : 7, 62);
    if (combo % 4 == 0 && combo <= 16) {
        char s[16];
        snprintf(s, sizeof s, "COMBO x%d", combo_mult());
        spawn_pop(x, y, s, 0xFFE27A);
    }
    /* o tom sobe com o combo, numa escala de cinco notas */
    static const uint8_t scale[5] = { 0, 2, 4, 7, 9 };
    const int k = clampi(combo - 1, 0, 14);
    const uint16_t hz = (uint16_t)(523.0f * semitones(k / 5 * 12 + scale[k % 5]));
    const note_t n[2] = { {WV_TRI, 70, hz, hz, 110, 0}, {WV_SINE, 40, (uint16_t)(hz * 2), (uint16_t)(hz * 2), 70, 0} };
    play(n, 2);
    if (kind == '*')
        for (int i = 0; i < MAX_BLASTS; i++)
            if (!blasts[i].on) { const blast_t e = { true, (uint8_t)r, (uint8_t)c, power >= 9 ? 0.12f : 0.03f }; blasts[i] = e; break; }
    drop_item(x, y, kind == '3', -1);
}

static void update_blasts(float dt)
{
    for (int i = 0; i < MAX_BLASTS; i++) {
        if (!blasts[i].on || (blasts[i].t -= dt) > 0) continue;
        blasts[i].on = false;
        const int r = blasts[i].r, c = blasts[i].c;
        const float x = (float)cell_x(c) + (float)L.cw * 0.5f, y = (float)cell_y(r) + (float)L.ch * 0.5f;
        spawn_ring(x, y, (float)L.cw * 1.7f, 0xFFD23F);
        burst(x, y, 0xFF8A3C, 10, 110);
        shake_t = 0.22f;
        SFX({WV_NOISE, 95, 5200, 500, 380, 0}, {WV_SINE, 100, 150, 42, 320, 0});
        buzz(LAP_HAPTIC_ALERT);
        for (int j = r - 1; j <= r + 1; j++)
            for (int k = c - 1; k <= c + 1; k++)
                if (j >= 0 && k >= 0 && j < BRICK_ROWS && k < BRICK_COLS) hit_brick(j, k, 9);
        if (boss.on && fabsf(boss.x - x) < 60 && fabsf(boss.y - y) < 46) boss_hit(3);
    }
}

static void split_balls(void)
{
    ball_t src[MAX_BALLS];
    memcpy(src, balls, sizeof src);
    for (int i = 0; i < MAX_BALLS; i++) {
        if (!src[i].on) continue;
        if (balls[i].stuck) { balls[i].stuck = false; aim(&balls[i], frnd(-0.3f, 0.3f), -1); src[i] = balls[i]; }
        for (int k = -1; k <= 1; k += 2)
            for (int j = 0; j < MAX_BALLS; j++) {
                if (balls[j].on) continue;
                balls[j] = src[i];
                const float a = 0.42f * (float)k, cs = cosine(a), sn = sinf(a);
                aim(&balls[j], src[i].vx * cs - src[i].vy * sn, src[i].vx * sn + src[i].vy * cs);
                break;
            }
    }
}
static void take_item(int kind)
{
    spawn_pop(paddle_x, (float)L.py - 14, item_names[kind], lerp24(item_color[kind], 0xFFFFFF, 0.35f));
    spawn_ring(paddle_x, (float)L.py + 4, 26, item_color[kind]);
    if (kind == IT_HOOK) {
        hook_t = 9; wide_t = 0;
        SFX({WV_SAW, 50, 440, 400, 90, 0}, {WV_SAW, 50, 330, 300, 90, 90}, {WV_SAW, 50, 220, 160, 220, 180});
        buzz(LAP_HAPTIC_WARN);
        return;
    }
    add_score(25);
    switch (kind) {
    case IT_WIDE:    wide_t = 18; hook_t = 0; break;
    case IT_MULTI:   split_balls(); break;
    case IT_HARPOON: harpoon_t = 10; fire_t = 0; break;
    case IT_STICKY:  sticky_t = 15; break;
    case IT_SLOW:    slow_t = 9; break;
    case IT_NET:     net_on = true; break;
    default:         if (lives < MAX_LIVES) lives++; break;
    }
    SFX({WV_PULSE, 46, 659, 659, 60, 0}, {WV_PULSE, 46, 880, 880, 60, 60}, {WV_PULSE, 46, 1319, 1319, 130, 120});
    buzz(LAP_HAPTIC_CONFIRM);
}

/* ---- tubarao ---- */

static float boss_size(void) { return clampf((float)(L.x1 - L.x0) * 0.18f, 26, 46); }
static void boss_hit(int n)
{
    if (!boss.on || boss.hp <= 0 || boss.hit > 0) return;
    const int was = boss.hp;
    boss.hp -= n;
    boss.hit = 0.14f;
    idle_hit_t = 0;
    combo++;
    add_score(50 * n * combo_mult());
    burst(boss.x, boss.y, 0xDCE8F2, 6, 70);
    SFX({WV_NOISE, 50, 2400, 700, 90, 0}, {WV_SQUARE, 60, 210, 120, 130, 0});
    if (boss.hp > 0) {
        if (was / 5 != boss.hp / 5) drop_item(boss.x, boss.y + boss_size() * 0.3f, true, -1);
        return;
    }
    boss.hp = 0;
    boss.die = 0;
    state = STATE_CLEAR;
    state_t = 0;
    shake_t = 0.5f;
    memset(items, 0, sizeof items);
    memset(shots, 0, sizeof shots);
    for (int i = 0; i < MAX_BALLS; i++) balls[i].on = false;
    add_score(2000);
    music_stop();
    SFX({WV_NOISE, 100, 5200, 200, 900, 0}, {WV_SAW, 80, 260, 40, 1100, 0});
    buzz(LAP_HAPTIC_ALERT);
}
static void shoot(float x, float y, float vy, int kind)
{
    for (int i = 0; i < MAX_SHOTS; i++)
        if (!shots[i].on) { const shot_t s = { true, x, y, vy, (uint8_t)kind }; shots[i] = s; return; }
}
static void update_boss(float dt)
{
    if (!boss.on) return;
    const float s = boss_size(), rage = 1 - (float)boss.hp / BOSS_HP;
    if (boss.hit > 0) boss.hit -= dt;
    boss.ph += dt * (7 + 6 * rage);
    boss.x += boss.dir * (34 + 40 * rage) * dt;
    if (boss.x < (float)L.x0 + s * 1.02f) { boss.x = (float)L.x0 + s * 1.02f; boss.dir = 1; }
    if (boss.x > (float)L.x1 - s * 1.02f) { boss.x = (float)L.x1 - s * 1.02f; boss.dir = -1; }
    boss.y = (float)L.by + (float)L.ch * 2.3f + sinf(boss.ph * 0.25f) * 4;
    boss.shot -= dt;
    boss.bite = boss.shot < 0.45f ? 1 - fmaxf(boss.shot, 0) / 0.45f : fmaxf(0, boss.bite - dt * 4);
    if (boss.shot <= 0) {
        boss.shot = 2.5f - 1.2f * rage + frnd(0, 0.5f);
        shoot(boss.x + boss.dir * s * 0.55f, boss.y + s * 0.2f, (66 + 24 * rage) * L.speed, 1);
        SFX({WV_SAW, 46, 300, 150, 140, 0});
    }
}

/* ---- bola ---- */

/* Tijolo encostado num circulo do tamanho da bola: o mais perto do centro */
static bool brick_at(float x, float y, int *br, int *bc)
{
    const int c0 = clampi((int)floorf((x - BALL_R - (float)L.bx) / (float)L.cw), 0, BRICK_COLS);
    const int c1 = clampi((int)floorf((x + BALL_R - (float)L.bx) / (float)L.cw), -1, BRICK_COLS - 1);
    const int r0 = clampi((int)floorf((y - BALL_R - (float)L.by) / (float)L.ch), 0, BRICK_ROWS);
    const int r1 = clampi((int)floorf((y + BALL_R - (float)L.by) / (float)L.ch), -1, BRICK_ROWS - 1);
    float best = BALL_R * BALL_R;
    bool hit = false;
    for (int r = r0; r <= r1; r++)
        for (int c = c0; c <= c1; c++) {
            if (!bricks[r][c].hp) continue;
            const float l = (float)cell_x(c), t = (float)cell_y(r);
            const float dx = x - clampf(x, l, l + (float)L.cw), dy = y - clampf(y, t, t + (float)L.ch);
            const float d = dx * dx + dy * dy;
            if (d < best) { best = d; *br = r; *bc = c; hit = true; }
        }
    return hit;
}
static void wall_sound(void) { SFX({WV_TRI, 34, 420, 380, 32, 0}); }

static void bounce_paddle(ball_t *b)
{
    const float off = clampf((b->x - paddle_x) / (paddle_w * 0.5f), -1, 1);
    b->y = (float)L.py - BALL_R;
    combo = 0;
    paddle_flash = 0.12f;
    ball_speed = fminf(ball_speed * 1.018f, base_speed() * 1.5f);
    buzz(LAP_HAPTIC_TICK);
    if (sticky_t > 0) {
        b->stuck = true;
        b->off = b->x - paddle_x;
        stuck_t = 0;
        SFX({WV_SINE, 60, 300, 180, 90, 0});
        return;
    }
    float a = off * 1.06f + frnd(-0.03f, 0.03f);                /* na ponta sai a 60 graus */
    if (!boss.on && bricks_left() <= 4) {                       /* ultimos tijolos: se a mira passou perto, acerta */
        float near = 0.24f;
        for (int r = 0; r < BRICK_ROWS; r++)
            for (int c = 0; c < BRICK_COLS; c++) {
                if (!bricks[r][c].hp || bricks[r][c].kind == '#') continue;
                const float t = atan2f((float)cell_x(c) + (float)L.cw * 0.5f - b->x, b->y - (float)cell_y(r) - (float)L.ch * 0.5f);
                if (fabsf(t - a) < near) { near = fabsf(t - a); a = t; }
            }
    }
    aim(b, sinf(a), -cosine(a));
    SFX({WV_TRI, 72, 330, 520, 70, 0});
}

/* Anda um pedacinho (menos de 1,5 pixel). Testar um eixo de cada vez garante
   que a bola nunca entra num tijolo: se o passo encosta, ela volta daquele lado. */
static void ball_step(ball_t *b, float h)
{
    int r = 0, c = 0;
    float n = b->x + b->vx * h;
    if (n < (float)L.x0 + BALL_R || n > (float)L.x1 - BALL_R) {
        n = clampf(n, (float)L.x0 + BALL_R, (float)L.x1 - BALL_R);
        b->vx = -b->vx;
        if (idle_hit_t > 12) { idle_hit_t = 6; aim(b, b->vx, b->vy + frnd(-0.5f, 0.5f) * ball_speed); }   /* saiu do vaivem */
        wall_sound();
    }
    if (brick_at(n, b->y, &r, &c)) { b->vx = -b->vx; hit_brick(r, c, 1); }
    else b->x = n;

    n = b->y + b->vy * h;
    if (n < (float)L.y0 + BALL_R) { n = (float)L.y0 + BALL_R; b->vy = fabsf(b->vy); wall_sound(); }
    if (brick_at(b->x, n, &r, &c)) { b->vy = -b->vy; hit_brick(r, c, 1); }
    else b->y = n;

    if (boss.on && boss.hp > 0) {
        const float s = boss_size(), a = s * 0.86f + BALL_R, e = s * 0.27f + BALL_R, ox = boss.x + boss.dir * s * 0.10f;
        const float dx = (b->x - ox) / a, dy = (b->y - boss.y) / e, q = dx * dx + dy * dy;
        if (q < 1) {
            float nx = dx / a, ny = dy / e;
            const float m = sqrtf(nx * nx + ny * ny) + 1e-6f, k = 1 / sqrtf(fmaxf(q, 0.02f));
            nx /= m; ny /= m;
            const float into = b->vx * nx + b->vy * ny;
            if (into < 0) { aim(b, b->vx - 2 * into * nx, b->vy - 2 * into * ny); boss_hit(1); }
            const float px = ox + dx * a * k, py = boss.y + dy * e * k;
            if (px > (float)L.x0 + BALL_R && px < (float)L.x1 - BALL_R && py > (float)L.y0 + BALL_R && !brick_at(px, py, &r, &c)) { b->x = px; b->y = py; }
        }
    }
    if (guest.on && fabsf(b->x - guest.x) < 13 && fabsf(b->y - guest.y) < 9) {
        guest.on = false;
        add_score(100);
        burst(guest.x, guest.y, 0x46D9F0, 10, 70);
        spawn_pop(guest.x, guest.y - 6, "+100", 0xFFE27A);
        drop_item(guest.x, guest.y, true, bricks_left() <= 5 ? IT_HARPOON : -1);    /* no fim da fase ele traz o arpao */
        SFX({WV_SINE, 70, 900, 1500, 90, 0}, {WV_SINE, 60, 1500, 2100, 120, 80});
    }
    if (b->vy <= 0) return;
    if (b->y + BALL_R >= (float)L.py && b->y < (float)L.py + PADDLE_H * 0.7f && fabsf(b->x - paddle_x) < paddle_w * 0.5f + BALL_R * 0.7f)
        bounce_paddle(b);
    else if (net_on && b->y + BALL_R > (float)L.y1 - 3) {
        net_on = false;
        b->y = (float)L.y1 - 3 - BALL_R;
        aim(b, b->vx, -fabsf(b->vy));
        for (int k = 0; k < 14; k++) spawn_part(frnd((float)L.x0, (float)L.x1), (float)L.y1 - 3, frnd(-15, 15), frnd(-50, -10), 0.5f, 0xFFD93D, 0);
        SFX({WV_PULSE, 60, 260, 700, 160, 0});
        buzz(LAP_HAPTIC_CLICK);
    } else if (b->y - BALL_R > (float)L.y1) {
        b->on = false;
        for (int k = 0; k < 6; k++) spawn_part(b->x, (float)L.y1 - 2, frnd(-22, 22), frnd(-50, -15), 0.7f, 0xBFEFFF, 1);
    }
}

/* ---- raquete ---- */

static void move_paddle(float dt, float dir, float drag, bool digital)
{
    static float hold;
    const float vmax = (float)(L.x1 - L.x0) * 0.95f, was = paddle_x;
    const float want = (float)L.pw * (wide_t > 0 ? 1.55f : (hook_t > 0 ? 0.66f : 1));
    paddle_w += clampf(want - paddle_w, -90 * dt, 90 * dt);
    const float half = paddle_w * 0.5f;
    if (stun_t > 0) { stun_t -= dt; dir = drag = 0; }
    /* botao: comeca devagar (ajuste fino) e pega velocidade em um quarto de segundo */
    hold = dir != 0 && digital ? fminf(hold + dt * 4, 1) : 0;
    paddle_x += dir * vmax * (digital ? 0.38f + 0.62f * hold : 1.1f) * dt + drag;
    paddle_x = clampf(paddle_x, (float)L.x0 + half, (float)L.x1 - half);
    paddle_v = dt > 0 ? (paddle_x - was) / dt : 0;
    if (paddle_v > 12) paddle_dir = 1;
    if (paddle_v < -12) paddle_dir = -1;
}
static void hold_ball(ball_t *b)        /* bola presa anda com a raquete */
{
    b->off = clampf(b->off, -paddle_w * 0.5f, paddle_w * 0.5f);
    b->x = clampf(paddle_x + b->off, (float)L.x0 + BALL_R, (float)L.x1 - BALL_R);
    b->y = (float)L.py - BALL_R;
}
static void release_balls(void)
{
    bool any = false;
    for (int i = 0; i < MAX_BALLS; i++) {
        if (!balls[i].on || !balls[i].stuck) continue;
        balls[i].stuck = false;
        const float a = clampf(balls[i].off / (paddle_w * 0.5f), -1, 1) * 1.06f + frnd(-0.12f, 0.12f);
        aim(&balls[i], sinf(a), -cosine(a));
        any = true;
    }
    if (!any) return;
    SFX({WV_SINE, 70, 420, 980, 110, 0});
    buzz(LAP_HAPTIC_CLICK);
}

/* ---- passagem de estados ---- */

static void clear_effects(void)
{
    memset(parts, 0, sizeof parts); memset(rings, 0, sizeof rings); memset(pops, 0, sizeof pops);
    shake_t = paddle_flash = 0;
}
static void to_ready(void)
{
    memset(balls, 0, sizeof balls); memset(items, 0, sizeof items); memset(shots, 0, sizeof shots);
    wide_t = hook_t = harpoon_t = sticky_t = slow_t = stun_t = stuck_t = fire_t = idle_hit_t = 0;
    net_on = false;
    combo = 0;
    guest.on = false;
    guest_t = frnd(9, 16);
    paddle_w = (float)L.pw;
    paddle_x = clampf(paddle_x, (float)L.x0 + paddle_w * 0.5f, (float)L.x1 - paddle_w * 0.5f);
    ball_speed = base_speed();
    balls[0].on = balls[0].stuck = true;
    balls[0].off = paddle_w * 0.12f * (float)paddle_dir;
    hold_ball(&balls[0]);
    for (int k = 0; k < TRAIL_LEN; k++) { balls[0].tx[k] = balls[0].x; balls[0].ty[k] = balls[0].y; }
    if (boss.on) boss.shot = 2.5f;
    state = STATE_READY;
    state_t = 0;
}
static void load_stage(int st)
{
    stage = clampi(st, 1, MAX_STAGES);
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++) {
            const char ch = stage_layouts[stage - 1][r][c];
            brick_t b = { 0, 0, 0, 0, 0 };
            if (ch != '.') {
                b.kind = (uint8_t)ch;
                b.hp = b.max = (uint8_t)(ch == '2' ? 2 : ch == '3' ? 3 : 1);
                b.col = (uint8_t)clampi(find_char("ROYGCBPW", ch), 0, 7);
            }
            bricks[r][c] = b;
        }
    memset(blasts, 0, sizeof blasts);
    clear_effects();
    memset(&boss, 0, sizeof boss);
    if (stage == BOSS_STAGE) {
        boss.on = true; boss.hp = BOSS_HP; boss.dir = 1;
        boss.x = (float)L.x0 + boss_size() * 1.1f; boss.y = (float)L.by + (float)L.ch * 2.3f;
    }
    paddle_x = (float)(L.x0 + L.x1) * 0.5f;
    stage_t = reveal_t = 0;
    since_item = 0;
    to_ready();
    paint_scene();
    if (demo) return;
    if (stage > sv.max_stage) { sv.max_stage = (uint8_t)stage; save_dirty = true; }
    music_start(stage == BOSS_STAGE ? 1 : 0);
    lap_hold_rotation(true);
}
static void start_match(int st)
{
    score = 0;
    lives = START_LIVES;
    next_life = EXTRA_LIFE;
    paused = new_best = false;
    load_stage(st);
}
static void to_title(void)
{
    state = STATE_TITLE;
    state_t = 0;
    paused = demo = false;
    clear_effects();
    memset(&boss, 0, sizeof boss);
    lap_hold_rotation(false);
    if (fb) paint_scene();
    music_start(0);
}
/* Guarda o recorde: no fim da partida, ao desistir dela e ao fechar o jogo */
static void keep_record(void)
{
    if (demo || (uint32_t)score <= sv.best) return;
    sv.best = (uint32_t)score;
    new_best = save_dirty = true;
}
static void quit_match(void)
{
    keep_record();
    start_stage = clampi(stage, 1, sv.max_stage);       /* o titulo oferece a fase onde ele parou */
    to_title();
}
static void end_match(bool win)
{
    state = win ? STATE_VICTORY : STATE_GAMEOVER;
    state_t = 0;
    if (demo) { to_title(); return; }
    keep_record();
    music_stop();
    if (win) SFX({WV_PULSE, 60, 523, 523, 110, 0}, {WV_PULSE, 60, 659, 659, 110, 110}, {WV_PULSE, 60, 784, 784, 110, 220},
                 {WV_PULSE, 60, 1047, 1047, 420, 330}, {WV_TRI, 60, 1319, 1319, 420, 330});
    else SFX({WV_TRI, 80, 392, 392, 170, 0}, {WV_TRI, 80, 330, 330, 170, 180}, {WV_TRI, 80, 262, 262, 170, 360}, {WV_TRI, 80, 196, 180, 480, 540});
}
static void lose_life(void)
{
    lives--;
    state = STATE_LOST;
    state_t = 0;
    shake_t = 0.2f;
    memset(items, 0, sizeof items);
    memset(shots, 0, sizeof shots);
    for (int k = 0; k < 16; k++) spawn_part(paddle_x + frnd(-0.5f, 0.5f) * paddle_w, (float)L.py + 4, frnd(-40, 40), frnd(-60, -10), frnd(0.5f, 0.9f), k & 1 ? 0xBFEFFF : 0xFFC93C, k & 1);
    SFX({WV_SAW, 70, 520, 70, 620, 0}, {WV_SINE, 60, 260, 60, 620, 0});
    buzz(LAP_HAPTIC_WARN);
}

/* ------------------------------------------------------------------ */
/* Entrada: toque, teclado, controle e inclinacao                     */
/* ------------------------------------------------------------------ */

enum { ZONE_NONE = 0, ZONE_PADS, ZONE_ARENA, ZONE_PAUSE };
static struct { bool down; int x, y, x0, y0, zone; float moved; uint32_t t0, seen; } finger;
static struct {
    float dir, drag;            /* direcao (-1 a 1) e arrasto do dedo, em pixels */
    bool digital;               /* direcao veio de botao, nao do analogico */
    bool act, pause, back;      /* confirmar (tecla ou controle), pausar, voltar */
    bool launch;                /* lancar a bola: confirmar ou toque curto na arena */
    bool any;                   /* alguem mexeu em alguma coisa */
    bool tap;                   /* dedo levantou: (sx,sy) onde encostou, (tx,ty) onde saiu */
    int sx, sy, tx, ty;
} in;
static uint32_t key_l, key_r;           /* tecla sem aviso de soltar: vale por um instante */
static bool key_act, key_pause, key_back, fake_tap;
static bool eat_tap;                    /* o toque que encerrou a demonstracao nao aperta botao */
static int fake_x, fake_y;
static uint32_t last_input, title_since;

static bool playing(void) { return state != STATE_TITLE && state != STATE_GAMEOVER && state != STATE_VICTORY; }
static bool inside(int px, int py, int x, int y, int w, int h) { return px >= x && px < x + w && py >= y && py < y + h; }

static int zone_at(int x, int y)
{
    if (inside(x, y, L.px - 8, L.pyy - 8, L.ppw + 16, L.pph + 14)) return ZONE_PAUSE;
    if (L.tall) return y >= L.y1 ? ZONE_PADS : (y >= L.y0 ? ZONE_ARENA : ZONE_NONE);
    return x < L.x0 || x >= L.x1 ? ZONE_PADS : ZONE_ARENA;
}

static void read_input(void)
{
    memset(&in, 0, sizeof in);

    lap_input_event_t ev;
    for (int guard = 0; guard < 64 && lap_input_next(&ev) > 0; guard++)
        if ((ev.kind == LAP_INPUT_FOCUS_LOST || ev.kind == LAP_INPUT_PAUSE) && playing() && !demo) paused = true;

    /* dedo */
    lap_touch_t t;
    const bool down = lap_touch(&t) && t.down;
    if (down) {
        const int x = clampi((int)((long)t.x * W / (cols * cell_w)), 0, W - 1), y = clampi((int)((long)t.y * H / (rows * cell_h)), 0, H - 1);
        if (!finger.down) {
            finger.x0 = finger.x = x; finger.y0 = finger.y = y;
            finger.t0 = now_ms; finger.moved = 0;
            finger.zone = zone_at(x, y);
        }
        const int dx = x - finger.x;
        finger.moved += fabsf((float)dx) + fabsf((float)(y - finger.y));
        finger.x = x; finger.y = y; finger.seen = now_ms;
        in.any = true;
        if (finger.zone == ZONE_PADS && playing()) { in.dir = x < W / 2 ? -1 : 1; in.digital = true; }
        if (finger.zone == ZONE_ARENA) in.drag = (float)dx * 1.5f;
    } else if (finger.down && eat_tap) eat_tap = false;
    else if (finger.down) {
        in.tap = true;
        in.sx = finger.x0; in.sy = finger.y0; in.tx = finger.x; in.ty = finger.y;
        if (finger.zone == ZONE_ARENA && finger.moved < 6 && now_ms - finger.t0 < 350) in.launch = true;
        if (finger.zone == ZONE_PAUSE) in.pause = true;
    }
    finger.down = down;
    if (fake_tap && !in.tap) {          /* tela remota que so manda o toque pronto */
        in.tap = in.any = true;
        in.sx = in.tx = fake_x; in.sy = in.ty = fake_y;
        in.launch = zone_at(fake_x, fake_y) == ZONE_ARENA;
        in.pause = zone_at(fake_x, fake_y) == ZONE_PAUSE;
    }

    /* teclado */
    const bool kl = lap_key_down(LAP_KEY_LEFT) || lap_key_down(128u + 'a') || (int32_t)(key_l - now_ms) > 0;
    const bool kr = lap_key_down(LAP_KEY_RIGHT) || lap_key_down(128u + 'd') || (int32_t)(key_r - now_ms) > 0;
    if (kl != kr) { in.dir = kl ? -1 : 1; in.digital = true; in.any = true; }
    if (key_act || key_pause || key_back) in.any = true;
    in.act |= key_act; in.pause |= key_pause; in.back |= key_back;

    /* controle Bluetooth */
    if (PAD.on) {
        if (PAD.dx) { in.dir = (float)PAD.dx; in.digital = true; }
        else if (PAD.lx != 0) { in.dir = PAD.lx; in.digital = false; }
        in.act |= pad_hit(PB_A);
        in.pause |= pad_hit(PB_START);
        in.back |= pad_hit(PB_B);
        if (PAD.dx || PAD.lx != 0 || PAD.btn) in.any = true;
    }

    /* inclinacao: o angulo do aparelho diz onde a raquete deve estar */
    if (sv.tilt && playing() && !demo && in.dir == 0 && in.drag == 0) {
        static float lean;
        lap_motion_t m;
        if (lap_motion(&m)) {
            lean += (clampf(-m.ax * 2.6f, -1, 1) - lean) * 0.45f;
            const float aim_x = (float)(L.x0 + L.x1) * 0.5f + lean * (float)(L.x1 - L.x0) * 0.5f;
            in.dir = clampf((aim_x - paddle_x) / 16, -1.3f, 1.3f);
            if (fabsf(aim_x - paddle_x) < 1.5f) in.dir = 0;
        }
    }
    in.launch |= in.act;
    key_act = key_pause = key_back = fake_tap = false;
    if (in.any) last_input = now_ms;
}

/* Joga sozinho na demonstracao: vai para onde a bola mais urgente vai cair */
static float bot_dir(void)
{
    const float lo = (float)L.x0 + BALL_R, hi = (float)L.x1 - BALL_R, span = hi - lo;
    float tx = paddle_x, best = 1e9f;
    for (int i = 0; i < MAX_BALLS; i++) {
        const ball_t *b = &balls[i];
        if (!b->on || b->stuck) continue;
        const float t = b->vy > 0 ? ((float)L.py - b->y) / b->vy : 9 + ((float)L.py - b->y) / 100;
        if (t >= best) continue;
        best = t;
        float x = b->vy > 0 ? fmodf(b->x + b->vx * t - lo, 2 * span) : b->x - lo;      /* rebate nas paredes */
        if (x < 0) x += 2 * span;
        tx = lo + (x > span ? 2 * span - x : x);
    }
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (!items[i].on || items[i].kind == IT_HOOK) continue;
        const float t = ((float)L.py - items[i].y) / 40;
        if (t < best - 0.5f && fabsf(items[i].x - paddle_x) < (float)(L.x1 - L.x0) * 0.8f * t) { tx = items[i].x; best = t; }
    }
    if (best < 5) tx += sinf(clock_s * 1.7f) * paddle_w * 0.36f;        /* varia o ponto da batida */
    const float d = tx - paddle_x;
    return fabsf(d) < 2 ? 0 : clampf(d / 10, -1, 1);
}

/* ------------------------------------------------------------------ */
/* Andamento da partida                                               */
/* ------------------------------------------------------------------ */

static void update_items(float dt)
{
    for (int i = 0; i < MAX_ITEMS; i++) {
        item_t *it = &items[i];
        if (!it->on) continue;
        it->ph += dt;
        it->y += 40 * L.speed * dt;
        const float x = it->x + sinf(it->ph * 3) * 3;
        if (it->y + 6 >= (float)L.py && it->y - 6 <= (float)(L.py + PADDLE_H) && fabsf(x - paddle_x) < paddle_w * 0.5f + 5) {
            it->on = false;
            take_item(it->kind);
        } else if (it->y - 8 > (float)L.y1) it->on = false;
    }
}
static void update_shots(float dt)
{
    for (int i = 0; i < MAX_SHOTS; i++) {
        shot_t *s = &shots[i];
        if (!s->on) continue;
        s->y += s->vy * dt;
        if (s->kind == 0) {             /* arpao: sobe */
            int r, c;
            if (s->y < (float)L.y0) { s->on = false; continue; }
            if (brick_at(s->x, s->y, &r, &c)) { s->on = false; hit_brick(r, c, 1); continue; }
            if (boss.on && fabsf(s->x - boss.x) < boss_size() * 0.85f && fabsf(s->y - boss.y) < boss_size() * 0.3f) { s->on = false; boss_hit(1); }
        } else {                        /* espinha do tubarao: desce e atordoa */
            if (s->y > (float)L.y1 + 6) { s->on = false; continue; }
            if (s->y + 5 >= (float)L.py && s->y < (float)(L.py + PADDLE_H) && fabsf(s->x - paddle_x) < paddle_w * 0.5f + 2 && stun_t <= 0) {
                s->on = false;
                stun_t = 1.0f;
                spawn_pop(paddle_x, (float)L.py - 14, "AI!", 0xFF8A8A);
                burst(paddle_x, (float)L.py, 0xE6EEF4, 8, 60);
                SFX({WV_NOISE, 70, 1800, 300, 160, 0}, {WV_SAW, 60, 240, 90, 260, 0});
                buzz(LAP_HAPTIC_ALERT);
            }
        }
    }
    if (harpoon_t <= 0 || state != STATE_PLAYING) return;
    harpoon_t -= dt;
    fire_t -= dt;
    if (fire_t > 0 || stun_t > 0) return;
    fire_t = 0.45f;
    shoot(paddle_x - paddle_w * 0.5f + 11, (float)L.py - 8, -230, 0);
    shoot(paddle_x + paddle_w * 0.5f - 11, (float)L.py - 8, -230, 0);
    SFX({WV_SAW, 34, 1500, 420, 90, 0});
}
static void update_guest(float dt)
{
    if (stage == BOSS_STAGE) return;
    if (!guest.on) {
        guest_t -= dt;
        if (bricks_left() <= 5) guest_t = fminf(guest_t, 6);    /* faltando pouco, vem mais vezes */
        if (guest_t > 0) return;
        guest_t = frnd(13, 21);
        guest.on = true;
        guest.vx = irnd(2) ? 34.0f : -34.0f;
        guest.x = guest.vx > 0 ? (float)L.x0 - 14 : (float)L.x1 + 14;
        guest.y = frnd((float)cell_y(BRICK_ROWS) + 12, (float)L.py - 34);
        guest.ph = 0;
        return;
    }
    guest.ph += dt;
    guest.x += guest.vx * dt;
    guest.y += cosine(guest.ph * 2.2f) * 9 * dt;
    if (guest.x < (float)L.x0 - 18 || guest.x > (float)L.x1 + 18) guest.on = false;
}
static void update_balls(float dt)
{
    /* passos de menos de 1,5 pixel */
    const float h = dt * (slow_t > 0 ? 0.64f : 1);
    const int n = 1 + (int)(ball_speed * h / 1.4f);
    for (int i = 0; i < MAX_BALLS; i++) {
        ball_t *b = &balls[i];
        if (!b->on) continue;
        for (int k = TRAIL_LEN - 1; k > 0; k--) { b->tx[k] = b->tx[k - 1]; b->ty[k] = b->ty[k - 1]; }
        b->tx[0] = b->x; b->ty[0] = b->y;
        for (int k = 0; k < n && b->on && !b->stuck && state == STATE_PLAYING; k++) ball_step(b, h / (float)n);
        if (b->on && b->stuck) hold_ball(b);
    }
}

static void update_game(float dt)
{
    state_t += dt;
    update_effects(dt);
    if (demo) { in.dir = bot_dir(); in.digital = false; in.drag = 0; in.launch = state == STATE_READY && state_t > 1.4f; }

    if (state == STATE_READY || state == STATE_PLAYING) move_paddle(dt, in.dir, in.drag, in.digital);

    if (reveal_t < 1) {                 /* os tijolos entram em onda no comeco da fase */
        const float was = reveal_t;
        reveal_t += dt;
        for (int r = 0; r < BRICK_ROWS; r++)
            for (int c = 0; c < BRICK_COLS; c++) {
                const float th = (float)(r + c) * 0.05f;
                if (bricks[r][c].hp && th <= reveal_t && (th > was || was == 0)) refresh_cell(r, c);
            }
    }
    update_boss(state == STATE_READY || state == STATE_PLAYING ? dt : 0);

    switch (state) {
    case STATE_READY:
        for (int i = 0; i < MAX_BALLS; i++) if (balls[i].on) hold_ball(&balls[i]);
        boss.shot = fmaxf(boss.shot, 1.5f);
        if ((in.launch && state_t > 0.25f) || state_t > 8) { reveal_t = fmaxf(reveal_t, 0.99f); state = STATE_PLAYING; release_balls(); }
        break;
    case STATE_PLAYING:
        stage_t += dt;
        idle_hit_t += dt;
        if (wide_t > 0) wide_t -= dt;
        if (hook_t > 0) hook_t -= dt;
        if (sticky_t > 0) sticky_t -= dt;
        if (slow_t > 0) slow_t -= dt;
        stuck_t += dt;
        if (in.launch || stuck_t > 3) release_balls();
        update_balls(dt);
        if (state != STATE_PLAYING) break;
        update_items(dt);
        update_shots(dt);
        if (state != STATE_PLAYING) break;
        update_guest(dt);
        update_blasts(dt);
        if (state != STATE_PLAYING) break;
        if (!boss.on && !bricks_left()) {
            state = STATE_CLEAR;
            state_t = 0;
            bonus_pts = clampi(120 - (int)stage_t, 0, 120) * 5;
            add_score(bonus_pts);
            for (int i = 0; i < MAX_BALLS; i++)
                if (balls[i].on) { burst(balls[i].x, balls[i].y, 0xBFEFFF, 8, 60); balls[i].on = false; }
            for (int i = 0; i < MAX_ITEMS; i++)
                if (items[i].on) { burst(items[i].x, items[i].y, item_color[items[i].kind], 6, 50); items[i].on = false; }
            memset(shots, 0, sizeof shots);
            guest.on = false;
            SFX({WV_PULSE, 56, 659, 659, 90, 0}, {WV_PULSE, 56, 784, 784, 90, 100}, {WV_PULSE, 56, 988, 988, 90, 200}, {WV_PULSE, 56, 1319, 1319, 340, 300});
            buzz(LAP_HAPTIC_CONFIRM);
        } else if (!balls_on()) lose_life();
        break;
    case STATE_LOST:
        if (state_t > 1.0f) { if (lives > 0) to_ready(); else end_match(false); }
        break;
    case STATE_CLEAR:
        if (boss.on) {                  /* o tubarao afunda soltando bolhas */
            boss.die += dt;
            boss.y += 26 * dt;
            boss.hit = ((int)(boss.die * 12) & 1) ? 0.1f : 0;
            if (irnd(3) == 0) {
                const float s = boss_size(), x = boss.x + frnd(-0.8f, 0.8f) * s, y = boss.y + frnd(-0.3f, 0.3f) * s;
                spawn_ring(x, y, 16, 0xFFD23F);
                burst(x, y, 0xFF9A2E, 5, 80);
                SFX({WV_NOISE, 50, 3000, 400, 160, 0});
            }
            if (boss.die > 2.2f) { boss.on = false; end_match(true); }
        } else if (state_t > 2.1f) load_stage(stage + 1);
        break;
    default:
        if (state == STATE_VICTORY && irnd(3) == 0)
            spawn_part(frnd((float)L.x0 + 4, (float)L.x1 - 4), (float)L.y0 + 2, frnd(-12, 12), frnd(0, 20), 1.4f, brick_color[irnd(8)], 0);
        break;
    }
    if (demo && (state_t > 60 || stage_t > 45)) to_title();
}

/* ------------------------------------------------------------------ */
/* Telas                                                              */
/* ------------------------------------------------------------------ */

static void draw_arrow(int x, int y, int w, int h, int dir, bool lit)
{
    const float a = fminf((float)w * 0.33f, (float)h * 0.30f);
    static const float tip[] = { 1.0f,0, 0.05f,-0.95f, 0.05f,-0.42f, -0.95f,-0.42f, -0.95f,0.42f, 0.05f,0.42f, 0.05f,0.95f };
    xf_t t = xform((float)x + (float)w * 0.5f + 1, (float)y + (float)h * 0.5f + 1.5f, a * (float)dir, a, 0);
    shape(PTS(tip), &t, 0x04182A, 0x04182A, 0.6f);
    t.x -= 1; t.y -= 1.5f;
    shape(PTS(tip), &t, lit ? 0xFFFFFF : 0x8BF0FF, lit ? 0xFFE27A : 0x2FB4E6, 1);
}
static void draw_pad_button(int x, int dir, bool lit)
{
    rrect(x, L.by0, L.bw, L.bh, 7, lit ? 0x7FE9FF : 0x2C7FB8, lit ? 0x2A8FCB : 0x0C3558, 1);
    rrect(x + 1, L.by0 + 1, L.bw - 2, L.bh - 2, 6, lit ? 0x2FA5DE : 0x15527F, lit ? 0x125F96 : 0x082A48, 1);
    draw_arrow(x, L.by0, L.bw, L.bh, dir, lit);
}
static void draw_pause_icon(bool lit)
{
    rrect(L.px, L.pyy, L.ppw, L.pph, 5, lit ? 0x7FE9FF : 0x2C7FB8, lit ? 0x2A8FCB : 0x0C3558, 1);
    rrect(L.px + 1, L.pyy + 1, L.ppw - 2, L.pph - 2, 4, 0x15527F, 0x082A48, 1);
    const int cx = L.px + L.ppw / 2, cy = L.pyy + L.pph / 2;
    rect(cx - 4, cy - 4, 3, 8, 0x8BF0FF, 1);
    rect(cx + 1, cy - 4, 3, 8, 0x8BF0FF, 1);
}

/* Tudo o que nao se mexe: agua, moldura, placar e botoes */
static void paint_scene(void)
{
    uint16_t *was = cv;
    const int w = state == STATE_TITLE ? 0 : stage;
    cv = scene;
    clip_all();
    paint_water(water[w][0], water[w][1], w ? 1 : 1.35f);
    if (!w) {
        paint_seabed(0, W, H - (L.tall ? 34 : 18), 0x9FB09A, 0x1D3B45, true);
    } else {
        const uint32_t deep = water[w][1];
        clip(L.x0, 0, L.x1, H);
        paint_seabed(L.x0, L.x1, L.y1 - 5, lerp24(deep, 0x4E7F92, 0.35f), deep, false);
        rect(L.x0, L.y1 - 1, L.x1 - L.x0, 1, 0xD8434F, 0.8f);           /* linha de perigo */
        rect(L.x0, L.y1 - 2, L.x1 - L.x0, 1, 0xD8434F, 0.3f);
        clip_all();
        if (L.tall) {
            rect(0, 0, W, L.y0 - 3, 0x021222, 0.62f);
            rect(0, L.y1, W, H - L.y1, 0x021222, 0.62f);
            rect(0, L.y0 - 3, L.x0 - 3, L.y1 - L.y0 + 3, 0x021222, 0.62f);
            rect(L.x1 + 3, L.y0 - 3, W - L.x1 - 3, L.y1 - L.y0 + 3, 0x021222, 0.62f);
        } else {
            rect(0, 0, L.x0 - 3, H, 0x021222, 0.60f);
            rect(L.x1 + 3, 0, W - L.x1 - 3, H, 0x021222, 0.60f);
        }
        static const uint32_t edge[3] = { 0x0B3E60, 0x8DEBFA, 0x1F7FB0 };       /* moldura de tres tons */
        for (int k = 0; k < 3; k++) {
            rect(L.x0 - 3 + k, L.y0 - 3 + k, 1, L.y1 - L.y0 + 3 - k, edge[k], 1);
            rect(L.x1 + 2 - k, L.y0 - 3 + k, 1, L.y1 - L.y0 + 3 - k, edge[k], 1);
            rect(L.x0 - 3 + k, L.y0 - 3 + k, L.x1 - L.x0 + 6 - 2 * k, 1, edge[k], 1);
        }
        draw_pad_button(L.lx, -1, false);
        draw_pad_button(L.rx, 1, false);
        draw_pause_icon(false);
        if (!L.tall) {
            text_c((L.x0 - 3) / 2, 7, "PONTOS", 1, 0x7FD8EE);
            text_c((L.x0 - 3) / 2, 33, "RECORDE", 1, 0x7FD8EE);
            text_c(W - (L.x0 - 3) / 2, 7, "FASE", 1, 0x7FD8EE);
        }
    }
    cv = was;
    refresh_all();
}

/* ---- placar ---- */

static void draw_hud(void)
{
    char s[24];
    const uint32_t best = (uint32_t)score > sv.best ? (uint32_t)score : sv.best;
    if (L.tall) {
        snprintf(s, sizeof s, "%06d", score);
        text(9, 9, s, 1, 0xFFFFFF);
        snprintf(s, sizeof s, "REC %06u", (unsigned)best);
        text(9, 20, s, 1, 0x7FD8EE);
        const int m = W / 2 + 18;
        snprintf(s, sizeof s, "FASE %d", stage);
        text_c(m, 9, s, 1, 0xFFE27A);
        if (lives <= 3) for (int i = 0; i < 3; i++) draw_mini_fish((float)(m + (i - 1) * 14), 24, i < lives);
        else { draw_mini_fish((float)m - 9, 24, true); snprintf(s, sizeof s, "x%d", lives); text(m + 1, 21, s, 1, 0xFFFFFF); }
    } else {
        const int lc = (L.x0 - 3) / 2, rc = W - lc;
        snprintf(s, sizeof s, "%06d", score);
        text_c(lc, 17, s, 1, 0xFFFFFF);
        snprintf(s, sizeof s, "%06u", (unsigned)best);
        text_c(lc, 43, s, 1, 0xFFE27A);
        snprintf(s, sizeof s, "%d/%d", stage, MAX_STAGES);
        text_c(rc, 17, s, 1, 0xFFFFFF);
        if (lives <= 3) for (int i = 0; i < 3; i++) draw_mini_fish((float)(rc + (i - 1) * 14), 33, i < lives);
        else { draw_mini_fish((float)rc - 9, 33, true); snprintf(s, sizeof s, "x%d", lives); text(rc + 1, 30, s, 1, 0xFFFFFF); }
    }
}

/* ---- mundo ---- */

static void draw_ball(const ball_t *b)
{
    const uint32_t halo = slow_t > 0 ? 0x5B8CFF : 0x9BEFFF;
    if (!b->stuck)
        for (int k = TRAIL_LEN - 1; k >= 0; k--)
            disc(b->tx[k], b->ty[k], BALL_R * (0.85f - 0.13f * (float)k), halo, 0.30f - 0.05f * (float)k);
    glow(b->x, b->y, BALL_R * 2.3f, halo, 0.45f);
    disc(b->x, b->y, BALL_R, 0x9CC4DA, 1);                              /* perola */
    disc(b->x - 0.4f, b->y - 0.4f, BALL_R - 0.7f, 0xF3FAFF, 1);
    disc(b->x - 1.0f, b->y - 1.1f, 0.9f, 0xFFFFFF, 1);
}
static void draw_icon(int x, int y, int kind, uint32_t c)
{
    for (int r = 0; r < 7; r++)
        for (int k = 0; k < 7; k++) if (item_icon[kind][r] >> (6 - k) & 1) pset(x + k, y + r, c, 1);
}
static void draw_item(float x, float y, int kind)
{
    const uint32_t c = item_color[kind];
    glow(x, y, 11, c, 0.35f);
    disc(x, y, 7.4f, lerp24(c, 0x000000, 0.62f), 0.92f);
    ring(x, y, 7.0f, 1.3f, lerp24(c, 0xFFFFFF, 0.25f), 1);
    draw_icon((int)floorf(x) - 3, (int)floorf(y) - 3, kind, 0xFFFFFF);
    disc(x - 3.4f, y - 4.2f, 1.1f, 0xFFFFFF, 0.8f);
}
static void draw_bubbles(int x0, int x1, int y0, int y1, int n)
{
    /* posicao calculada so a partir do relogio, como na versao antiga */
    const float span = (float)(y1 - y0) + 16;
    for (int i = 0; i < n; i++) {
        const float v = 9 + (float)(i * 7 % 11), y = (float)y1 + 8 - fmodf(clock_s * v + (float)(i * 53), span);
        const float x = (float)x0 + (float)(i * 97 % 100) * 0.01f * (float)(x1 - x0) + sinf(clock_s * 1.4f + (float)i) * 3;
        const float r = 1.0f + (float)(i % 3) * 0.7f;
        ring(x, y, r, 0.7f, 0xBFEFFF, 0.42f);
        pset((int)(x - r * 0.4f), (int)(y - r * 0.5f), 0xFFFFFF, 0.6f);
    }
}
static void draw_shot(const shot_t *s)
{
    if (s->kind == 0) {
        stroke(s->x, s->y, s->x, s->y + 7, 0.7f, 0xDCE8F2, 1);
        const float tip[] = { s->x, s->y - 4, s->x + 2.4f, s->y + 1, s->x - 2.4f, s->y + 1 };
        poly(tip, 3, 0xFFFFFF, 0xFF8A5F, 1);
        return;
    }
    stroke(s->x, s->y - 6, s->x, s->y + 5, 0.6f, 0xF2F7FF, 1);          /* espinha de peixe */
    for (int k = 0; k < 3; k++) stroke(s->x - 2.6f + (float)k * 0.4f, s->y - 3 + (float)k * 3, s->x + 2.6f - (float)k * 0.4f, s->y - 3 + (float)k * 3, 0.45f, 0xDCE8F2, 1);
    disc(s->x, s->y + 6, 2.0f, 0xF2F7FF, 1);
    pset((int)s->x, (int)s->y + 6, 0x10202E, 1);
}

static void draw_world(void)
{
    clip(L.x0, L.y0, L.x1, L.y1);
    draw_bubbles(L.x0, L.x1, L.y0, L.y1, 9);

    /* minas piscam; tijolo que aguentou o golpe clareia */
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++) {
            const brick_t *b = &bricks[r][c];
            if (!b->hp || (float)(r + c) * 0.05f > reveal_t) continue;
            if (b->kind == '*' && ((now_ms / 350 + (uint32_t)(r + c)) & 1))
                disc((float)cell_x(c) + (float)(L.cw - 1) * 0.5f, (float)cell_y(r) + (float)(L.ch - 1) * 0.5f, 1.5f, 0xFF5A3C, 1);
            const uint32_t age = now_ms - b->hit;
            if (b->hit && age < 130) rrect(cell_x(c), cell_y(r), L.cw - 1, L.ch - 1, 2, 0xFFFFFF, 0xFFFFFF, 0.7f * (1 - (float)age / 130));
        }

    if (guest.on) draw_fish(guest.x, guest.y, 11, guest.vx > 0 ? 1 : -1, guest.ph * 11, &skins[1 + stage % 4], 1);
    if (boss.on) {
        const float s = boss_size();
        draw_shark(boss.x, boss.y, s, boss.dir > 0 ? 1 : -1, boss.ph, state == STATE_CLEAR ? 1 : boss.bite, boss.hit > 0 ? 0.75f : 0, 1);
        if (boss.hp > 0) {              /* barra de vida */
            const int w = (L.x1 - L.x0) * 6 / 10, x = (L.x0 + L.x1 - w) / 2, y = L.y0 + 3;
            rrect(x - 1, y - 1, w + 2, 5, 2, 0x020B18, 0x020B18, 0.75f);
            rect(x, y, w * boss.hp / BOSS_HP, 3, lerp24(0xFF3B30, 0x4CD97B, (float)boss.hp / BOSS_HP), 1);
        }
    }
    for (int i = 0; i < MAX_ITEMS; i++) if (items[i].on) draw_item(items[i].x + sinf(items[i].ph * 3) * 3, items[i].y, items[i].kind);
    for (int i = 0; i < MAX_SHOTS; i++) if (shots[i].on) draw_shot(&shots[i]);

    if (net_on)
        for (int x = L.x0; x < L.x1; x++) {
            const float k = 0.5f + 0.5f * sinf((float)x * 0.35f + clock_s * 5);
            pset(x, L.y1 - 3, 0xFFD93D, 0.6f + 0.4f * k);
            pset(x, L.y1 - 2 + ((x & 3) == 0), 0xFFB21A, 0.7f);
        }
    const bool gone = state == STATE_LOST && (state_t > 0.5f || ((int)(state_t * 14) & 1));     /* pisca e some */
    if (!gone && state != STATE_GAMEOVER) draw_paddle(paddle_x, (float)L.py, paddle_w, paddle_dir, 1);
    for (int i = 0; i < MAX_BALLS; i++) if (balls[i].on) draw_ball(&balls[i]);

    for (int i = 0; i < MAX_RINGS; i++)
        if (rings[i].life > 0) ring(rings[i].x, rings[i].y, rings[i].size * (1 - rings[i].life * rings[i].life), 0.8f + 2.4f * rings[i].life, rings[i].col, rings[i].life);
    for (int i = 0; i < MAX_PARTS; i++) {
        const part_t *p = &parts[i];
        if (p->life <= 0) continue;
        const float k = p->life / p->max;
        if (p->kind == 1) ring(p->x, p->y, 1.6f, 0.8f, 0xBFEFFF, k);
        else if (p->kind == 2) pset((int)p->x, (int)p->y, p->col, k);
        else rect((int)p->x, (int)p->y, 2, 2, lerp24(p->col, 0xFFFFFF, k * 0.3f), fminf(1, k * 1.8f));
    }
    for (int i = 0; i < MAX_POPS; i++)
        if (pops[i].life > 0) {
            const int half = text_w(pops[i].s, 1) / 2;
            head_c(clampi((int)pops[i].x, L.x0 + half + 2, L.x1 - half - 3), (int)pops[i].y, pops[i].s, 1, pops[i].col, pops[i].col);
        }
    clip_all();
}

/* ---- janelas e botoes de menu ---- */

static void panel(int x, int y, int w, int h)
{
    rrect(x + 2, y + 3, w, h, 8, 0, 0, 0.35f);
    rrect(x, y, w, h, 8, 0x8DEBFA, 0x1F7FB0, 1);
    rrect(x + 1, y + 1, w - 2, h - 2, 7, 0x0E3E62, 0x051C33, 1);
}
/* Desenha o botao e diz se o dedo encostou e levantou nele */
static bool button(int x, int y, int w, int h, const char *s, int e, uint32_t c)
{
    const bool lit = finger.down && inside(finger.x0, finger.y0, x - 3, y - 3, w + 6, h + 6) && inside(finger.x, finger.y, x - 3, y - 3, w + 6, h + 6);
    rrect(x + 1, y + 2, w, h, 6, 0, 0, 0.35f);
    rrect(x, y, w, h, 6, lerp24(c, 0xFFFFFF, lit ? 0.8f : 0.45f), lerp24(c, 0x000000, 0.35f), 1);
    rrect(x + 1, y + 1, w - 2, h - 2, 5, lerp24(c, 0xFFFFFF, lit ? 0.4f : 0.12f), lerp24(c, 0x000000, lit ? 0.1f : 0.38f), 1);
    if (s) text_c(x + w / 2, y + (h - 7 * e) / 2, s, e, 0xFFFFFF);
    return in.tap && inside(in.sx, in.sy, x - 3, y - 3, w + 6, h + 6) && inside(in.tx, in.ty, x - 3, y - 3, w + 6, h + 6);
}
static void click(void) { SFX({WV_SINE, 50, 700, 900, 45, 0}); buzz(LAP_HAPTIC_CLICK); }

static const char sound_label[3][16] = { "SOM: MUDO", "SOM: EFEITOS", "SOM: LIGADO" };
static void next_sound(void)
{
    sv.sound = (uint8_t)((sv.sound + 2) % 3);           /* ligado -> efeitos -> mudo -> ligado */
    save_dirty = true;
    if (mus_ready && sv.sound != 2) lap_mixer_clear(LAP_MIX_MUSIC);
    click();
}

enum { DO_NOTHING = 0, DO_START, DO_RESUME, DO_TITLE, DO_EXIT };

static int draw_pause(void)
{
    int act = DO_NOTHING;
    rect(0, 0, W, H, 0x000A16, 0.45f);
    const int w = 128, h = 104, x = (W - w) / 2, y = (H - h) / 2;
    panel(x, y, w, h);
    head_c(W / 2, y + 8, "PAUSA", 2, 0xFFFFFF, 0x8DEBFA);
    if (button(x + 10, y + 29, w - 20, 20, "CONTINUAR", 1, 0x2FAF6A)) act = DO_RESUME;
    if (button(x + 10, y + 53, w - 20, 20, sound_label[sv.sound], 1, 0x2C7FB8)) next_sound();
    if (button(x + 10, y + 77, w - 20, 20, "SAIR DA PARTIDA", 1, 0xB8434F)) act = DO_TITLE;
    return act;
}
static int draw_end(void)
{
    const bool win = state == STATE_VICTORY;
    int act = DO_NOTHING;
    const int w = 134, h = 104, x = (L.x0 + L.x1 - w) / 2, y = (H - h) / 2;
    char s[32];
    panel(x, y, w, h);
    head_c(x + w / 2, y + 9, win ? "VITÓRIA!" : "FIM DE JOGO", win ? 2 : 1, 0xFFFFFF, win ? 0x7CF29B : 0xFF9A9A);
    snprintf(s, sizeof s, "%d", score);
    head_c(x + w / 2, y + (win ? 28 : 21), s, 2, 0xFFF3B0, 0xFF9A2E);
    if (new_best) { if ((now_ms / 260) & 1) text_c(x + w / 2, y + 47, "NOVO RECORDE!", 1, 0xFFE27A); }
    else { snprintf(s, sizeof s, "RECORDE %u", (unsigned)sv.best); text_c(x + w / 2, y + 47, s, 1, 0x7FD8EE); }
    if (state_t < 0.8f) return DO_NOTHING;              /* segura um instante para nao pular sem querer */
    if (win) snprintf(s, sizeof s, "JOGAR DE NOVO");
    else snprintf(s, sizeof s, "TENTAR A FASE %d", stage);
    if (button(x + 8, y + 58, w - 16, 20, s, 1, 0x2FAF6A) || in.act) act = DO_START;
    if (button(x + 8, y + 81, w - 16, 17, "MENU", 1, 0x2C7FB8) || in.back) act = DO_TITLE;
    return act;
}
/* Aviso no comeco e no fim da fase */
static void draw_banner(void)
{
    char s[40];
    const int xc = (L.x0 + L.x1) / 2, y = cell_y(BRICK_ROWS) + (L.tall ? 26 : 6);
    clip(L.x0, L.y0, L.x1, L.y1);
    if (state == STATE_READY && stage_t == 0) {
        const int slide = (int)(120 * fmaxf(0, 1 - state_t * 4) * fmaxf(0, 1 - state_t * 4));
        snprintf(s, sizeof s, "FASE %d", stage);
        head_c(xc - slide, y, s, 2, 0xFFFFFF, 0x8DEBFA);
        text_c(xc + slide, y + 21, stage_names[stage - 1], 1, 0xFFE27A);
        snprintf(s, sizeof s, "%d M DE PROFUNDIDADE", stage_depth[stage - 1]);
        if (state_t < 2) text_c(xc - slide, y + 33, s, 1, 0x9FDDEE);
    }
    if (state == STATE_READY && !demo && state_t > (stage_t == 0 ? 2.0f : 0.6f) && ((now_ms / 420) & 1))
        text_c(xc, y + (stage_t == 0 ? 33 : 18), PAD.on ? "APERTE A PARA LANÇAR" : "TOQUE NO MEIO PARA LANÇAR", 1, 0xFFFFFF);
    if (state == STATE_CLEAR && !boss.on) {
        head_c(xc, L.y0 + (L.py - L.y0) / 2 - 24, "FASE CONCLUÍDA", L.tall ? 1 : 2, 0xFFFFFF, 0x7CF29B);
        snprintf(s, sizeof s, "BÔNUS DE TEMPO +%d", bonus_pts);
        text_c(xc, L.y0 + (L.py - L.y0) / 2, s, 1, 0xFFE27A);
    }
    clip_all();
}

/* ---- logotipo: letras de traco grosso, calculadas uma vez ---- */

static uint16_t *logo_px;
static uint8_t *logo_al;
static int logo_w, logo_h;

/* cada letra: tracos em pontos (x,y) numa altura de 20; 99 separa os tracos */
static const int8_t logo_pts[] = {
    0,0, 0,20, 99,0, 0,0, 11,0, 99,0, 0,9, 9,9, 99,99,                                                      /* F */
    0,0, 0,20, 99,99,                                                                                       /* I */
    11,3, 8,0, 3,0, 0,3, 0,7, 3,9, 8,11, 11,13, 11,17, 8,20, 3,20, 0,17, 99,99,                             /* S */
    0,0, 0,20, 99,0, 11,0, 11,20, 99,0, 0,10, 11,10, 99,99,                                                 /* H */
    0,20, 0,0, 12,20, 12,0, 99,99,                                                                          /* N */
    6,0, 2,2, 0,6, 0,14, 2,18, 6,20, 8,20, 12,18, 14,14, 14,6, 12,2, 8,0, 6,0, 99,99,                       /* O */
    0,0, 0,20, 99,99,                                                                                       /* I */
    0,0, 0,20, 6,20, 10,17, 12,12, 12,8, 10,3, 6,0, 0,0, 99,99                                              /* D */
};
static const uint8_t logo_adv[8] = { 11, 0, 11, 11, 12, 14, 0, 12 };

static void logo_make(int w)
{
    const float r = 2.7f, gap = 2.4f, pad = 2.2f;
    float units = pad * 2 + gap * 7;
    for (int i = 0; i < 8; i++) units += (float)logo_adv[i] + 2 * r;
    const float k = (float)w / units;                   /* pixels por unidade */
    free(logo_px); free(logo_al);
    logo_w = w;
    logo_h = (int)((20 + 2 * r + 2 * pad) * k) + 1;
    logo_px = malloc((size_t)logo_w * (size_t)logo_h * sizeof(*logo_px));
    logo_al = calloc((size_t)logo_w * (size_t)logo_h, 1);
    if (!logo_px || !logo_al) { free(logo_px); free(logo_al); logo_px = NULL; logo_al = NULL; return; }
    const int8_t *p = logo_pts;
    float x0 = pad + r;
    for (int i = 0; i < 8; i++) {
        const int8_t *end = p;
        while (!(end[0] == 99 && end[1] == 99)) end += 2;
        const int a = clampi((int)((x0 - r - pad) * k), 0, w), b = clampi((int)((x0 + (float)logo_adv[i] + r + pad) * k) + 1, 0, w);
        for (int y = 0; y < logo_h; y++)
            for (int x = a; x < b; x++) {
                const float ux = ((float)x + 0.5f) / k - x0, uy = ((float)y + 0.5f) / k - pad - r;
                float d2 = 1e9f, h2 = 1e9f;
                for (const int8_t *q = p; q + 2 < end; q += 2) {
                    if (q[0] == 99 || q[2] == 99) continue;
                    const float ax = q[0], ay = q[1], dx = (float)q[2] - ax, dy = (float)q[3] - ay, len = dx * dx + dy * dy;
                    for (int pass = 0; pass < 2; pass++) {      /* o segundo passe acha o brilho, um pouco para cima */
                        const float px = ux + (pass ? 0.55f : 0) - ax, py = uy + (pass ? 0.95f : 0) - ay;
                        const float t = clampf((px * dx + py * dy) / len, 0, 1), ex = px - t * dx, ey = py - t * dy;
                        const float v = ex * ex + ey * ey;
                        if (pass) { if (v < h2) h2 = v; } else if (v < d2) d2 = v;
                    }
                }
                const float d = sqrtf(d2), out = clampf((r + pad - d) * k + 0.5f, 0, 1), fil = clampf((r - d) * k + 0.5f, 0, 1);
                if (out <= 0) continue;
                const float v = clampf((uy + r) / (20 + 2 * r), 0, 1);
                uint32_t c = v < 0.5f ? lerp24(0xFFF7C2, 0xFFC02E, v * 2) : lerp24(0xFFC02E, 0xF2541B, v * 2 - 1);
                c = lerp24(c, 0xFFFFFF, 0.75f * clampf((r * 0.30f - sqrtf(h2)) * k + 0.5f, 0, 1));
                c = lerp24(0x06243F, c, fil);
                const int at = y * logo_w + x, al = (int)(out * 32);
                if (al > logo_al[at]) { logo_al[at] = (uint8_t)al; logo_px[at] = c565(c); }
            }
        x0 += (float)logo_adv[i] + 2 * r + gap;
        p = end + 2;
    }
}
/* O logotipo ondula como se estivesse debaixo d'agua */
static void draw_logo(int xc, int y)
{
    if (!logo_px) { head_c(xc, y + 6, "FISHNOID", 3, 0xFFF3B0, 0xFF7A1F); return; }
    const int x0 = xc - logo_w / 2;
    for (int x = 0; x < logo_w; x++) {
        const int sx = x0 + x, dy = y + (int)floorf(sinf((float)x * 0.045f + clock_s * 2.2f) * 1.6f + 0.5f);
        if (sx < cx0 || sx >= cx1) continue;
        for (int j = 0; j < logo_h; j++) {
            const unsigned a = logo_al[j * logo_w + x];
            const int sy = dy + j;
            if (!a || sy < cy0 || sy >= cy1) continue;
            uint16_t *d = cv + sy * W + sx;
            *d = a >= 32 ? logo_px[j * logo_w + x] : mix(*d, logo_px[j * logo_w + x], a);
        }
    }
}

/* ---- tela de titulo ---- */

static void draw_tip(int xc, int y)
{
    const int k = (int)(clock_s / 2.6f) % IT_COUNT;
    const int w = 20 + text_w(item_help[k], 1), x = xc - w / 2;
    rrect(x - 7, y - 3, w + 14, 19, 8, 0x04182A, 0x04182A, 0.55f);
    draw_item((float)x + 5, (float)y + 6.5f, k);
    text(x + 19, y + 3, item_help[k], 1, 0xE9FBFF);
}
static int draw_title(void)
{
    int act = DO_NOTHING;
    char s[40];
    const int xc = W / 2;
    draw_bubbles(0, W, 0, H, 14);

    const int ly = L.tall ? H * 9 / 100 : H * 4 / 100;
    const int lane = ly + logo_h + (L.tall ? 34 : 16);
    for (int i = 0; i < 3; i++) {       /* cardume passeando */
        const float v = 20 + (float)i * 9, sz = 13 - (float)i * 1.5f, span = (float)W + 60;
        const float p = fmodf(clock_s * v + (float)i * 130, span) - 30;
        const int dir = i & 1 ? -1 : 1;
        draw_fish(dir > 0 ? p : (float)W - p, (float)lane + (float)((i * 2 + 1) % 3) * (L.tall ? 22 : 11) + sinf(clock_s * 1.3f + (float)i * 2) * 4, sz, dir, clock_s * (8 + (float)i), &skins[i], 1);
    }
    draw_logo(xc, ly);

    const int bw = L.tall ? W - 76 : 116, bh = 32, bx = xc - bw / 2, by = L.tall ? H * 52 / 100 : H - 79;
    snprintf(s, sizeof s, "RECORDE %06u", (unsigned)sv.best);
    if (sv.best) text_c(xc, by - 12, s, 1, 0xFFE27A);
    if (button(bx, by, bw, bh, NULL, 1, 0x2FAF6A) || in.act) act = DO_START;
    text_c(xc, by + 4, "JOGAR", 2, 0xFFFFFF);
    snprintf(s, sizeof s, "FASE %d - %s", start_stage, stage_names[start_stage - 1]);
    if (text_w(s, 1) > bw - 6) snprintf(s, sizeof s, "FASE %d", start_stage);
    text_c(xc, by + 21, s, 1, 0xD6FFE4);
    if (sv.max_stage > 1) {             /* escolhe por qual fase comecar */
        const bool l = button(bx - 34, by, 28, bh, NULL, 1, 0x2C7FB8), r = button(bx + bw + 6, by, 28, bh, NULL, 1, 0x2C7FB8);
        draw_arrow(bx - 34, by, 28, bh, -1, false);
        draw_arrow(bx + bw + 6, by, 28, bh, 1, false);
        static bool held;
        const int d = (r || (in.dir > 0.5f && in.digital && !held)) - (l || (in.dir < -0.5f && in.digital && !held));
        held = in.digital && in.dir != 0;
        if (d) { start_stage = clampi(start_stage + d, 1, sv.max_stage); click(); }
    }
    static const char tilt_label[2][16] = { "INCLINAR: NÃO", "INCLINAR: SIM" };
    if (L.tall) {
        const int y = by + bh + 12, w = W - 28;
        if (button(14, y, w, 20, sound_label[sv.sound], 1, 0x2C7FB8)) next_sound();
        if (button(14, y + 25, w, 20, tilt_label[sv.tilt], 1, 0x2C7FB8)) { sv.tilt ^= 1; save_dirty = true; click(); }
        if (button(14, y + 50, w, 20, "SAIR", 1, 0xB8434F)) act = DO_EXIT;
        draw_tip(xc, by - 36);
    } else {
        const int y = H - 41, w = 86, x = xc - w * 3 / 2 - 6;
        if (button(x, y, w, 20, sound_label[sv.sound], 1, 0x2C7FB8)) next_sound();
        if (button(x + w + 6, y, w, 20, tilt_label[sv.tilt], 1, 0x2C7FB8)) { sv.tilt ^= 1; save_dirty = true; click(); }
        if (button(x + 2 * w + 12, y, w, 20, "SAIR", 1, 0xB8434F)) act = DO_EXIT;
        draw_tip(xc, H - 17);
    }
    if (PAD.on) text_c(xc, ly + logo_h + 3, L.tall ? "CONTROLE: A JOGA, B SAI" : "CONTROLE CONECTADO: A JOGA, B SAI", 1, 0x7CF29B);
    if (in.back && PAD.on) act = DO_EXIT;
    return act;
}

/* ------------------------------------------------------------------ */
/* O aplicativo                                                       */
/* ------------------------------------------------------------------ */

static void draw(void)
{
    static uint32_t serial;
    const uint32_t was = now_ms;
    int cw = 10, ch = 17;
    now_ms = lap_millis();
    clock_s = (float)now_ms * 0.001f;
    const float dt = clampf((float)(now_ms - was) * 0.001f, 0, 0.05f);  /* quadro lento: o jogo desacelera, nao pula */

    lap_cell_px(&cw, &ch);
    if (lap_cols() != cols || lap_rows() != rows || cw != cell_w || ch != cell_h) {
        const bool ok = compute_layout();
        if (ok && playing()) {          /* a tela mudou de tamanho no meio da partida: relanca a bola */
            paddle_x = (float)(L.x0 + L.x1) * 0.5f;
            if (state != STATE_CLEAR && state != STATE_LOST) to_ready();
            clear_effects();
        }
    }
    if (!fb) {
        lap_immersive(false);           /* devolve o botao de fechar do aparelho */
        lap_clear(LAP_ATTR(LAP_WHITE, LAP_BLACK));
        lap_put_str(1, 1, tiny ? "TELA PEQUENA" : "SEM MEMORIA", LAP_ATTR(LAP_YELLOW | LAP_BRIGHT, LAP_BLACK));
        return;
    }

    pad_poll();
    read_input();
    save_pump();

    if (demo && in.any) { to_title(); eat_tap = finger.down; memset(&in, 0, sizeof in); }
    if (state != STATE_TITLE) title_since = now_ms;
    else if (now_ms - last_input > 25000 && now_ms - title_since > 25000) {     /* ninguem mexe: o jogo se mostra */
        demo = true;
        start_match(1 + irnd(BOSS_STAGE - 1));
        lives = 1;
    }
    if (playing() && !demo) {
        if (paused) { if (in.pause || in.act) paused = false; else if (in.back) { quit_match(); in.tap = false; } }
        else if (in.pause || in.back) paused = true;
        if (paused && mus_ready && music_on && in.any) lap_mixer_clear(LAP_MIX_MUSIC);
    }
    if (!paused && state != STATE_TITLE) update_game(dt);
    audio_pump();
    lap_keep_awake((playing() && !paused && !demo) || now_ms - last_input < 60000);    /* parado no menu a tela pode apagar */

    cv = fb;
    clip_all();
    memcpy(fb, bg, (size_t)W * (size_t)H * sizeof(*fb));
    int act = DO_NOTHING;
    if (state == STATE_TITLE) act = draw_title();
    else {
        draw_world();
        if (shake_t > 0) {              /* tremida: desloca a imagem da arena */
            const int dx = (int)(sinf(clock_s * 90) * 2.4f);
            if (dx) for (int y = L.y0; y < L.y1; y++) memmove(fb + y * W + L.x0 + (dx > 0 ? dx : 0), fb + y * W + L.x0 - (dx < 0 ? dx : 0), (size_t)(L.x1 - L.x0 - abs(dx)) * sizeof(*fb));
        }
        draw_banner();
        draw_hud();
        if (in.dir < -0.3f && playing() && !paused && !demo) draw_pad_button(L.lx, -1, true);
        if (in.dir > 0.3f && playing() && !paused && !demo) draw_pad_button(L.rx, 1, true);
        if (demo && ((now_ms / 600) & 1)) text_c((L.x0 + L.x1) / 2, L.py - 24, "DEMONSTRAÇÃO", 1, 0xFFFFFF);
        if (paused) act = draw_pause();
        else if (!playing()) act = draw_end();
    }
    lap_image(0, 0, cols, rows, fb, W, H, ++serial);

    switch (act) {
    case DO_START:  click(); demo = false; start_match(state == STATE_TITLE ? start_stage : (state == STATE_GAMEOVER ? stage : 1)); break;
    case DO_RESUME: click(); paused = false; break;
    case DO_TITLE:  click(); quit_match(); break;
    case DO_EXIT:   lap_exit(); break;
    default: break;
    }
}

static void enter(void)
{
    lap_immersive(true);
    lap_keep_awake(true);
    for (int i = 0; i < 256; i++) sin_tab[i] = (int16_t)(32767 * sinf((float)i * 2 * PI_F / 256));
    rng = lap_random() | 1;
    now_ms = last_input = lap_millis();
    lap_caps_t caps;
    has_speaker = lap_caps(&caps, sizeof caps) != 0 || (caps.hardware & LAP_HW_SPEAKER) != 0;
    fx_ready = mus_ready = music_on = false;
    memset(vox, 0, sizeof vox);
    memset(&finger, 0, sizeof finger);
    cols = rows = 0;
    save_load();
    start_stage = 1;
    to_title();
}
static void leave(void)
{
    lap_hold_rotation(false);
    lap_immersive(false);
    lap_keep_awake(false);
    lap_tone_stop();
    if (mus_ready) lap_mixer_clear(LAP_MIX_MUSIC);
    if (fx_ready) lap_mixer_clear(LAP_MIX_EFFECTS);
    if (playing()) keep_record();
    if (save_dirty) lap_save("dados", &sv, sizeof sv);
    save_dirty = false;
    free_buffers();
    free(logo_px); free(logo_al);
    logo_px = NULL; logo_al = NULL;
}

static bool key(lap_key_t k, char ch)
{
    const uint32_t t = lap_millis();
    if (k == LAP_KEY_CHAR && ch >= 'A' && ch <= 'Z') ch = (char)(ch + 32);
    if (k == LAP_KEY_LEFT || (k == LAP_KEY_CHAR && ch == 'a')) { key_l = t + 130; return true; }
    if (k == LAP_KEY_RIGHT || (k == LAP_KEY_CHAR && ch == 'd')) { key_r = t + 130; return true; }
    if (k == LAP_KEY_ENTER || (k == LAP_KEY_CHAR && ch == ' ') || (k == LAP_KEY_UP && playing())) { key_act = true; return true; }
    if (k == LAP_KEY_CHAR && ch == 'p') { key_pause = true; return true; }
    if (k == LAP_KEY_CHAR && ch == 's') { next_sound(); return true; }
    if (k == LAP_KEY_BACK && state != STATE_TITLE) { key_back = true; return true; }    /* no titulo, VOLTAR fecha o jogo */
    return false;
}
/* Toque pronto (telas remotas). O dedo de verdade ja chega por lap_touch. */
static bool touch(int col, int row)
{
    if (!fb || lap_millis() - finger.seen < 500) return true;
    fake_tap = true;
    fake_x = clampi((2 * col + 1) * W / (2 * cols), 0, W - 1);
    fake_y = clampi((2 * row + 1) * H / (2 * rows), 0, H - 1);
    return true;
}

/* Icone colorido: tijolos, a bola e o peixe. SDK antigo usa o desenho em letras, abaixo. */
#ifdef LAP_ICON_PX
LAP_ICON_PX("999999.bbbbbb.eeeeee",
            "999999.bbbbbb.eeeeee",
            "....................",
            "...aaaaaa.dddddd....",
            "...aaaaaa.dddddd....",
            "....................",
            "....................",
            "............ff......",
            "............ff......",
            "....................",
            "..3......bbbb.......",
            "..33...bbbbbbbb.....",
            "..333.bbbbbbbb0b....",
            "...333bbbbbbbb0bb...",
            "..333.3bbbbbbbbbb...",
            "..33...3333333333...",
            "..3......3333.......",
            "....................");
#endif

LAP_GROUP(LAP_GROUP_USER);
LAP_APP(
    .id = "fishnoid", .name = "FISHNOID", .sub = "22/11/2026",
    .version = "3.0.0", .author = "wmo586, Gemini & Claude", .icon = LAP_ICON_SHARK,
    .color = LAP_CYAN,
    .icon_art = { "[==][==][]", "  [==][==]", "       o  ", " \\ .---.  ", "  X  ' o> ", " / '---'  " },
    .enter = enter, .leave = leave, .draw = draw, .key = key, .touch = touch
);
