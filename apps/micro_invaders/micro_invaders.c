/*
## v3.2.0 (Claude Opus 5.6 - Max) - 25/12/2026
- **Corrigido:** se a tela mudasse de tamanho bem na explosão da última nave, a partida seguia com zero naves.
- **Adicionado:** aviso de tiro duplo e triplo, e a nave ganha aparece no painel de vitória, pronta para jogar.
- **Alterado:** na coleção, vencer as 10 fases com uma nave libera a próxima, a começar pela do ZX81; todas as naves saem com tiro simples e ganham o duplo na fase 4 e o triplo na 7, como no modo normal.

## v3.1.0 (Claude Opus 5.6 - Max) - 25/12/2026
- **Adicionado:** modo coleção: vencer uma fase libera a nave daquele micro, e dá para jogar as 10 fases com a mesma nave; a vitrine mostra o que cada nave já venceu, e tudo fica gravado no cartão SD.
- **Alterado:** o especial E enche com 50 naves derrubadas sem morrer (quem está atacando vale 2), com a contagem no botão; cinco naves ganharam desenho novo, para as dez serem diferentes.

## v3.0.0 (Claude Opus 5.6 - Max) - 25/12/2026
- **Adicionado:** os invasores pensam: rasantes, mergulhos, zigue-zague e perseguição atirando, ataques em dupla e em grupo, mira para onde a nave foge e esquiva dos tiros; uma trilha sonora por fase, mais a do chefe, tocada no circuito de som do micro da fase; abertura de cada micro, com a tela e o barulho dele carregando.
- **Alterado:** a tela de cada fase respeita os limites de vídeo do micro (pontos, cores e blocos); controles, placar e menus têm um desenho só; dificuldade refeita, mais alta e crescente; efeitos nas ondas que cada micro sabia fazer; música mais alta.

## v2.1.0 (Claude Opus 5.6 - Max) - 25/12/2026
- **Corrigido:** empatar com o recorde não conta mais como recorde novo.
- **Adicionado:** o recorde fica gravado no cartão SD, junto com as opções de som e de inclinar.

## v2.0.0 (Claude Opus 5.6 - Max) - 25/12/2026
- **Corrigido:** o jogo não compilava no SDK atual (lap_image, LAP_SOUND_TICK e LAP_GROUP_GAMES); as setas não apareciam nos botões e a nave não parava ao soltar; a velocidade dependia da taxa de quadros; os tiros saíam sempre do mesmo micro; a mini-onda da fase 10 não acontecia.
- **Adicionado:** um cenário por geração, no modo de vídeo do micro da fase; 10 invasores animados; chefe com três ataques; três ondas por fase; modo em pé; pausa e escolha de fase; música, vibração, controle por inclinação, controle Bluetooth e demonstração automática.
- **Alterado:** gráficos em pixels no padrão do FISHNOID no lugar dos blocos; o especial E virou um anel que cresce; tiro duplo a partir da fase 4 e triplo a partir da 7; cada fase vencida devolve uma nave; dificuldade refeita. O recorde continua só na memória.
*/
/*
 * MICRO INVADERS - Criado por: wmo586 & Gemini (Google AI)
 * Atualizacao v3.2.0 por: wmo586 & Claude IA - 25/12/2026
 * Atualizacao v3.1.0 por: wmo586 & Claude IA - 25/12/2026
 * Atualizacao v3.0.0 por: wmo586 & Claude IA - 25/12/2026
 * Atualizacao v2.1.0 por: wmo586 & Claude IA - 25/12/2026
 * Atualizacao v2.0.0 por: wmo586 & Claude IA - 25/12/2026
 *
 * Desenho, letras, som e controles usam o motor do FISHNOID 3.0.0, dos mesmos autores.
 *
 * v1.0 - Space Invaders de 10 geracoes de micros: tiro automatico, especial E,
 *        mini-onda e chefe na fase 10, recorde so na memoria (sem cartao, sem teclado).
 *
 * COMO JOGAR
 *   toque    segure as setas da tela, ou arraste o dedo na arena; o tiro sai sozinho;
 *            o botao E solta o especial, que enche com 50 invasores derrubados sem morrer
 *   teclado  setas ou A/D movem, ENTER, espaco ou E solta o especial, P pausa, S troca o som
 *   controle direcional ou analogico move, A solta o especial, Start pausa, B volta
 *
 * COLECAO
 *   a mesma nave joga as 10 fases; vencer todas com ela libera a proxima, do ZX81 a AMIGA.
 *   O que cada nave ja venceu fica guardado, e ela continua da primeira fase que falta.
 *   Toda nave comeca com tiro simples e ganha o duplo na fase 4 e o triplo na 7.
 *
 * O recorde, as opcoes e a colecao ficam no cartao, em /sdcard/apps_data/micro_invaders.
 * Para zerar tudo, apague essa pasta com o jogo fechado.
 *
 * PARA MUDAR O JOGO
 *   dificuldade  a linha da fase em STAGES, logo abaixo: golpes, ritmo, tiros, ataques e pontaria
 *   bomba        BOMB_KILLS, quantos abates enchem o E
 *   invasores    fat_art, fine_art e zx_art: cada letra e um ponto, com o numero da cor
 *   naves        fat_ship, fine_ship e zx_ship, do mesmo jeito
 *   cores        VIDEO e AMIGA_PAL, a paleta de cada micro
 *   paisagens    paint_machine, um "case" para cada micro
 *   musicas      SONGS (ritmo, baixo e bateria), LEAD (melodia) e CHORD (acordes)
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
/* Regras e fases                                                     */
/* ------------------------------------------------------------------ */

#define MAX_STAGES   10
#define BOSS_STAGE   10     /* na ultima fase, depois da mini-onda, vem o chefe */
#define START_LIVES  3
#define WAVES        3      /* ondas de cada fase; a ultima fase tem uma, menor, e o chefe */
#define BOSS_HP      400
#define BOMB_KILLS   50     /* invasores derrubados sem morrer para encher o E; quem esta atacando vale 2 */
#define BOOT_T       2.1f   /* tempo da tela de abertura de cada micro, em segundos */

#define MAX_ENEMIES  25     /* 8x3 deitado, 5x5 em pe */
#define MAX_PBULLETS 30
#define MAX_EBULLETS 30
#define MAX_PARTS    120
#define MAX_POPS     6
#define MAX_BOOMS    10

enum {
    STATE_TITLE = 0,
    STATE_READY,            /* a onda entra em cena e o nome do micro aparece */
    STATE_PLAYING,
    STATE_ALERT,            /* o chefe esta chegando */
    STATE_CLEAR,            /* fase concluida */
    STATE_DYING,            /* o chefe explode */
    STATE_GAMEOVER,
    STATE_VICTORY,
    STATE_HANGAR            /* a colecao de naves */
};

/* Os invasores: cada fileira da fase usa um destes desenhos */
enum { MC_TV = 0, MC_MONITOR, MC_TECLADO, MC_GABINETE, MC_FITA, MC_DISQUETE, MC_DISCO5, MC_JOYSTICK, MC_CARTUCHO, MC_MOUSE, MC_COUNT };

typedef struct {
    char name[10];
    uint16_t year, kb;                      /* ano de lancamento e memoria */
    uint32_t body, accent, bullet;          /* cores do invasor no titulo e na fase 10 */
    uint8_t hp, step;                       /* golpes que aguenta e ritmo da marcha (menor = mais rapido) */
    uint8_t art[3];                         /* desenho da fileira de cima, do meio e de baixo */
    uint8_t fire, shot;                     /* espera entre tiros da formacao, em decimos, e velocidade deles */
    uint8_t dive, wing;                     /* espera entre ataques, em decimos, e quantos atacam ao mesmo tempo */
    uint8_t aim, duck;                      /* pontaria e esquiva, de 0 a 100 */
} stage_t;

/* Matrizes sem ponteiros, para nao exigir relocacao no .lap.
   PARA MUDAR UMA FASE basta editar a linha dela. */
static const stage_t STAGES[MAX_STAGES] = {
    { "ZX81",      1981,   1, 0xF0F0F0, 0xB4B4B4, 0xFFFFFF, 1, 17, { MC_TV,      MC_TECLADO,  MC_FITA },     11,  78, 26, 1, 20,  0 },
    { "APPLE II",  1977,   4, 0x3CF05A, 0x96FFA0, 0xB4FFB4, 1, 15, { MC_MONITOR, MC_GABINETE, MC_DISCO5 },   10,  84, 22, 2, 30,  8 },
    { "ATARI 800", 1979,   8, 0xE6C382, 0xFF821E, 0xFFDC46, 1, 14, { MC_TV,      MC_CARTUCHO, MC_JOYSTICK }, 9,  90, 19, 2, 40, 14 },
    { "PC XT",     1983, 128, 0xD7CDB9, 0xE628B4, 0x50FFFF, 2, 14, { MC_MONITOR, MC_GABINETE, MC_DISCO5 },   9,  95, 18, 2, 46, 18 },
    { "SPECTRUM",  1982,  48, 0x00DCF0, 0xF0DC00, 0xFF3CC8, 2, 13, { MC_TV,      MC_TECLADO,  MC_FITA },     8, 100, 16, 3, 52, 22 },
    { "MSX",       1983,  64, 0xEBEBF5, 0xFF5A3C, 0x78F0FF, 2, 12, { MC_TV,      MC_TECLADO,  MC_CARTUCHO }, 8, 104, 15, 3, 58, 26 },
    { "AMSTRAD",   1984,  64, 0xF5D21E, 0x3CD2FF, 0xFFF050, 3, 11, { MC_MONITOR, MC_TECLADO,  MC_FITA },     8, 108, 15, 3, 64, 30 },
    { "C64",       1982,  64, 0xAFA082, 0x78F0A0, 0xFF78D2, 3, 10, { MC_TV,      MC_TECLADO,  MC_JOYSTICK }, 7, 112, 14, 4, 70, 33 },
    { "BBC MICRO", 1981,  32, 0xF0EBD7, 0xE63232, 0x50E6FF, 3, 10, { MC_MONITOR, MC_TECLADO,  MC_DISCO5 },   7, 116, 13, 4, 76, 36 },
    { "AMIGA 500", 1987, 512, 0xEBE1CD, 0xFF50B4, 0x78FFFF, 3,  9, { MC_MONITOR, MC_MOUSE,    MC_DISQUETE }, 7, 120, 12, 4, 82, 38 }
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

static uint16_t *fb, *scene;            /* quadro da vez e cenario parado */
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

/* Disco cheio, borda suave: por linha, o miolo vai direto e so a borda faz conta */
static void disc(float x, float y, float r, uint32_t c, float al)
{
    const int y0 = clampi((int)floorf(y - r - 0.5f), cy0, cy1), y1 = clampi((int)ceilf(y + r + 0.5f), cy0, cy1);
    const uint16_t k = c565(c);
    const float in = r > 0.5f ? (r - 0.5f) * (r - 0.5f) : 0, out = (r + 0.5f) * (r + 0.5f);
    for (int j = y0; j < y1; j++) {
        const float dy = (float)j + 0.5f - y, o2 = out - dy * dy, i2 = in - dy * dy;
        if (o2 <= 0) continue;
        const float a = sqrtf(o2), b = i2 > 0 ? sqrtf(i2) : -1;
        const int x0 = clampi((int)floorf(x - a), cx0, cx1), x1 = clampi((int)ceilf(x + a), cx0, cx1);
        for (int i = x0; i < x1; i++) {
            const float dx = (float)i + 0.5f - x;
            if (fabsf(dx) <= b) { put(i, j, k, al); continue; }
            const float v = r + 0.5f - sqrtf(dx * dx + dy * dy);
            if (v > 0) put(i, j, k, v < 1 ? al * v : al);
        }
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
/* Traco grosso de pontas redondas; em cada linha, so o trecho por onde ele passa */
static void stroke(float ax, float ay, float bx, float by, float r, uint32_t c, float al)
{
    const float e = r + 1;
    const int y0 = clampi((int)floorf(fminf(ay, by) - e), cy0, cy1), y1 = clampi((int)ceilf(fmaxf(ay, by) + e), cy0, cy1);
    const float dx = bx - ax, dy = by - ay, len = dx * dx + dy * dy;
    const uint16_t k = c565(c);
    for (int j = y0; j < y1; j++) {
        const float py = (float)j + 0.5f - ay;
        float xa = ax, xb = bx;
        if (fabsf(dy) > 0.01f) { xa = ax + dx * clampf((py - e) / dy, 0, 1); xb = ax + dx * clampf((py + e) / dy, 0, 1); }
        const int x0 = clampi((int)floorf(fminf(xa, xb) - e), cx0, cx1), x1 = clampi((int)ceilf(fmaxf(xa, xb) + e), cx0, cx1);
        for (int i = x0; i < x1; i++) {
            const float px = (float)i + 0.5f - ax;
            const float t = len > 0 ? clampf((px * dx + py * dy) / len, 0, 1) : 0;
            const float ex = px - t * dx, ey = py - t * dy;
            const float v = r + 0.5f - sqrtf(ex * ex + ey * ey);
            if (v > 0) put(i, j, k, v < 1 ? al * v : al);
        }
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

static const char font_set[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:!?-+/x%'()\"*]>=";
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
    {0x08,0x04,0x02,0x02,0x02,0x04,0x08},
    {0x0A,0x0A,0x00,0x00,0x00,0x00,0x00}, {0x00,0x15,0x0E,0x1F,0x0E,0x15,0x00}, {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E},
    {0x10,0x08,0x04,0x02,0x04,0x08,0x10}, {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}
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

enum { FOE_FORM = 0, FOE_DIVE, FOE_BACK };      /* na formacao; atacando; voltando ao lugar */
enum { PLAN_DIVE = 0, PLAN_SWOOP, PLAN_WEAVE, PLAN_CHASE };     /* mergulho, rasante, zigue-zague e perseguicao */
typedef struct {
    bool on, stray;             /* stray: solto pelo chefe, sem lugar na formacao */
    uint8_t row, col, type, mode, plan, leg;
    int8_t side;                /* para que lado o ataque abre */
    int hp, max;
    float hit;
    float x, y, ang, v;         /* em voo: lugar, rumo e velocidade */
    float t, shot;              /* tempo no trecho e espera do proximo tiro */
    float ox, ow, duck;         /* esquiva: desvio, desvio querido e descanso */
} foe_t;
typedef struct { bool on; float x, y; } ray_t;                          /* tiro da nave */
typedef struct { bool on; uint8_t bit; float x, y, vx, vy, from; } bit_t;       /* tiro dos micros: um bit, 0 ou 1; from = onde a nave estava */
typedef struct { float x, y, vx, vy, life, max; uint8_t col; } part_t;  /* caco: col = cor do micro */
typedef struct { float x, y, life; uint8_t col; char s[16]; } pop_t;
typedef struct { float x, y, life, size; } boom_t;                      /* explosao */

static int state, stage, wave, score, lives, start_stage = 1;
static int charge;                      /* invasores contados para o E, de 0 a BOMB_KILLS */
static int hull;                        /* modo colecao: a nave da partida, de 1 a 10; 0 = modo normal, cada fase com a sua */
static int won_ship;                    /* a nave que a partida acabou de liberar, ou 0 */
static float state_t, demo_t;           /* segundos no estado atual e na demonstracao */
static bool paused, demo, new_best, invaded;
static foe_t foes[MAX_ENEMIES];
static ray_t rays[MAX_PBULLETS];
static bit_t bits[MAX_EBULLETS];
static part_t parts[MAX_PARTS];
static pop_t pops[MAX_POPS];
static boom_t booms[MAX_BOOMS];
static struct { float x, y, px, py, t, age, fire; int dir, pose, total, volley; } form;    /* formacao: alvo, de onde veio, tempo desde o passo e desde a entrada */
static float ship_x, ship_y, ship_v, lean, safe_t, gone_t, fire_t, muzzle_t;    /* gone_t: a nave explodiu e ainda nao voltou */
static struct { bool on, struck; float x, y, r; } pulse;                /* o especial E, um anel que cresce */
static float shake_t, ready_t, next_t;                                  /* next_t: respiro antes da proxima onda */
static struct { bool on; float x, y, dir, ph, hit, shot, mouth, glitch; int hp, turn, rain; } boss;
static uint32_t now_ms;                 /* relogio do quadro */
static float clock_s;                   /* o mesmo, em segundos, para animacoes */

/* ---- medidas da tela ---- */
static int cols, rows, cell_w, cell_h;
static struct {
    bool tall;                  /* aparelho em pe */
    int x0, y0, x1, y1;         /* miolo da arena */
    int py;                     /* altura do centro da nave */
    int cols, rows, gx, gy;     /* formacao: colunas, fileiras e distancia entre elas */
    int gx0, gy0;               /* a distancia normal; o ZX81 precisa de outra, em blocos de quatro */
    int fx, fy;                 /* canto da formacao no comeco da fase */
    float step, drop;           /* passo para o lado e descida, em pixels */
    int lx, rx, by0, bw, bh;    /* setas: esquerda em lx, direita em rx */
    int ex, ey, er;             /* botao E: centro e raio */
    int px, pyy, ppw, pph;      /* botao de pausa */
    float speed;                /* escala da velocidade pela altura do campo */
    float pace, wait;           /* a mesma para os invasores, e a espera entre ataques: deitado, o campo e baixo e eles dao mais tempo */
} L;

/* ---- o que fica gravado no cartao: os 12 primeiros bytes sao os mesmos desde a 2.1.0 ---- */
static struct {
    int best;
    uint8_t sound, tilt;
    uint8_t pick, spare[5];             /* nave escolhida na colecao, de 1 a 10 */
    uint16_t done[MAX_STAGES];          /* fases vencidas com cada nave, um bit para cada */
} sv = { .sound = 2, .pick = 1 };
#define OLD_SAVE 12
static int save_job = -1;
static bool save_dirty;

/* ------------------------------------------------------------------ */
/* O video de cada micro                                              */
/*                                                                    */
/* A tela do jogo nao e pintada direto no quadro. Tudo vai para uma   */
/* memoria de video com um numero de cor por ponto, na resolucao do   */
/* micro da fase, e scan_out faz o papel do circuito dele: a paleta   */
/* de fabrica e as limitacoes de cor da epoca. So os controles, o     */
/* placar e os menus sao desenhados fora dela.                        */
/* ------------------------------------------------------------------ */

enum { M_ZX81 = 1, M_APPLE, M_ATARI, M_PCXT, M_SPECTRUM, M_MSX, M_AMSTRAD, M_C64, M_BBC, M_AMIGA };     /* fase = micro */

typedef struct {
    uint8_t wide;               /* 1: ponto quadrado; 2: ponto com o dobro da largura */
    uint8_t ink, low, shot, bit, box, hot, fire, wave, mask, eye;       /* numero da cor de cada papel */
    uint32_t pal[16];
} video_t;

static const video_t VIDEO[MAX_STAGES] = {
    /* ZX81: preto no branco, so caracteres. O desenho sai de blocos de 4x4 */
    { 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, { 0xDEDED4, 0x141414 } },
    /* APPLE II, alta resolucao: a cor nasce da posicao do ponto, e dois acesos lado a lado ficam brancos */
    { 2, 3, 2, 3, 3, 0, 3, 5, 4, 0, 3, { 0x000000, 0xF046F0, 0x1EE646, 0xFFFFFF, 0x1EBEFF, 0xFF6E3C } },
    /* ATARI 800: 160 pontos por linha, e a cor do fundo muda a cada linha */
    { 2, 6, 5, 6, 5, 1, 6, 8, 12, 1, 6, { 0x000000, 0x000000, 0x4A1C10, 0x8C3C18, 0xD07830, 0xF8DC70, 0xFFFFFF, 0xA82828, 0xF06850, 0x70287C, 0xC070D0, 0x2860B8, 0x70B0F8, 0x287838, 0x80D068, 0xA8A8A8 } },
    /* PC XT com CGA: 320 pontos e quatro cores, sempre estas */
    { 1, 3, 1, 3, 3, 0, 3, 2, 1, 0, 3, { 0x000000, 0x55FFFF, 0xFF55FF, 0xFFFFFF } },
    /* SPECTRUM: um bit por ponto; cada bloco de 8x8 so tem uma tinta e um papel */
    { 1, 15, 13, 15, 14, 0, 15, 10, 13, 0, 15, { 0x000000, 0x0000D7, 0xD70000, 0xD700D7, 0x00D700, 0x00D7D7, 0xD7D700, 0xD7D7D7, 0x000000, 0x0000FF, 0xFF0000, 0xFF00FF, 0x00FF00, 0x00FFFF, 0xFFFF00, 0xFFFFFF } },
    /* MSX: quinze cores fixas e duas por grupo de oito pontos em cada linha */
    { 1, 15, 7, 15, 11, 1, 15, 9, 7, 1, 15, { 0x000000, 0x000000, 0x21C842, 0x5EDC78, 0x5455ED, 0x7D76FC, 0xD4524D, 0x42EBF5, 0xFC5554, 0xFF7978, 0xD4C154, 0xE6CE80, 0x21B03B, 0xC95BBA, 0xCCCCCC, 0xFFFFFF } },
    /* AMSTRAD, modo 0: 160 pontos e 16 cores, escolhidas entre 27 */
    { 2, 8, 7, 7, 10, 0, 8, 5, 10, 0, 8, { 0x000000, 0x000080, 0x0000FF, 0x800000, 0xFF0000, 0xFF8000, 0xFFFF00, 0xFFFF80, 0xFFFFFF, 0x0080FF, 0x00FFFF, 0x008000, 0x00FF00, 0x8000FF, 0xFF00FF, 0x808080 } },
    /* C64, multicor: 160 pontos, as 16 cores do VIC-II e quatro por bloco */
    { 2, 1, 15, 1, 7, 0, 1, 8, 3, 0, 1, { 0x000000, 0xFFFFFF, 0x883932, 0x67B6BD, 0x8B3F96, 0x55A049, 0x40318D, 0xBFCE72, 0x8B5429, 0x574200, 0xB86962, 0x505050, 0x787878, 0x94E089, 0x7869C4, 0x9F9F9F } },
    /* BBC MICRO, modo 2: oito cores puras; de 8 a 15 elas piscam com a cor oposta */
    { 2, 7, 3, 7, 3, 0, 7, 9, 6, 0, 7, { 0x000000, 0xFF0000, 0x00FF00, 0xFFFF00, 0x0000FF, 0xFF00FF, 0x00FFFF, 0xFFFFFF } },
    /* AMIGA 500: 32 cores escolhidas entre 4096, em AMIGA_PAL, e o fundo trocado a cada linha */
    { 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, { 0 } }
};
static const uint16_t AMIGA_PAL[32] = {     /* 4 bits por canal, como nos registradores dela */
    0x000, 0x012, 0xFFF, 0xEDC, 0xCBA, 0x998, 0x665, 0x334, 0xF5B, 0xB27, 0x613, 0xFA3, 0xE52, 0xFE9, 0x7FF, 0x3BF,
    0x16B, 0x135, 0x213, 0x425, 0x736, 0xA46, 0xE76, 0xFA8, 0xFCA, 0xF33, 0x7F9, 0xBDF, 0x889, 0x546, 0xD69, 0x89F
};

static int micro = 1;                   /* a maquina em cena */
static video_t vd;
static uint8_t *vram, *back;            /* a tela da vez e o cenario parado */
static uint8_t *cells, *cells_back;     /* SPECTRUM: tinta (4 bits) e papel (4 bits) de cada bloco */
static uint8_t *vt, *ct;                /* onde os desenhos caem agora */
static uint8_t *wiped;                  /* SPECTRUM: blocos que ja foram limpos neste quadro */
static uint16_t *raster;                /* cor do fundo em cada linha */
static bool ras_on;
static int VW, VH, PW = 1, CW;          /* pontos na largura e na altura, largura do ponto, blocos por linha */
static uint32_t pal24[32];
static uint16_t lut[32];
static int vflash;                      /* quadros com o fundo aceso: o clarao da epoca */

static void video_off(void)
{
    free(vram); free(back); free(cells); free(cells_back); free(wiped); free(raster);
    vram = back = cells = cells_back = wiped = NULL;
    raster = NULL;
}
static bool video_alloc(void)
{
    const size_t w = (size_t)(L.x1 - L.x0) + 8, h = (size_t)(L.y1 - L.y0) + 8;
    video_off();
    vram = malloc(w * h); back = malloc(w * h);
    cells = malloc(w * h / 32); cells_back = malloc(w * h / 32); wiped = malloc(w * h / 32);
    raster = malloc(h * sizeof(*raster));
    return vram && back && cells && cells_back && wiped && raster;
}
static uint32_t rgb12(uint16_t c) { return (uint32_t)(c >> 8 & 15) * 0x110000u + (uint32_t)(c >> 4 & 15) * 0x1100u + (uint32_t)(c & 15) * 0x11u; }
static int near24(uint32_t c, int from, int to)
{
    int at = from;
    int32_t best = 1 << 30;
    for (int i = from; i < to; i++) {
        const int r = (int)(c >> 16 & 255) - (int)(pal24[i] >> 16 & 255), g = (int)(c >> 8 & 255) - (int)(pal24[i] >> 8 & 255), b = (int)(c & 255) - (int)(pal24[i] & 255);
        const int32_t d = 3 * r * r + 5 * g * g + 2 * b * b;
        if (d < best) { best = d; at = i; }
    }
    return at;
}
/* Liga o micro da fase */
static void video_on(int st)
{
    micro = clampi(st, 1, MAX_STAGES);
    vd = VIDEO[micro - 1];
    for (int i = 0; i < 32; i++) {
        pal24[i] = micro == M_AMIGA ? rgb12(AMIGA_PAL[i]) : vd.pal[i & 15];
        if (micro == M_BBC && i > 7) pal24[i] = vd.pal[i & 7];
        lut[i] = c565(pal24[i]);
    }
    if (micro == M_AMIGA) {
        vd.ink = vd.shot = vd.eye = vd.hot = 2; vd.low = 13; vd.bit = 14; vd.box = vd.mask = 1; vd.fire = 11; vd.wave = 14;
    }
    PW = vd.wide;
    VW = (L.x1 - L.x0 + PW - 1) / PW;
    VH = L.y1 - L.y0;
    CW = (VW + 7) >> 3;
    ras_on = false;
    vflash = 0;
}

/* ---- pincel: medidas em pixels do quadro, como no resto do jogo ---- */

static int floor_div(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }
static void dot(int x, int y, int c)            /* um ponto do micro */
{
    if (x < 0 || x >= VW || y < 0 || y >= VH) return;
    if (micro != M_SPECTRUM) { vt[y * VW + x] = (uint8_t)c; return; }
    vt[y * VW + x] = c != 0;
    if (c) { uint8_t *a = ct + (y >> 3) * CW + (x >> 3); *a = (uint8_t)((*a & 0xF0) | c); }    /* a tinta vale para o bloco inteiro */
}
/* SPECTRUM: antes de um boneco, apaga a paisagem do bloco de 8x8 onde ele cai, uma vez por quadro.
   Era o jeito de ele nao sumir no meio do cenario, ja que o bloco so aceita uma tinta. */
static void wipe(int x, int y)
{
    if (micro != M_SPECTRUM || x < 0 || x >= VW || y < 0 || y >= VH) return;
    const int at = (y >> 3) * CW + (x >> 3);
    if (wiped[at]) return;
    wiped[at] = 1;
    ct[at] &= 0x0F;                             /* papel preto */
    for (int j = y & ~7; j < (y & ~7) + 8 && j < VH; j++) for (int i = x & ~7; i < (x & ~7) + 8 && i < VW; i++) vt[j * VW + i] = 0;
}
static void vbox(int x, int y, int w, int h, int c)
{
    x -= L.x0; y -= L.y0;
    if (micro == M_ZX81) { w = (w + 3) & ~3; h = (h + 3) & ~3; x = floor_div(x, 4) * 4; y = floor_div(y, 4) * 4; }
    const int a = floor_div(x, PW), b = floor_div(x + w + PW - 1, PW);
    for (int j = y; j < y + h; j++) for (int i = a; i < b; i++) dot(i, j, c);
}
static void vdot(float x, float y, int c) { const int s = micro == M_ZX81 ? 4 : 1; vbox((int)floorf(x), (int)floorf(y), s * PW, s, c); }
static void vline(float ax, float ay, float bx, float by, int c)
{
    const float dx = bx - ax, dy = by - ay;
    const int n = (int)fmaxf(fabsf(dx) / (float)PW, fabsf(dy)) + 1;
    for (int i = 0; i <= n; i++) dot(floor_div((int)floorf(ax + dx * (float)i / (float)n) - L.x0, PW), (int)floorf(ay + dy * (float)i / (float)n) - L.y0, c);
}
/* Anel de espessura w, em pontos do micro */
static void vring(float x, float y, float r, float w, int c)
{
    const int s = micro == M_ZX81 ? 4 : 1;
    const float n = r - w;
    for (int j = -(int)r - s; j <= (int)r + s; j += s) {
        const float dy = (float)j, o = r * r - dy * dy, i = n > 0 ? n * n - dy * dy : 0;
        if (o <= 0) continue;
        const float a = sqrtf(o), b = i > 0 ? sqrtf(i) : 0;
        const int len = (int)ceilf(a - b);
        vbox((int)(x - a), (int)y + j, len < PW ? PW : len, s, c);
        vbox((int)(x + b), (int)y + j, len < PW ? PW : len, s, c);
    }
}
static void vdisc(float x, float y, float r, int c)
{
    for (int j = -(int)r; j <= (int)r; j++) {
        const float a = sqrtf(fmaxf(0, r * r - (float)(j * j)));
        if (a > 0) vbox((int)(x - a), (int)y + j, (int)(2 * a), 1, c);
    }
}

/* ---- letras: 8x8 nas maquinas de ponto fino, 3x5 esticado nas de ponto largo ---- */

static const char tiny_set[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:!?-+/\"*()>=]";
static const uint16_t tiny_px[] = {     /* cinco linhas de tres pontos */
    025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 072227, 011152, 055655, 044447, 057755, 065555, 025552, 065644, 025573, 065655, 034216, 072222,
    055557, 055552, 055775, 055255, 055222, 071247, 075557, 026227, 061247, 061216, 055711, 074616, 034757, 071222, 075757, 075716,
    000002, 000024, 002020, 022202, 061202, 000700, 002720, 011244, 055000, 005250, 012221, 042224, 042124, 007070, 062226
};
static int say_step(int e) { return PW == 2 ? (e == 1 ? 8 : 12) : 8 * e; }
static int say_h(int e) { return PW == 2 ? (e == 1 ? 10 : 14) : 7 * e; }
static int say_w(const char *s, int e)
{
    int n = 0, ac;
    while (*s) { next_char(&s, &ac); n++; }
    return n * say_step(e);
}
/* Escreve com as letras do micro; box >= 0 pinta o fundo de cada letra (video invertido) */
static void say(int x, int y, const char *s, int e, int c, int box)
{
    if (micro == M_ZX81 || micro == M_SPECTRUM) { x = L.x0 + ((x - L.x0 + 4) & ~7); y = L.y0 + ((y - L.y0 + 4) & ~7); }        /* so cabem nas casas do texto */
    while (*s) {
        int ac;
        const char ch = next_char(&s, &ac);
        if (box >= 0 && micro == M_SPECTRUM) for (int k = 0; k < e * e; k++) wipe(x - L.x0 + k % e * 8, y - L.y0 + k / e * 8);
        if (box >= 0) vbox(x - (PW == 2 ? 2 : 0), y - (PW == 2 ? 2 : 0), say_step(e), PW == 2 ? say_h(e) + 4 : 8 * e, box);
        const int lx = floor_div(x - L.x0, PW), ly = y - L.y0;
        if (PW == 2 && e == 1) {
            const int at = ch == ' ' ? -1 : find_char(tiny_set, ch);
            if (at >= 0) for (int r = 0; r < 10; r++) for (int k = 0; k < 3; k++) if (tiny_px[at] >> (14 - r / 2 * 3 - k) & 1) dot(lx + k, ly + r, c);
            for (int q = 0; q < 2 && ac && ac < 5; q++) { dot(lx + (ac == 1 ? 2 : ac == 2 ? 0 : 1), ly - 3 + q, c); if (ac == 4) dot(lx, ly - 3 + q, c); }
            if (ac == 5) dot(lx + 1, ly + 10, c);
        } else {
            const int at = ch == ' ' ? -1 : find_char(font_set, ch), ew = PW == 2 ? 1 : e, x1 = PW == 2 ? 0 : 1;
            if (at >= 0) for (int r = 0; r < 7 * e; r++) for (int k = 0; k < 5 * ew; k++)
                if (font_px[at][r / e] >> (4 - k / ew) & 1) dot(lx + x1 * e + k, ly + r, c);
            for (int r = 0; r < 2 && ac; r++) {
                const int bits = ac == 5 ? (r ? 0x08 : 0x04) : accent_px[ac - 1][r], oy = ac == 5 ? 7 + r : r - 2;
                for (int k = 0; k < 5; k++) if (bits >> (4 - k) & 1) for (int q = 0; q < e * ew; q++) dot(lx + (k + x1) * ew + q % ew, ly + oy * e + q / ew, c);
            }
        }
        x += say_step(e);
    }
}
static void say_c(int xc, int y, const char *s, int e, int c, int box) { say(xc - say_w(s, e) / 2, y, s, e, c, box); }

/* ---- do numero de cor para a tela ---- */

/* APPLE II: cada byte cobre sete pontos e escolhe um par de cores (violeta e verde, ou azul e laranja).
   Ponto par ou impar aceso sozinho da uma cor de cada par; dois vizinhos acesos dao branco. */
static void apple_line(const uint8_t *s, uint16_t *d, int w, const uint16_t *k)
{
    static uint8_t on[MAX_W + 2], hi[MAX_W + 2];
    for (int b = 0; b < w; b += 7) {
        int warm = 0;
        for (int x = b; x < b + 7 && x < w; x++) { const int c = s[x >> 1]; warm += c > 3 ? 1 : (c == 1 || c == 2 ? -1 : 0); }
        for (int x = b; x < b + 7 && x < w; x++) {
            const int c = s[x >> 1];
            hi[x + 1] = warm > 0;
            on[x + 1] = c == 3 || ((c == 1 || c == 4) && !(x & 1)) || ((c == 2 || c == 5) && (x & 1));
        }
    }
    on[0] = on[w + 1] = 0;
    for (int x = 0; x < w; x++) {
        const uint8_t *o = on + x + 1;
        const int odd = x & 1, warm = hi[x + 1];
        if (*o) d[x] = o[-1] || o[1] ? k[3] : k[odd ? (warm ? 5 : 2) : (warm ? 4 : 1)];
        else d[x] = o[-1] && o[1] ? k[odd ? (warm ? 4 : 1) : (warm ? 5 : 2)] : k[0];
    }
}
static void scan_out(void)
{
    const int w = L.x1 - L.x0;
    uint16_t k[32];
    memcpy(k, lut, sizeof k);
    if (micro == M_BBC) for (int i = 8; i < 16; i++) k[i] = lut[(now_ms / 160) & 1 ? i - 8 : 15 - i];
    if (vflash > 0) {                   /* clarao: o fundo acende; no ZX81 a tela inteira inverte */
        if (micro == M_ZX81) { k[0] = lut[1]; k[1] = lut[0]; }
        else k[0] = 0xFFFF;
    }
    for (int y = 0; y < VH; y++) {
        const uint8_t *s = vram + y * VW;
        uint16_t *d = fb + (L.y0 + y) * W + L.x0;
        if (micro == M_APPLE) { apple_line(s, d, w, k); continue; }
        if (micro == M_SPECTRUM) {
            const uint8_t *a = cells + (y >> 3) * CW;
            for (int x = 0; x < w; x++) d[x] = k[s[x] ? a[x >> 3] & 15 : a[x >> 3] >> 4];
            continue;
        }
        if (ras_on && vflash <= 0) k[0] = raster[y];
        if (PW == 1) for (int x = 0; x < w; x++) d[x] = k[s[x]];
        else for (int x = 0; x < w; x++) d[x] = k[s[x >> 1]];
    }
}

/* ---- do desenho em cores cheias para a memoria de video do cenario ---- */

#define KEY 0xF81F              /* rosa puro: onde o fundo aparece */
static const uint8_t bayer[4][4] = { {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5} };

static int pick(uint16_t p, const uint8_t *use, int n, float d)
{
    int at = use[0];
    float best = 1e12f;
    const float r = (float)(p >> 11) * 8.2258f + d, g = (float)(p >> 5 & 63) * 4.0476f + d, b = (float)(p & 31) * 8.2258f + d;
    for (int i = 0; i < n; i++) {
        const uint32_t c = pal24[use[i]];
        const float dr = r - (float)(c >> 16 & 255), dg = g - (float)(c >> 8 & 255), db = b - (float)(c & 255);
        const float e = dr * dr * 0.32f + dg * dg * 0.50f + db * db * 0.22f;
        if (e < best) { best = e; at = use[i]; }
    }
    return at;
}
/* Passa a arena pintada em cv para back, com as cores de use e pontilhado de forca spread */
static void digitize(const uint8_t *use, int n, float spread)
{
    for (int y = 0; y < VH; y++)
        for (int x = 0; x < VW; x++) {
            const uint16_t p = cv[(L.y0 + y) * W + clampi(L.x0 + x * PW, 0, W - 1)];
            back[y * VW + x] = p == KEY ? 0 : (uint8_t)pick(p, use, n, (((float)bayer[y & 3][x & 3] + 0.5f) / 16 - 0.5f) * spread);
        }
}
/* Deixa no maximo keep cores em cada bloco de bw x bh; a cor 0 nao conta se free0 */
static void limit_cells(int bw, int bh, int keep, bool free0)
{
    for (int by = 0; by < VH; by += bh)
        for (int bx = 0; bx < VW; bx += bw) {
            int count[32] = { 0 }, ok[8], k = 0;
            for (int y = by; y < by + bh && y < VH; y++) for (int x = bx; x < bx + bw && x < VW; x++) count[back[y * VW + x] & 31]++;
            if (free0) { count[0] = 0; ok[k++] = 0; }
            for (int i = 0; i < keep; i++) {
                int a = -1;
                for (int c = 0; c < 32; c++) if (count[c] && (a < 0 || count[c] > count[a])) a = c;
                if (a < 0) break;
                ok[k++] = a; count[a] = 0;
            }
            for (int y = by; y < by + bh && y < VH; y++) for (int x = bx; x < bx + bw && x < VW; x++) {
                uint8_t *p = &back[y * VW + x];
                int at = ok[0];
                int32_t best = 1 << 30;
                for (int i = 0; i < k; i++) {
                    const uint32_t a = pal24[*p], b = pal24[ok[i]];
                    const int r = (int)(a >> 16 & 255) - (int)(b >> 16 & 255), g = (int)(a >> 8 & 255) - (int)(b >> 8 & 255), l = (int)(a & 255) - (int)(b & 255);
                    const int32_t d = 3 * r * r + 5 * g * g + 2 * l * l;
                    if (d < best) { best = d; at = ok[i]; }
                }
                *p = (uint8_t)at;
            }
        }
}
/* SPECTRUM: separa back em pontos acesos e cores por bloco */
static void split_cells(void)
{
    for (int by = 0; by < VH; by += 8)
        for (int bx = 0; bx < VW; bx += 8) {
            int count[16] = { 0 }, paper = 0, ink = 0;
            for (int y = by; y < by + 8 && y < VH; y++) for (int x = bx; x < bx + 8 && x < VW; x++) count[back[y * VW + x] & 15]++;
            for (int c = 1; c < 16; c++) if (count[c] > count[paper]) paper = c;
            for (int c = 0; c < 16; c++) if (c != paper && count[c] && (ink == 0 || count[c] > count[ink])) ink = c;
            if (count[0] && paper) { ink = paper; paper = 0; }              /* preto, se houver, e sempre o papel */
            cells_back[(by >> 3) * CW + (bx >> 3)] = (uint8_t)(ink | paper << 4);
            for (int y = by; y < by + 8 && y < VH; y++) for (int x = bx; x < bx + 8 && x < VW; x++) back[y * VW + x] = back[y * VW + x] != paper;
        }
}
/* ZX81: cada casa de 8x8 e um caractere: quatro blocos pretos ou brancos, ou o cinza pontilhado */
static void zx_cells(void)
{
    for (int by = 0; by < VH; by += 8)
        for (int bx = 0; bx < VW; bx += 8) {
            int q[4] = { 0 }, n[4] = { 0 };
            for (int y = by; y < by + 8 && y < VH; y++) for (int x = bx; x < bx + 8 && x < VW; x++) {
                const uint16_t p = cv[(L.y0 + y) * W + L.x0 + x];
                const int i = (y - by) / 4 * 2 + (x - bx) / 4;
                q[i] += p >> 5 & 63; n[i]++;
            }
            for (int i = 0; i < 4; i++) q[i] = n[i] ? q[i] / n[i] : 63;
            for (int h = 0; h < 2; h++) {
                const bool grey = q[h * 2] > 20 && q[h * 2] < 45 && q[h * 2 + 1] > 20 && q[h * 2 + 1] < 45;
                for (int y = by + h * 4; y < by + h * 4 + 4 && y < VH; y++) for (int x = bx; x < bx + 8 && x < VW; x++)
                    back[y * VW + x] = grey ? (uint8_t)((x + y) & 1) : (uint8_t)(q[h * 2 + (x - bx) / 4] < 32);
            }
        }
}
/* Fundo que muda de cor a cada linha: n cores, levadas para as que a maquina sabe fazer */
static void raster_sky(int y0, int y1, const uint32_t *c, int n, int bits, int band)
{
    for (int y = 0; y < VH; y++) {
        const int at = clampi((y + L.y0 - y0) / band * band, 0, y1 - y0 - 1);
        const float t = (float)at / (float)(y1 - y0 > 1 ? y1 - y0 - 1 : 1) * (float)(n - 1), odd = band == 1 && (y & 1) ? 0.5f : 0;
        const int i = clampi((int)t, 0, n - 2);
        const uint32_t v = lerp24(c[i], c[i + 1], t - (float)i);
        uint32_t o = 0;
        for (int s = 16; s >= 0; s -= 8) {
            const int top = (1 << bits) - 1, q = clampi((int)((float)(v >> s & 255) * (float)top / 255 + 0.25f + odd), 0, top);     /* linhas alternadas arredondam diferente e somam tons */
            o |= (uint32_t)(q * 255 / top) << s;
        }
        raster[y] = c565(o);
    }
    ras_on = true;
}

/* ------------------------------------------------------------------ */
/* Som: dois canais do misturador do firmware, a 16 kHz               */
/*                                                                    */
/* lap_tone poe as notas em fila, uma atras da outra, e o efeito sai  */
/* atrasado quando varios micros explodem juntos. Aqui cada           */
/* efeito e somado na hora; a musica vai no canal dela.               */
/* ------------------------------------------------------------------ */

#define RATE 16000
enum { WV_SQUARE = 0, WV_TRI, WV_SAW, WV_SINE, WV_NOISE, WV_PULSE };
typedef struct { uint8_t wave, vol; uint16_t f0, f1, ms, wait; } note_t;     /* f0 desliza ate f1 */

#define VOICES 8
static struct { uint8_t wave; int vol, wait, pos, len; uint32_t ph, inc, noise; float f0, f1; int env; } vox[VOICES];
static bool has_speaker, fx_ready, mus_ready, music_on;
static uint32_t fx_until;               /* ate que instante ja ha efeito escrito */

/* Durante a fase, os efeitos usam o que a maquina tinha: 1 bit so faz quadrada e chiado, sem volume;
   os PSG, quadrada e chiado em 16 volumes; o C64 e a AMIGA, tudo. */
static int fx_bits(void) { return state == STATE_TITLE || state == STATE_HANGAR || micro >= M_AMIGA || micro == M_C64 ? 0 : (micro == M_ATARI || micro >= M_MSX ? 4 : 1); }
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
        vox[k].wave = fx_bits() && n[i].wave != WV_NOISE ? (uint8_t)WV_SQUARE : n[i].wave; vox[k].vol = n[i].vol; vox[k].wait = n[i].wait * (RATE / 1000);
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
    const int bits_ = fx_bits();
    memset(sum, 0, sizeof sum);
    for (int v = 0; v < VOICES; v++) {
        for (int i = 0; i < n && vox[v].pos < vox[v].len; i++) {
            if (vox[v].wait > 0) { vox[v].wait--; continue; }
            if ((vox[v].pos & 31) == 0) {
                const float t = (float)vox[v].pos / (float)vox[v].len;
                vox[v].inc = (uint32_t)((vox[v].f0 + (vox[v].f1 - vox[v].f0) * t) * (4294967296.0f / RATE));
                vox[v].env = (int)((float)vox[v].vol * (1 - t) * (vox[v].pos ? 1 : 0.4f));
                if (bits_ == 4) vox[v].env = (vox[v].env + 3) / 7 * 7;
                if (bits_ == 1) vox[v].env = t < 0.7f ? (vox[v].vol < 15 ? 6 : (vox[v].vol < 20 ? 18 : 30)) : 0;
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


/* ---- a musica do menu: um sintetizador nosso, sem dono ---- */

/* Cada letra e um passo (semicolcheia): 0-9 e a-e sao os graus da escala de
   do maior, da nota do central para cima; ponto segura. Uma linha por compasso. */
#define BARS 16
static const char mus_lead[BARS][17] = {        /* a marcha dos micros */
    "c...9.c...e.d.c.", "9...7...5.......", "a...7.a...c.b.a.", "b...8...6.......",
    "c...9.c...e.d.c.", "b...9...7...9...", "8.6.4.6.8.b.a.8.", "9.......c.......",
    "7.a.c.a.7.a.c.a.", "7.9.b.9.7.9.b.9.", "6.8.b.8.6.8.b.8.", "9...c...9...7...",
    "a.a...c.a...7...", "b.b...d.b...8...", "9.9...b.9...6...", "5.......5.7.9.b."
};
static const uint8_t mus_root[BARS] = { 5, 5, 3, 4, 5, 0, 4, 5, 3, 0, 4, 5, 3, 4, 2, 5 };
static const uint8_t mus_arp[8] = { 0, 2, 4, 7, 4, 2, 7, 4 };       /* graus acima do baixo */

static struct { uint32_t ph, inc; int32_t amp; int att; uint8_t wave, dec; } mv[6];    /* baixo, arpejo x2, melodia, caixa, bumbo */
static int mus_step, mus_left;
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
static void mus_note(int v, float hz_, int amp, int dec, int wave)
{
    mv[v].inc = (uint32_t)(hz_ * (4294967296.0f / RATE));
    mv[v].amp = amp << 8; mv[v].dec = (uint8_t)dec; mv[v].wave = (uint8_t)wave; mv[v].att = 0;
}
static void mus_next(void)
{
    const int bar = mus_step / 16 % BARS, s = mus_step % 16, root = mus_root[bar];
    const int low = root >= 3 ? root - 14 : root - 7;       /* baixo entre 87 e 165 Hz: sai ate em alto-falante pequeno */
    const char ch = mus_lead[bar][s];
    if (ch != '.') mus_note(3, deg_hz(ch <= '9' ? ch - '0' : ch - 'a' + 10), 4300, 12, WV_PULSE);
    if (!(s & 1)) mus_note(0, deg_hz(low + (s & 2 ? 7 : 0) - (s == 14 ? 3 : 0)), 7200, 11, WV_TRI);
    mus_note(1 + (s & 1), deg_hz(root + mus_arp[s & 7]), 1500, 10, WV_SQUARE);
    if (s == 0 || s == 8 || s == 11) mus_note(5, 130, 9000, 10, 7);
    if (s == 4 || s == 12) mus_note(4, 8000, 2600, 10, WV_NOISE);
    else if (s % 4 == 2) mus_note(4, 8000, 800, 8, WV_NOISE);
    mus_left = RATE * 60 / 126 / 4;
    mus_step = (mus_step + 1) % (16 * BARS);
}
static void menu_render(int16_t *out, int n)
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
            else if (mv[v].wave == 7) {         /* bumbo: o tom cai com o volume */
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

/* ------------------------------------------------------------------ */
/* As trilhas das fases                                               */
/*                                                                    */
/* Cada fase toca no circuito de som do micro dela, refeito aqui com  */
/* as mesmas vozes, os mesmos degraus de volume e as mesmas notas     */
/* possiveis. A partitura anda a 50 quadros por segundo, como a       */
/* interrupcao de video que marcava o tempo naquelas maquinas.        */
/* ------------------------------------------------------------------ */

#define SONG_BOSS 11
#define TICK (RATE / 50)

/* Partitura: 0-9 e a-z sao semitons acima do do de base (0 = do, c = do de cima, o = mais uma
   oitava); ponto segura a nota, traco cala. Uma linha por compasso. */
typedef struct {
    uint8_t speed, steps, bars;     /* quadros por passo, passos por compasso, compassos */
    uint8_t base, low;              /* do de base da melodia e do baixo, em notas MIDI (60 = do central) */
    char arp[17];                   /* acompanhamento: 0-3 = nota do acorde, * = acorde rodando a cada quadro */
    char bass[2][17], drum[2][17];  /* baixo, em semitons sobre o acorde, e bateria (k s h), em compassos alternados */
} song_t;
static const song_t SONGS[SONG_BOSS + 1] = {
    { 6, 16, 1, 60, 36, "................", { "................", "................" }, { "................", "................" } },
    { 6, 16, 1, 60, 36, "................", { "................", "................" }, { "................", "................" } },     /* ZX81: so o pulso da marcha */
    { 6, 16, 16, 60, 36, "................", { "................", "................" }, { "................", "................" } },   /* APPLE II: duas vozes, escritas em DUET */
    { 7, 16, 16, 60, 38, "0.1.2.1.0.1.2.1.", { "0..00.0.0..00.7.", "0..00.0.c..70.7." }, { "k..hs..hk.khs..h", "k..hs..hk.khs.ss" } },
    { 5, 16, 12, 60, 48, "................", { "0.4.7.9.a.9.7.4.", "0.4.7.9.a.9.7.4." }, { "k...s...k...s...", "k...s...k.k.s.s." } },
    { 5, 16, 16, 60, 40, "0123012301230123", { "0..0..0.0..0..c.", "0..0..0.c.a.7.5." }, { "k..h..k.s..h..h.", "k..h..k.s..hs.ss" } },
    { 5, 16, 16, 60, 41, "0.120.120.120.12", { "0.c.0.c.0.c.0.c.", "0.c.0.c.0.c.7.a." }, { "k.h.s.h.k.k.s.h.", "k.h.s.h.k.k.s.ss" } },
    { 7, 16, 16, 60, 40, "*...*...*...*...", { "0.......0..0....", "0.......0...7..." }, { "k..s..s.k..s.s..", "k..s..s.k.ks.ss." } },
    { 6, 16, 16, 60, 36, "*.......*.......", { "0..0..c.0..0c.0.", "0..0..c.0.a.7.a." }, { "k.h.s.h.k.k.s.h.", "k.h.s.h.k.k.s.sh" } },
    { 4, 12, 16, 60, 43, "..1.2...1.2.",     { "0.....7.....", "0.....7..5.." },         { "k.h.h.s.h.h.", "k.h.h.s.h.s." } },
    { 6, 16, 16, 60, 33, "0...............", { "0..0..c.0..0..c.", "0..0..c.0.7.a.c." }, { "k..hs..hk.k.s..h", "k..hs..hk.k.s.ss" } },
    { 5, 16, 8, 60, 40, "0...0...0..0..0.", { "0.0.c.0.0.b.0.7.", "0.0.c.0.0.c.b.7." }, { "k.h.s.h.kkh.s.h.", "k.h.s.h.kkk.s.ss" } }
};
/* Volume de cada trilha, em 64 avos, para todas soarem com a mesma forca */
static const uint8_t SONG_VOL[SONG_BOSS + 1] = { 64, 200, 37, 34, 43, 23, 31, 31, 28, 37, 35, 31 };
static const char LEAD[SONG_BOSS + 1][16][17] = {
    { "" }, { "" },
    {   /* APPLE II: invencao a duas vozes, em la menor */
        "9.c.g.c.9.8.9.b.", "c.9.e.c.b.7.b.e.", "g.e.c.g.h.g.e.c.", "8.b.g.b.4.......",
        "9bcb989bcegecbce", "hgeghgece.b.7...", "g.c.g.c.h.c.9.c.", "b.g.8.b.9.......",
        "0.4.7.c.b.7.4.7.", "2.7.b.e.c.b.9.b.", "c.9.4.9.c.e.g.e.", "b.7.4.7.b.......",
        "9.5.9.c.h.c.9.c.", "7.4.7.c.g.c.7.c.", "5.9.e.9.8.b.e.b.", "9...4...9......."
    }, {   /* ATARI 800: cavalgada no deserto, em re menor */
        "9...e.....c.9...", "7.5.2...........", "9...e.....h.g...", "e...............",
        "h...g.e...c.a...", "c...9.7...4.7...", "a...9.7...9.d...", "e...........9.c.",
        "e.e.h.e.c.e.9...", "c.c.h.c.9.c.5...", "7.7.c.g.e.c.b.c.", "a.....9.7.......",
        "5...a...e...h...", "g...c...7...c...", "d...g...d...9...", "e..............."
    }, {   /* PC XT: boogie em do, doze compassos */
        "7.9.c.9.7.4.0...", "3.4.7.9.7.......", "c.c.a.9.7.9.a.9.", "7.4.3.4.0.......",
        "c.e.h.e.c.9.5...", "8.9.c.e.c.......", "7.9.c.g.f.g.c...", "a.9.7.4.3.4.0...",
        "b.e.j.e.b.7.2...", "c.h.9.c.5.......", "0.4.7.a.9.7.4.7.", "7.......7.9.b...", "", "", "", ""
    }, {   /* SPECTRUM: corrida em mi menor */
        "g..e..b.g..e..b.", "9.b.e.b.9.7.6.4.", "7..c..g.7..c..g.", "9..e..i.l.i.e.9.",
        "n..l..j.i..g..e.", "g..e..b.7...b.e.", "c..9..g.c.e.g.l.", "n.l.i.f.b.......",
        "j.......g.......", "i.......e.......", "g...j...n...j...", "l.j.i.g.e.g.i.j.",
        "o.......j.......", "l.......i.......", "n.l.i.f.n.l.i.f.", "b.f.i.n.r......."
    }, {   /* MSX: heroi de nave, em la menor */
        "9.....c.h.....g.", "e.....b.7.......", "c.....e.g.......", "g.j.l...j.g.e...",
        "c.....e.h.....l.", "j.....g.e.....b.", "g.....e.c.....7.", "8...b...g.......",
        "l...j.h...g.h...", "n...l.j...h.j...", "o.....n.l.....g.", "j.....g.c.......",
        "l.l.j.h.j.j.h.g.", "h.h.g.e.g.g.e.b.", "c...e...g...j...", "l..............."
    }, {   /* AMSTRAD: caravana, em mi com a segunda baixa */
        "4...5.4...8.9...", "b.9.8.9.8.5.4...", "c...b.9...c.b.9.", "8.9.b.9.8.......",
        "c.e.g.e.c.b.9...", "b.c.e.c.b.9.7...", "9.b.c.b.9.8.5...", "4.5.8.5.4.......",
        "g...h.g...k.l...", "n.l.k.l.k.h.g...", "h.g.h.l.h.g.e.c.", "b...............",
        "e.h.l.h.e.c.9...", "c.g.l.g.c.b.9...", "h.h.g.h.l.k.h.g.", "g...........b.8."
    }, {   /* C64: castelo a noite, em do menor */
        "c...........e.f.", "e.....c.7.......", "8...c...f...e.c.", "e...............",
        "j...........h.f.", "h.....f.a.......", "8...c...h...f.e.", "b.......e.......",
        "c.f.j.f.c.f.j.m.", "o...m...j...f...", "k.k.j.f.c...f...", "h.h.f.e.a...e...",
        "c.f.j.f.c.f.j.m.", "r...q...m...j...", "k...h...c...f...", "e...b...n...j..."
    }, {   /* BBC MICRO: jiga do mar, em sol, tres por tempo */
        "7.b.e.j.e.b.", "c.g.e.c.b.9.", "b.e.b.7.b.e.", "9.b.9.6.2.6.",
        "7.b.e.j.e.b.", "c.e.g.e.c.9.", "b.9.7.9.6.2.", "7...7.7.....",
        "g.j.g.e.b.7.", "c.e.c.9.7.4.", "2.7.b.e.b.7.", "9.e.c.b.9.6.",
        "g.j.g.e.b.7.", "c.g.j.g.e.c.", "b.e.b.9.6.9.", "7.....7....."
    }, {   /* AMIGA 500: crepusculo, em la menor */
        "g.....e.c.....9.", "c...........9.c.", "e.....c.7.....4.", "7.......b.......",
        "g.....j.l.....g.", "h...........g.e.", "e.....h.l.....h.", "g.......k.......",
        "l...g...c...g...", "l...h...c...h...", "j...g...c...g...", "j...e...b...e...",
        "l.n.o.n.l...g...", "h.j.l.j.h...c...", "e.g.h.g.e...9...", "8...b...e...g..."
    }, {   /* o chefe */
        "g...g...f...g...", "b...............", "h...h...g...h...", "g...........e.f.",
        "j...j...i...j...", "n.......l.......", "m...j...g...d...", "f...i...l...n...", "", "", "", "", "", "", "", ""
    }
};
/* APPLE II: a segunda voz, uma oitava ou duas abaixo */
static const char DUET[16][17] = {
    "9...g...c...g...", "e...l...7...j...", "c...j...5...h...", "4...g...8...b...",
    "9.g.c.g.9.g.c.g.", "e.l.h.l.7.j.b.j.", "c.j.g.j.5.h.9.h.", "4.g.8.g.9...9...",
    "c.7.4.7.c.7.4.7.", "7.e.b.e.7.e.b.e.", "9.g.c.g.9.g.c.g.", "4.b.7.b.4.b.7.b.",
    "5.c.9.c.5.c.9.c.", "c.j.g.j.0.7.4.7.", "e.l.h.l.4.b.8.b.", "9.g.c.g.9......."
};
/* Os acordes: raiz e tipo (m menor, M maior, 7 com setima, d diminuto, 5 so quinta), dois por compasso */
static const char CHORD[SONG_BOSS + 1][16][5] = {
    { "0M0M" }, { "0M0M" }, { "9m9m", "2m7M", "0M5M", "4M4M", "9m9m", "2m7M", "0M5M", "4M9m", "0M0M", "7M7M", "9m9m", "4m4m", "5M5M", "0M0M", "2m4M", "9m9m" },
    { "2m2m", "2m2m", "2m2m", "2m2m", "aMaM", "0M0M", "7m9M", "2m2m", "2m2m", "5M5M", "0M0M", "7m7m", "aMaM", "0M0M", "9M9M", "2m2m" },
    { "0707", "0707", "0707", "0707", "5757", "5757", "0707", "0707", "7777", "5757", "0707", "7777", "0M0M", "0M0M", "0M0M", "0M0M" },
    { "4m4m", "4m4m", "0M0M", "2M2M", "4m4m", "7M7M", "9m9m", "bMbM", "0M0M", "2M2M", "4m4m", "4m4m", "0M0M", "2M2M", "bMbM", "bMbM" },
    { "5M5M", "7M7M", "9m9m", "9m9m", "5M5M", "7M7M", "0M0M", "4M4M", "5M5M", "7M7M", "9m9m", "0M0M", "5M5M", "7M7M", "9m9m", "9m9m" },
    { "4M4M", "4M4M", "5M5M", "4M4M", "9m9m", "7M7M", "5M5M", "4M4M", "4M4M", "4M4M", "5M5M", "4M4M", "2m2m", "9m9m", "5M5M", "4M4M" },
    { "0m0m", "0m0m", "8M8M", "aMaM", "0m0m", "3M3M", "5m5m", "7M7M", "0m0m", "0m0m", "8M8M", "aMaM", "0m0m", "3M3M", "5m5m", "7M7M" },
    { "7M7M", "0M0M", "7M7M", "2M2M", "7M7M", "0M0M", "7M2M", "7M7M", "4m4m", "0M0M", "7M7M", "2M2M", "4m4m", "0M0M", "7M2M", "7M7M" },
    { "9m9m", "5M5M", "0M0M", "7M7M", "9m9m", "5M5M", "2m2m", "4M4M", "9m9m", "5M5M", "0M0M", "7M7M", "9m9m", "5M5M", "2m2m", "4M4M" },
    { "4555", "4545", "5555", "4545", "4545", "7525", "ddad", "b5b5", "4545", "4545", "4545", "4545", "4545", "4545", "4545", "4545" }
};

/* ---- a partitura em andamento ---- */

static int mus_song;
static struct { int tick, step, bar, left; uint32_t clock; } seq;
static struct { float hz; int age; bool on; } tune, comp, bas, echo;           /* melodia, acompanhamento, baixo e eco */
static struct { int root, kind; char hit; int age; } band;                      /* acorde da vez e a ultima batida */
static struct { uint32_t ph, inc, pw; int vol; } vo[4];                          /* as vozes do circuito */
static uint32_t lfsr = 1;
static float filt_l, filt_b, spk_a, spk_b;
static uint32_t boot_at, boot_end;                                               /* o som de ligar e carregar, em amostras */
static uint8_t zx_beat;                                                          /* ZX81: passos da marcha */

static int score_digit(char c) { return c <= '9' ? c - '0' : c - 'a' + 10; }
static float note_hz(int midi) { return 261.63f * semitones(midi - 60); }
static int chord_tone(int i)
{
    static const int8_t t[5][4] = { { 0, 3, 7, 12 }, { 0, 4, 7, 12 }, { 0, 4, 7, 10 }, { 0, 3, 6, 9 }, { 0, 7, 12, 19 } };
    return band.root + t[band.kind][i & 3];
}
static void seq_step(void)
{
    const song_t *s = &SONGS[mus_song];
    const char *c = CHORD[mus_song][seq.bar] + (seq.step * 2 >= s->steps ? 2 : 0);
    const char l = LEAD[mus_song][seq.bar][seq.step], a = s->arp[seq.step], d = s->drum[(seq.bar & 3) == 3][seq.step];
    char b = s->bass[seq.bar & 1][seq.step];
    band.root = score_digit(c[0]);
    band.kind = c[1] == 'm' ? 0 : c[1] == 'M' ? 1 : c[1] == '7' ? 2 : c[1] == 'd' ? 3 : 4;
    if (l && l != '.') { tune.on = l != '-'; tune.age = 0; if (tune.on) tune.hz = note_hz(s->base + score_digit(l)); }
    /* o eco repete a melodia tres passos depois */
    const int e = seq.step >= 3 ? seq.step - 3 : seq.step - 3 + s->steps, eb = seq.step >= 3 ? seq.bar : (seq.bar + s->bars - 1) % s->bars;
    const char o = LEAD[mus_song][eb][e];
    if (o && o != '.') { echo.on = true; echo.age = 0; echo.hz = note_hz(s->base + score_digit(o)); }
    if (a != '.') { comp.on = true; comp.age = 0; comp.hz = note_hz(s->base + chord_tone(a == '*' ? 0 : a - '0')); }
    if (mus_song == M_APPLE) { b = DUET[seq.bar][seq.step]; if (b != '.') { bas.on = true; bas.age = 0; bas.hz = note_hz(s->low + score_digit(b)); } }
    else if (b != '.') {
        int n = s->low + band.root + score_digit(b);
        if (band.root > 6) n -= 12;             /* raizes altas descem uma oitava, para o baixo andar pouco */
        bas.on = b != '-'; bas.age = 0; bas.hz = note_hz(n);
    }
    if (d != '.') { band.hit = d; band.age = 0; }
}

/* ---- os circuitos ---- */

static uint32_t hz_inc(float hz_) { return (uint32_t)(hz_ * (4294967296.0f / RATE)); }
/* A nota mais proxima que o divisor da maquina alcanca */
static float divided(float hz_, float clock, int max) { const int n = clampi((int)(clock / hz_ + 0.5f), 1, max); return clock / (float)n; }
static float vibrato(int age, float amount) { return age > 14 ? 1 + amount * sinf((float)age * 0.75f) : 1; }
/* Onda quadrada em quatro subamostras, para nao chiar: de -4 a 4 */
static int square4(int v)
{
    int s = 0;
    const uint32_t q = vo[v].inc >> 2;
    for (int k = 0; k < 4; k++) { vo[v].ph += q; s += vo[v].ph < vo[v].pw ? 1 : -1; }
    return s;
}
static int white(void) { lfsr = lfsr & 1 ? (lfsr >> 1) ^ 0x12000 : lfsr >> 1; return (int)(lfsr & 1) * 2 - 1; }        /* registrador de 17 bits */
static const int16_t AY_VOL[16] = { 0, 14, 21, 30, 43, 63, 87, 140, 173, 271, 361, 461, 584, 704, 869, 1024 };        /* o conversor dele nao e linear */
static const int16_t SN_VOL[16] = { 0, 41, 51, 65, 81, 102, 129, 162, 204, 257, 323, 407, 513, 645, 813, 1024 };      /* degraus de 2 dB */
static void set_voice(int v, float hz_, int vol, float width) { vo[v].inc = hz_inc(hz_); vo[v].vol = vol; vo[v].pw = (uint32_t)(width * 4294967040.0f); }

/* AMIGA: os instrumentos sao gravacoes de 8 bits, feitas aqui na hora */
#define PCM_N 4096
enum { PCM_KICK = 0, PCM_SNARE, PCM_HAT, PCM_BASS, PCM_MINOR, PCM_MAJOR, PCM_POWER, PCM_LEAD, PCM_COUNT };
static int8_t pcm[PCM_COUNT][PCM_N];
static bool pcm_ready;
static void make_pcm(void)
{
    if (pcm_ready) return;
    pcm_ready = true;
    uint32_t r = 12345;
    float ph = 0, last = 0;
    for (int i = 0; i < PCM_N; i++) {
        const float t = (float)i / PCM_N, fade = 1 - t;
        r = r * 1664525u + 1013904223u;
        const float w = (float)(r >> 16) / 32768.0f - 1;
        ph += 0.055f * fade * fade * fade * fade + 0.0045f;                             /* bumbo: o tom despenca */
        pcm[PCM_KICK][i] = (int8_t)(118 * sinf(ph * 2 * PI_F) * fade * fade);
        pcm[PCM_SNARE][i] = (int8_t)(clampf((w * 0.8f * fade * fade * fade + 0.5f * sinf((float)i * 0.075f) * fade * fade * fade * fade) * 110, -127, 127));
        pcm[PCM_HAT][i] = (int8_t)((w - last) * 46 * fade * fade * fade * fade * fade * fade);
        last = w;
    }
    /* os de altura definida: 128 ciclos por gravacao, e todo som em laco fecha em ciclos inteiros, para emendar sem estalo */
    for (int k = PCM_BASS; k < PCM_COUNT; k++) {
        static const uint8_t turns[4][4] = { { 128, 152, 192, 64 }, { 128, 161, 192, 64 }, { 128, 192, 255, 64 }, { 128, 128, 255, 129 } };     /* menor, maior, guitarra e melodia */
        float lp_ = 0;
        for (int i = -256; i < PCM_N; i++) {            /* o comeco, fora da gravacao, assenta o filtro */
            const float t = (float)i / PCM_N;
            float v = 0, a = 1;
            if (k == PCM_BASS) {
                const float c = (float)i / 32, x = c - floorf(c), bright = t > 0 ? (1 - t) * (1 - t) : 1;
                v = (x < 0.35f ? 1.0f : -0.6f) + 0.4f * sinf(x * 2 * PI_F);
                lp_ += (v - lp_) * (0.09f + 0.75f * bright * bright);       /* o brilho some depressa, como corda batida */
                v = lp_ * 0.75f; a = 1 - t;
            } else {
                for (int j = 0; j < 4; j++) for (int d = -1; d <= 1; d += 2) {
                    const float x = t * (float)(turns[k - PCM_MINOR][j] + (k == PCM_POWER ? 0 : d)) + (float)j * 0.31f + (float)d * 0.07f, y = x - floorf(x);
                    v += k == PCM_LEAD ? (y < 0.28f ? 0.5f : -0.2f) : (y * 2 - 1) * 0.30f;
                }
                if (k == PCM_POWER) v = clampf(v * 2.6f, -0.9f, 0.9f), a = 1 - t;        /* distorcao */
                lp_ += (v - lp_) * (k == PCM_LEAD ? 0.55f : (k == PCM_POWER ? 0.5f : 0.26f));
                v = lp_ * 0.62f;
            }
            if (i >= 0) pcm[k][i] = (int8_t)clampf(v * a * 112, -127, 127);
        }
    }
}
static struct { const int8_t *data; uint32_t at, inc; int vol; bool loop; } paula[4];
static void paula_play(int c, int smp, float hz_, int vol, bool loop)
{
    /* passo em 12 bits de fracao; a altura e um divisor do relogio, como no registrador AUDxPER */
    const float rate = divided(hz_ * 32, 3546895.0f, 65535);
    paula[c].data = pcm[smp]; paula[c].at = 0; paula[c].inc = (uint32_t)(rate / RATE * 4096); paula[c].vol = vol; paula[c].loop = loop;
}

/* Um quadro (1/50 s): a partitura anda e os registradores mudam */
static void chip_tick(void)
{
    const song_t *s = &SONGS[mus_song];
    if (seq.tick == 0) seq_step();
    const float lead_hz = tune.hz * vibrato(tune.age, 0.007f);
    const int spin = (int)(seq.clock % 3);
    switch (mus_song) {
    case M_APPLE:                       /* um alto-falante ligado a um bit: o programa reveza duas vozes, sem volume */
        set_voice(0, divided(tune.hz, 46500, 4000), tune.on && tune.age ? 1 : 0, 0.5f);
        set_voice(1, divided(bas.hz, 46500, 4000), bas.on && bas.age ? 1 : 0, 0.25f);
        break;
    case M_ATARI: {                     /* POKEY: quatro vozes com divisor de 8 bits, que desafina nas notas altas */
        set_voice(0, divided(lead_hz, 31960, 256), tune.on ? clampi(13 - tune.age / 5, 6, 13) : 0, 0.5f);
        set_voice(1, divided(comp.hz, 31960, 256), comp.on ? clampi(7 - comp.age / 2, 0, 7) : 0, 0.5f);
        set_voice(2, divided(bas.hz, 7850, 256), bas.on ? clampi(14 - bas.age, 5, 14) : 0, 0.5f);
        vo[3].vol = band.hit == 'k' ? clampi(14 - band.age * 4, 0, 15) : band.hit == 's' ? clampi(13 - band.age * 2, 0, 15) : band.hit == 'h' ? clampi(6 - band.age * 4, 0, 15) : 0;
        vo[3].pw = band.hit == 'k' ? 12 : band.hit == 's' ? 2 : 0;
        break;
    }
    case M_PCXT: {                      /* um bipe so: melodia, acorde e baixo se revezam a cada quadro */
        float hz_ = spin == 0 ? tune.hz : spin == 1 ? note_hz(s->base + chord_tone((int)(seq.clock / 3))) : bas.hz;
        if (spin == 0 && !tune.on) hz_ = bas.hz;
        if (tune.age < 2) hz_ = tune.hz;        /* a nota nova entra inteira */
        set_voice(0, divided(hz_, 1193182, 65535), 1, 0.5f);
        vo[3].vol = band.hit == 's' && band.age < 1 ? 1 : 0;
        if (band.hit == 'k' && band.age < 1) set_voice(0, 90, 1, 0.5f);
        break;
    }
    case M_SPECTRUM: {                  /* bipe de 1 bit: tres vozes de pulsos finos; o volume e a largura do pulso */
        set_voice(0, lead_hz, tune.on, clampf(0.15f - (float)tune.age * 0.005f, 0.055f, 0.15f));
        set_voice(1, comp.hz * 2, comp.on, clampf(0.05f - (float)comp.age * 0.008f, 0.012f, 0.05f));
        set_voice(2, bas.hz * 2, bas.on, clampf(0.17f - (float)bas.age * 0.012f, 0.05f, 0.17f));
        vo[3].vol = band.hit == 's' ? band.age < 3 : (band.hit == 'k' ? band.age < 1 : band.hit == 'h' && band.age < 1);
        vo[3].pw = band.hit == 'k' ? 14 : band.hit == 's' ? 3 : 1;
        break;
    }
    case M_MSX: {                       /* PSG AY-3-8910: tres quadradas e um chiado; volume em 16 degraus */
        static const uint8_t env[12] = { 15, 14, 14, 13, 13, 12, 12, 12, 11, 11, 11, 11 };
        set_voice(0, divided(lead_hz, 111861, 4095), tune.on ? env[clampi(tune.age, 0, 11)] : 0, 0.5f);
        const bool ring_ = echo.age < 7 && comp.age > 3;                                 /* eco e acorde dividem a segunda voz */
        set_voice(1, divided(ring_ ? echo.hz : comp.hz, 111861, 4095), ring_ ? 9 : clampi(11 - comp.age, 5, 11), 0.5f);
        set_voice(2, divided(bas.hz, 111861, 4095), bas.on ? clampi(14 - bas.age / 2, 9, 14) : 0, 0.5f);
        vo[3].vol = band.hit == 'k' ? 0 : band.hit == 's' ? clampi(13 - band.age * 2, 0, 15) : clampi(9 - band.age * 4, 0, 15);
        vo[3].pw = band.hit == 's' ? 3 : 1;
        if (band.hit == 'k' && band.age < 4) set_voice(2, 210 - 40 * (float)band.age, 15 - band.age, 0.5f);     /* o bumbo rouba a voz do baixo */
        break;
    }
    case M_AMSTRAD: {                   /* AY a 1 MHz: o baixo sai do gerador de envoltoria, repetindo depressa */
        const float slide = tune.age < 3 ? 1 - 0.028f * (float)(3 - tune.age) : 1;
        set_voice(0, divided(lead_hz * slide * (tune.age > 14 ? 1 + 0.010f * sinf((float)tune.age * 0.62f) : 1), 62500, 4095), tune.on ? clampi(14 - tune.age / 8, 10, 14) : 0, 0.5f);
        set_voice(1, divided(note_hz(s->base + chord_tone(spin)), 62500, 4095), clampi(11 - comp.age / 3, 0, 11), 0.5f);
        set_voice(2, divided(bas.hz, 3906, 65535), bas.on && bas.age < 26 ? 15 : 0, 0.5f);
        vo[3].vol = band.hit == 'k' ? clampi(14 - band.age * 3, 0, 15) : band.hit == 's' ? clampi(12 - band.age * 3, 0, 15) : 0;
        vo[3].pw = band.hit == 'k' ? 9 : 2;
        break;
    }
    case M_C64: {                       /* SID: pulso de largura variavel, acorde rodando e baixo por dentro do filtro */
        const int a = tune.age;
        set_voice(0, lead_hz * vibrato(a, 0.004f), tune.on ? (a < 2 ? 110 + a * 70 : clampi(250 - a * 4, 150, 250)) : 0, 0.42f + 0.30f * sinf((float)seq.clock * 0.045f));
        set_voice(1, note_hz(s->base + chord_tone(spin + (int)(seq.clock / 3 % 2))), clampi(150 - comp.age * 5, 36, 150), 0.22f + 0.10f * sinf((float)seq.clock * 0.07f));
        set_voice(2, bas.hz, bas.on ? clampi(255 - bas.age * 9, 110, 255) : 0, 0.5f);
        vo[3].vol = band.hit == 's' ? clampi(230 - band.age * 28, 0, 255) : band.hit == 'h' ? clampi(80 - band.age * 40, 0, 255) : 0;
        if (band.hit == 'k' && band.age < 4) { set_voice(2, 180 - 38 * (float)band.age, 255, 0.5f); }
        break;
    }
    case M_BBC: {                       /* SN76489: tres quadradas; o chiado periodico faz o baixo que elas nao alcancam */
        const float wob = 1 + 0.012f * sinf((float)seq.clock * 0.9f);                   /* ENVELOPE de altura */
        set_voice(0, divided(tune.hz * (tune.age > 6 ? wob : 1), 125000, 1023), tune.on ? clampi(15 - tune.age / 3, 9, 15) : 0, 0.5f);
        set_voice(1, divided(comp.hz, 125000, 1023), comp.on ? clampi(10 - comp.age, 0, 10) : 0, 0.5f);
        set_voice(2, divided(echo.hz * 0.5f, 125000, 1023), echo.on ? clampi(9 - echo.age / 2, 0, 9) : 0, 0.5f);
        vo[3].inc = hz_inc(divided(bas.hz, 125000.0f / 15, 1023));
        vo[3].vol = bas.on ? clampi(15 - bas.age / 3, 8, 15) : 0;
        vo[3].pw = band.hit == 's' && band.age < 4 ? 1 : (band.hit == 'h' && band.age < 1 ? 1 : 0);        /* a caixa interrompe o baixo: e a mesma voz */
        break;
    }
    case M_AMIGA: case SONG_BOSS: {     /* Paula: quatro canais tocando gravacoes de 8 bits */
        const bool fight = mus_song == SONG_BOSS;
        if (band.age == 0 && band.hit) paula_play(0, band.hit == 'k' ? PCM_KICK : band.hit == 's' ? PCM_SNARE : PCM_HAT, band.hit == 'k' ? 330 : 420, band.hit == 'h' ? 34 : 64, false);
        if (bas.age == 0 && bas.on) paula_play(1, PCM_BASS, bas.hz, 60, false);
        if (comp.age == 0 && comp.on) paula_play(2, fight ? PCM_POWER : band.kind == 0 ? PCM_MINOR : PCM_MAJOR, comp.hz * (fight ? 0.5f : 1), fight ? 56 : 44, !fight);
        if (tune.age == 0 && tune.on) paula_play(3, PCM_LEAD, tune.hz, 46, true);
        if (tune.age == 6 && !fight) paula[3].vol = 40;
        if (tune.on) paula[3].inc = (uint32_t)(divided(lead_hz * 32, 3546895.0f, 65535) / RATE * 4096);
        break;
    }
    default: break;
    }
    tune.age++; comp.age++; bas.age++; echo.age++; band.age++;
    seq.clock++;
    if (++seq.tick >= s->speed) {
        seq.tick = 0;
        if (++seq.step >= s->steps) { seq.step = 0; seq.bar = (seq.bar + 1) % s->bars; }
    }
}
/* n amostras (dentro de um quadro) do circuito da vez */
static void chip_render(int16_t *out, int n)
{
    static int hold, noise;
    const bool tiny = mus_song <= M_SPECTRUM && mus_song != M_ATARI;
    const int gain = SONG_VOL[mus_song];
    static const uint8_t poly4[15] = { 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1, 1, 0, 1, 0 };      /* o contador de 4 bits do POKEY */
    for (int i = 0; i < n; i++) {
        int32_t o = 0;
        switch (mus_song) {
        case M_ZX81: {                          /* nao ha chip: sobra o zumbido da imagem na TV, que o programa faz pulsar */
            static uint8_t beat;
            static int len;
            static const uint8_t tone[4] = { 98, 87, 78, 87 };
            if (beat != zx_beat) { beat = zx_beat; len = RATE / 9; }
            set_voice(0, 50, 1, 0.06f);
            set_voice(1, (float)tone[beat & 3], 1, 0.30f);
            o = square4(0) * 130;
            const int p = square4(1);
            if (len > 0) { len--; o += p * 1300; }
            break;
        }
        case M_APPLE: {
            const int a = square4(0), b = square4(1);
            o = (vo[0].vol ? a : 0) * 1250 + (vo[1].vol ? b : 0) * 1250;
            break;
        }
        case M_ATARI: {
            for (int v = 0; v < 2; v++) o += square4(v) * vo[v].vol * 88;
            vo[2].ph += vo[2].inc;
            o += (poly4[(uint32_t)(((uint64_t)vo[2].ph * 15) >> 32)] * 2 - 1) * vo[2].vol * 330;       /* baixo aspero: a distorcao C */
            if (--hold <= 0) { hold = (int)vo[3].pw; noise = white(); }
            o += noise * vo[3].vol * 300;
            break;
        }
        case M_PCXT:
            o = vo[3].vol ? white() * 5200 : square4(0) * 1350;
            break;
        case M_SPECTRUM: {                      /* 1 bit de verdade: qualquer voz acesa acende o alto-falante */
            if (vo[3].vol) { if (--hold <= 0) { hold = (int)vo[3].pw; noise = white(); } o = noise * 7000; for (int v = 0; v < 3; v++) square4(v); break; }
            int on = 0;
            for (int k = 0; k < 4; k++) {
                bool any = false;
                for (int v = 0; v < 3; v++) { vo[v].ph += vo[v].inc >> 2; any |= vo[v].vol && vo[v].ph < vo[v].pw; }
                on += any;
            }
            o = on * 5200 - 3600;
            break;
        }
        case M_MSX: case M_AMSTRAD: {
            for (int v = 0; v < 2 + (mus_song == M_MSX); v++) o += square4(v) * AY_VOL[vo[v].vol] * 27 / 16;
            if (mus_song == M_AMSTRAD) {        /* dente de serra em 16 degraus de volume */
                vo[2].ph += vo[2].inc;
                if (vo[2].vol) o += (AY_VOL[15 - (vo[2].ph >> 28)] - 300) * 15;
            }
            if (--hold <= 0) { hold = (int)vo[3].pw; noise = white(); }
            o += noise * AY_VOL[vo[3].vol] * 5;
            break;
        }
        case M_C64: {
            o = square4(0) * vo[0].vol * 6 + square4(1) * vo[1].vol * 7;
            vo[2].ph += vo[2].inc;
            const float saw = ((float)(vo[2].ph >> 16) / 32768.0f - 1) * (float)vo[2].vol * 34;
            const float cut = 0.10f + 0.085f * (1 + sinf((float)seq.clock * 0.021f)) + 0.12f * (float)(bas.age < 6 ? 6 - bas.age : 0) / 6;
            filt_l += cut * filt_b;             /* passa-baixas com ressonancia */
            filt_b += cut * (saw - filt_l - 0.42f * filt_b);
            o += (int32_t)filt_l;
            if (--hold <= 0) { hold = band.hit == 's' ? 2 : 1; noise = white(); }
            o += noise * vo[3].vol * 26;
            break;
        }
        case M_BBC: {
            for (int v = 0; v < 3; v++) o += square4(v) * SN_VOL[vo[v].vol] * (v ? 13 : 19) / 16;
            if (vo[3].pw) { o += white() * SN_VOL[13] * 5; break; }
            vo[3].ph += vo[3].inc;
            o += (vo[3].ph < 0x11111111u ? 14 : -1) * SN_VOL[vo[3].vol] * 9 / 14;           /* um pulso a cada quinze */
            break;
        }
        case M_AMIGA: case SONG_BOSS:
            for (int c = 0; c < 4; c++) {
                if (!paula[c].data) continue;
                uint32_t k = paula[c].at >> 12;
                if (k >= PCM_N) {
                    if (!paula[c].loop) { paula[c].data = NULL; continue; }
                    paula[c].at -= PCM_N << 12; k = paula[c].at >> 12;      /* laco */
                }
                o += paula[c].data[k] * paula[c].vol * (c == 0 ? 17 : c == 1 ? 15 : 12) / 10;
                paula[c].at += paula[c].inc;
            }
            break;
        default: break;
        }
        /* a saida de cada um: nos bipes, um alto-falante pequeno, sem graves fundos e com o agudo macio */
        spk_a += ((float)o - spk_a) * (tiny ? 0.045f : 0.010f);
        spk_b += ((float)o - spk_a - spk_b) * (tiny ? 0.62f : 1);
        out[i] = (int16_t)clampi((int)spk_b * gain / 64, -32000, 32000);
    }
}

/* ---- ligar e carregar: dois segundos com o barulho de cada maquina ---- */

static void boot_render(int16_t *out, int n)
{
    static uint32_t ph;
    static int left, half, bitn;
    for (int i = 0; i < n; i++, boot_at++) {
        const float t = (float)boot_at / RATE;
        int o = 0;
        float hz_ = 0;
        if (boot_at == 0) { ph = 0; left = 0; half = 1; bitn = 0; }
        switch (mus_song) {
        case M_APPLE:                           /* bipe de ligar e o braco do disquete batendo */
            if (t < 0.12f) hz_ = 1000;
            else if (t > 0.35f && fmodf(t, 0.055f) < 0.012f && t < 1.9f) o = white() * 2600;
            break;
        case M_ATARI:                           /* um "pup" para cada setor lido */
            if (t > 0.3f && t < 2.0f && fmodf(t, 0.13f) < 0.055f) hz_ = fmodf(t, 0.52f) < 0.13f ? 1050 : 520;
            break;
        case M_PCXT:                            /* o bipe do teste de memoria e a busca da trilha */
            if (t < 0.18f) hz_ = 896;
            else if (t > 0.7f && t < 1.9f && fmodf(t, 0.34f) < 0.20f) hz_ = 62 + 26 * (float)((int)(t * 45) & 1);
            break;
        case M_SPECTRUM: case M_MSX: case M_AMSTRAD: case M_C64: {      /* fita: tom de guia e depois os bits */
            static const uint16_t tape[4][3] = { { 807, 1022, 2044 }, { 2400, 1200, 2400 }, { 1000, 1000, 2000 }, { 1600, 2300, 3600 } };
            const uint16_t *f = tape[mus_song == M_SPECTRUM ? 0 : mus_song == M_MSX ? 1 : mus_song == M_AMSTRAD ? 2 : 3];
            if (t < 0.12f || t > 2.02f) break;
            if (--left <= 0) {                  /* cada bit sao duas meias ondas iguais */
                half = -half;
                if (half > 0 || t < 0.9f) bitn = t < 0.9f ? 0 : (white() > 0 ? 2 : 1);
                left = RATE / (2 * f[bitn]);
            }
            o = half * 1500;
            break;
        }
        case M_BBC:                             /* o "bu-bip" de quando ela liga */
            if (t < 0.55f) hz_ = 160; else if (t > 0.60f && t < 0.88f) hz_ = 880;
            break;
        case M_AMIGA:                           /* o leitor de disquete procurando disco */
            if (fmodf(t, 0.45f) < 0.010f || (fmodf(t, 0.45f) > 0.035f && fmodf(t, 0.45f) < 0.042f)) o = white() * 3000;
            o += white() * 120;
            break;
        default: break;
        }
        if (hz_ > 0) { ph += hz_inc(hz_); o = ph < 0x80000000u ? 2000 : -2000; }
        out[i] = (int16_t)o;
    }
}

static void music_render(int16_t *out, int n)
{
    if (mus_song == 0) { menu_render(out, n); return; }
    while (n > 0) {
        if (boot_at < boot_end) {
            const int k = clampi((int)(boot_end - boot_at), 1, n);
            boot_render(out, k);
            out += k; n -= k;
            continue;
        }
        if (seq.left <= 0) { chip_tick(); seq.left = TICK; }
        const int k = n < seq.left ? n : seq.left;
        chip_render(out, k);
        seq.left -= k; out += k; n -= k;
    }
}
/* song: 0 menu, 1 a 10 a fase (com o som de ligar, se boot), SONG_BOSS o chefe */
static void music_start(int song, bool boot)
{
    if (music_on && song == mus_song && !boot) return;
    mus_song = song; mus_step = 0; mus_left = 0; mus_off = 256;
    memset(mv, 0, sizeof mv); memset(vo, 0, sizeof vo); memset(&seq, 0, sizeof seq); memset(paula, 0, sizeof paula);
    memset(&tune, 0, sizeof tune); memset(&comp, 0, sizeof comp); memset(&bas, 0, sizeof bas); memset(&echo, 0, sizeof echo); memset(&band, 0, sizeof band);
    tune.hz = comp.hz = bas.hz = echo.hz = 220;
    filt_l = filt_b = spk_a = spk_b = 0;
    boot_at = 0; boot_end = boot ? (uint32_t)(BOOT_T * RATE) : 0;
    if (song == M_AMIGA || song == SONG_BOSS) make_pcm();
    if (mus_ready) lap_mixer_clear(LAP_MIX_MUSIC);
    music_on = true;
}
static void boot_skip(void) { boot_at = boot_end; if (mus_ready && music_on) lap_mixer_clear(LAP_MIX_MUSIC); }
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
    if (!mus_ready) mus_ready = lap_mixer_config(LAP_MIX_MUSIC, 62, 40) == 0;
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
/* Os micros (tudo desenhado com formas, sem figuras prontas)         */
/*                                                                    */
/* Cada desenho e pintado uma vez, com as cores da fase, e guardado   */
/* com a transparencia; durante o jogo so se copia.                   */
/* ------------------------------------------------------------------ */

#define SPW 26
#define SPH 23
typedef struct { uint16_t px[SPW * SPH]; uint8_t al[SPW * SPH]; } sprite_t;
#define MAX_SPRITES 20
static sprite_t spr[MAX_SPRITES];

#define INK 0x070A12            /* contorno de tudo */

/* Caixa plastica: contorno escuro, degrade e quinas claras, como os tijolos do FISHNOID */
static void cabinet(int x, int y, int w, int h, float rad, uint32_t c)
{
    rrect(x - 1, y - 1, w + 2, h + 2, rad + 1, INK, INK, 1);
    rrect(x, y, w, h, rad, lerp24(c, 0xFFFFFF, 0.24f), lerp24(c, 0x10131F, 0.34f), 1);
    const int k = (int)(rad * 0.6f + 0.5f);
    rect(x + 1 + k, y, w - 2 - 2 * k, 1, lerp24(c, 0xFFFFFF, 0.70f), 1);
    rect(x, y + 1 + k, 1, h - 2 - 2 * k, lerp24(c, 0xFFFFFF, 0.40f), 1);
    rect(x + 1 + k, y + h - 1, w - 2 - 2 * k, 1, lerp24(c, 0x080A14, 0.58f), 1);
    rect(x + w - 1, y + 1 + k, 1, h - 2 - 2 * k, lerp24(c, 0x080A14, 0.42f), 1);
}
/* Tubo de imagem: vidro escuro com linhas e um reflexo no canto */
static void tube(int x, int y, int w, int h, uint32_t c)
{
    rrect(x - 1, y - 1, w + 2, h + 2, 2.6f, INK, 0x2A2F3C, 0.9f);
    rrect(x, y, w, h, 2.0f, lerp24(c, 0x050810, 0.62f), lerp24(c, 0x050810, 0.86f), 1);
    for (int j = 1; j < h; j += 2) rect(x, y + j, w, 1, 0x000000, 0.16f);
    stroke((float)x + 2, (float)y + 2.2f, (float)x + (float)w * 0.24f, (float)y + 1.4f, 0.5f, 0xFFFFFF, 0.30f);
}
/* Olho quadrado; a pupila e desenhada durante o jogo, para seguir a nave */
static void eye(float x, float y, uint32_t c)
{
    rrect((int)x - 2, (int)y - 2, 4, 4, 1.0f, lerp24(c, 0xFFFFFF, 0.55f), c, 1);
}
/* Sobrancelhas zangadas: dir = 1 no olho esquerdo, -1 no direito */
static void brow(float x, float y, int dir, uint32_t c)
{
    stroke(x - 2.4f * (float)dir, y - 3.6f, x + 1.9f * (float)dir, y - 2.0f, 0.75f, c, 1);
}
static void led(float x, float y, uint32_t c) { disc(x, y, 1.1f, INK, 0.8f); disc(x, y, 0.8f, c, 1); }

/* Perninhas: dois passos de marcha */
static void feet(int xl, int xr, int y, int pose, uint32_t c)
{
    const int o = pose ? 1 : -1;
    for (int k = 0; k < 2; k++) {
        const float x = (float)(k ? xr : xl) + 0.5f, s = k ? 1.0f : -1.0f;
        const float up = (k ? o > 0 : o < 0) ? 1.0f : 0.0f;         /* um pe no ar por vez */
        stroke(x, (float)y, x + s * 1.2f, (float)y + 2.4f - up, 1.25f, INK, 1);
        stroke(x + s * 1.2f, (float)y + 2.4f - up, x + s * 3.0f, (float)y + 2.4f - up, 1.25f, INK, 1);
        stroke(x, (float)y, x + s * 1.2f, (float)y + 2.2f - up, 0.55f, c, 1);
        stroke(x + s * 1.2f, (float)y + 2.2f - up, x + s * 2.8f, (float)y + 2.2f - up, 0.55f, c, 1);
    }
}
static void crack(int x, int y)
{
    static const int8_t p[] = { 0,0, 2,2, 1,4, 4,6, 3,8 };
    for (int i = 0; i < 4; i++)
        stroke((float)(x + p[2 * i]), (float)(y + p[2 * i + 1]), (float)(x + p[2 * i + 2]), (float)(y + p[2 * i + 3]), 0.45f, INK, 0.9f);
}

/* Centro dos olhos de cada desenho, dentro da figurinha de SPW x SPH */
static const int8_t eye_at[MC_COUNT][4] = {     /* xe, ye, xd, yd */
    { 8, 12, 14, 12 }, { 10, 8, 16, 8 }, { 8, 6, 18, 6 }, { 8, 10, 15, 10 }, { 8, 11, 18, 11 },
    { 10, 11, 16, 11 }, { 9, 8, 17, 8 }, { 9, 15, 17, 15 }, { 9, 8, 17, 8 }, { 10, 11, 16, 11 }
};

/* Pinta um micro com o canto da figurinha em (x, y) */
static void paint_micro(int kind, const stage_t *s, int pose, bool hurt, int x, int y)
{
    uint32_t body = s->body, acc = s->accent;
    if (hurt) { body = lerp24(body, 0x1A1420, 0.30f); acc = lerp24(acc, 0x1A1420, 0.25f); }
    const uint32_t dark = lerp24(body, 0x080A14, 0.55f), limb = lerp24(body, 0x202638, 0.35f), white = 0xF6FBFF;
    const uint32_t lamp = lerp24(s->bullet, 0xFFFFFF, 0.15f);       /* desenho aceso na tela */
    const float fx = (float)x, fy = (float)y;
    const float xe = fx + (float)eye_at[kind][0], ye = fy + (float)eye_at[kind][1], xd = fx + (float)eye_at[kind][2];

    switch (kind) {
    case MC_TV:             /* televisor de antena */
        feet(x + 6, x + 19, y + 19, pose, limb);
        for (int k = -1; k <= 1; k += 2) {
            stroke(fx + 13, fy + 5, fx + 13 + (float)k * 5.5f, fy + 1.4f, 1.1f, INK, 0.9f);
            stroke(fx + 13, fy + 5, fx + 13 + (float)k * 5.5f, fy + 1.4f, 0.45f, 0xCBD5DF, 1);
            disc(fx + 13 + (float)k * 5.5f, fy + 1.4f, 1.2f, acc, 1);
        }
        cabinet(x + 2, y + 6, 22, 13, 2.4f, body);
        tube(x + 4, y + 8, 14, 9, acc);
        led(fx + 21, fy + 9.5f, acc);
        led(fx + 21, fy + 12.5f, dark);
        rect(x + 20, y + 15, 3, 1, dark, 1); rect(x + 20, y + 17, 3, 1, dark, 1);
        eye(xe, ye, lamp); eye(xd, ye, lamp);
        brow(xe, ye, 1, INK); brow(xd, ye, -1, INK);
        for (int k = 0; k < 6; k++) pset(x + 8 + k, y + 15 + (k & 1), lamp, 1);
        break;
    case MC_MONITOR:        /* monitor no pedestal */
        feet(x + 8, x + 17, y + 19, pose, limb);
        rect(x + 10, y + 15, 6, 2, INK, 1);
        cabinet(x + 6, y + 17, 14, 2, 1, lerp24(body, 0x202638, 0.2f));
        cabinet(x + 2, y + 2, 22, 13, 1.8f, body);
        tube(x + 4, y + 4, 18, 8, acc);
        led(fx + 21, fy + 13.5f, acc);
        rect(x + 5, y + 13, 5, 1, dark, 0.9f);
        eye(xe, ye, lamp); eye(xd, ye, lamp);
        brow(xe, ye, 1, INK); brow(xd, ye, -1, INK);
        for (int k = 0; k < 4; k++) pset(x + 11 + k, y + 11 - (k == 1 || k == 2), lamp, 1);
        break;
    case MC_TECLADO: {      /* teclado com olhos de caranguejo */
        const float t[] = { fx + 4, fy + 9, fx + 22, fy + 9, fx + 25, fy + 18.5f, fx + 1, fy + 18.5f };
        const float b[] = { fx + 4.8f, fy + 10, fx + 21.2f, fy + 10, fx + 23.8f, fy + 17.6f, fx + 2.2f, fy + 17.6f };
        feet(x + 5, x + 20, y + 19, pose, limb);
        for (int k = 0; k < 2; k++) {
            const float ex = k ? xd : xe;
            rect((int)ex - 1, y + 7, 3, 3, INK, 1); rect((int)ex, y + 7, 1, 3, body, 1);
            disc(ex, ye, 3.7f, INK, 1); disc(ex, ye, 2.9f, lerp24(body, 0xFFFFFF, 0.2f), 1);
        }
        poly(t, 4, INK, INK, 1);
        poly(b, 4, lerp24(body, 0xFFFFFF, 0.30f), lerp24(body, 0x10131F, 0.32f), 1);
        rect(x + 5, y + 10, 16, 1, lerp24(body, 0xFFFFFF, 0.7f), 1);
        for (int r = 0; r < 2; r++)
            for (int k = 0; k < 7 + r; k++) {
                const int kx = x + 6 - r + k * 2 + (r ? 0 : 0);
                rect(kx, y + 12 + r * 2, 1, 1, lerp24(body, 0x080A14, 0.72f), 1);
            }
        rect(x + 3, y + 12, 2, 1, acc, 1);
        rect(x + 7, y + 16, 12, 1, lerp24(body, 0x080A14, 0.66f), 1);
        eye(xe, ye, white); eye(xd, ye, white);
        brow(xe, ye, 1, INK); brow(xd, ye, -1, INK);
        break;
    }
    case MC_GABINETE:       /* gabinete de mesa: os olhos moram nas gavetas de disco */
        feet(x + 6, x + 19, y + 19, pose, limb);
        cabinet(x + 1, y + 5, 24, 13, 1.4f, body);
        rrect(x + 4, y + 7, 15, 6, 1.4f, INK, 0x1C2030, 1);
        eye(xe, ye, lamp); eye(xd, ye, lamp);
        brow(xe, ye, 1, dark); brow(xd, ye, -1, dark);
        rect(x + 4, y + 15, 15, 1, INK, 1);
        rrect(x + 9, y + 15, 6, 4, 1, acc, lerp24(acc, 0, 0.35f), 1);       /* o disquete e a lingua */
        led(fx + 22, fy + 8.5f, acc);
        for (int k = 0; k < 3; k++) rect(x + 21, y + 11 + k * 2, 3, 1, dark, 1);
        break;
    case MC_FITA:           /* fita cassete: os carreteis sao os olhos */
        feet(x + 6, x + 19, y + 19, pose, limb);
        cabinet(x + 1, y + 4, 24, 14, 1.8f, body);
        rrect(x + 3, y + 6, 20, 3, 0.8f, lerp24(acc, 0xFFFFFF, 0.25f), acc, 1);
        rrect(x + 4, y + 8, 18, 7, 3.0f, INK, 0x20242F, 1);
        disc(xe, fy + 11.5f, 3.3f, lerp24(acc, 0x0A0C14, 0.45f), 1); disc(xd, fy + 11.5f, 3.3f, lerp24(acc, 0x0A0C14, 0.45f), 1);
        rect(x + 11, y + 10, 4, 3, 0x5A4030, 1);
        eye(xe, ye, white); eye(xd, ye, white);
        brow(xe, ye, 1, INK); brow(xd, ye, -1, INK);
        rrect(x + 7, y + 16, 12, 2, 0.8f, dark, INK, 1);
        break;
    case MC_DISQUETE:       /* disquete */
        feet(x + 8, x + 17, y + 19, pose, limb);
        cabinet(x + 4, y + 2, 18, 17, 1.2f, lerp24(body, acc, 0.55f));
        rrect(x + 8, y + 2, 10, 5, 0.8f, 0xE6EDF4, 0x8E9BAA, 1);
        rect(x + 14, y + 3, 2, 3, INK, 0.9f);
        rrect(x + 6, y + 8, 14, 9, 0.8f, 0xFBFDFF, 0xC9D3DE, 1);
        rect(x + 6, y + 15, 14, 1, acc, 0.9f);
        rect(x + 11, y + 13, 5, 1, INK, 1); pset(x + 10, y + 14, INK, 1); pset(x + 16, y + 14, INK, 1);
        disc(xe, ye, 2.6f, lerp24(acc, 0x202638, 0.45f), 1); disc(xd, ye, 2.6f, lerp24(acc, 0x202638, 0.45f), 1);
        eye(xe, ye, white); eye(xd, ye, white);
        brow(xe, ye, 1, INK); brow(xd, ye, -1, INK);
        break;
    case MC_DISCO5:         /* disquete de cinco e um quarto: o furo do meio e a boca */
        feet(x + 8, x + 17, y + 19, pose, limb);
        cabinet(x + 4, y + 2, 18, 17, 0.8f, lerp24(body, 0x141828, 0.62f));
        rrect(x + 5, y + 3, 11, 3, 0.4f, 0xFBFDFF, 0xDDE4EC, 1);
        rect(x + 5, y + 4, 11, 1, acc, 1);
        rect(x + 21, y + 5, 1, 3, INK, 1);
        disc(fx + 13, fy + 14.2f, 3.5f, lerp24(body, 0xFFFFFF, 0.35f), 1);
        disc(fx + 13, fy + 14.2f, 2.4f, INK, 1);
        rect(x + 11, y + 13, 1, 1, 0xF6FBFF, 1); rect(x + 14, y + 13, 1, 1, 0xF6FBFF, 1);
        eye(xe, ye, white); eye(xd, ye, white);
        brow(xe, ye, 1, INK); brow(xd, ye, -1, INK);
        break;
    case MC_JOYSTICK: {     /* controle: a alavanca balanca a cada passo */
        const float tip = fx + 13 + (pose ? 2.6f : -2.6f);
        feet(x + 6, x + 19, y + 19, pose, limb);
        stroke(fx + 13, fy + 11, tip, fy + 4.4f, 1.9f, INK, 1);
        stroke(fx + 13, fy + 11, tip, fy + 4.4f, 0.9f, 0xAEBBC8, 1);
        disc(tip, fy + 3.8f, 3.7f, INK, 1);
        disc(tip, fy + 3.8f, 2.9f, acc, 1);
        disc(tip - 0.9f, fy + 2.8f, 1.0f, 0xFFFFFF, 0.85f);
        rrect(x + 8, y + 9, 10, 3, 1.4f, INK, 0x2A3040, 1);
        cabinet(x + 3, y + 11, 20, 8, 2.2f, body);
        eye(xe, ye, white); eye(xd, ye, white);
        brow(xe, ye, 1, INK); brow(xd, ye, -1, INK);
        rect(x + 12, y + 17, 3, 1, INK, 0.9f);
        break;
    }
    case MC_CARTUCHO:       /* cartucho: os contatos dourados sao os dentes */
        feet(x + 7, x + 18, y + 19, pose, limb);
        rrect(x + 6, y + 15, 14, 5, 0.8f, INK, INK, 1);
        for (int k = 0; k < 6; k++) rect(x + 7 + k * 2, y + 17, 1, 2, 0xFFD75A, 1);
        cabinet(x + 3, y + 2, 20, 15, 1.6f, body);
        for (int k = 0; k < 3; k++) { rect(x + 4, y + 9 + k * 2, 2, 1, dark, 0.9f); rect(x + 20, y + 9 + k * 2, 2, 1, dark, 0.9f); }
        rrect(x + 6, y + 4, 14, 9, 1.0f, lerp24(acc, 0xFFFFFF, 0.20f), lerp24(acc, 0, 0.25f), 1);
        eye(xe, ye, white); eye(xd, ye, white);
        brow(xe, ye, 1, INK); brow(xd, ye, -1, INK);
        rect(x + 11, y + 12, 4, 1, INK, 0.8f);
        break;
    default: {              /* mouse: o fio e o rabo */
        const float sway = pose ? 1.6f : -1.6f;
        feet(x + 8, x + 17, y + 19, pose, limb);
        stroke(fx + 13, fy + 5, fx + 13 + sway, fy + 2.4f, 1.2f, INK, 1); stroke(fx + 13 + sway, fy + 2.4f, fx + 13 - sway, fy + 0.8f, 1.2f, INK, 1);
        stroke(fx + 13, fy + 5, fx + 13 + sway, fy + 2.4f, 0.5f, 0xAEBBC8, 1); stroke(fx + 13 + sway, fy + 2.4f, fx + 13 - sway, fy + 0.8f, 0.5f, 0xAEBBC8, 1);
        cabinet(x + 4, y + 4, 18, 15, 6.0f, body);
        rect(x + 5, y + 8, 16, 1, dark, 0.35f);
        rrect(x + 5, y + 5, 7, 4, 2.6f, lerp24(acc, 0xFFFFFF, 0.2f), acc, 1);
        rrect(x + 14, y + 5, 7, 4, 2.6f, lerp24(acc, 0xFFFFFF, 0.2f), acc, 1);
        eye(xe, ye + 1, white); eye(xd, ye + 1, white);
        brow(xe, ye + 1, 1, INK); brow(xd, ye + 1, -1, INK);
        rect(x + 11, y + 16, 4, 1, INK, 0.8f);
        break;
    }
    }
    if (hurt) { crack(x + 15, y + 7); crack(x + 6, y + 11); }
}

/* Guarda em px/al o que esta pintado em cv: pintar sobre preto e depois sobre branco
   revela quanto cada ponto deixa ver do fundo. */
static void unmix(const uint16_t *on_black, uint16_t *px, uint8_t *al, int w, int h)
{
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            const int d = on_black[y * w + x], l = cv[y * W + x];
            const int a = 32 - (((l >> 5 & 63) - (d >> 5 & 63)) * 32 + 31) / 63;
            const int k = clampi(a, 0, 32);
            al[y * w + x] = (uint8_t)k;
            px[y * w + x] = k ? (uint16_t)(clampi((d >> 11) * 32 / k, 0, 31) << 11 | clampi((d >> 5 & 63) * 32 / k, 0, 63) << 5 | clampi((d & 31) * 32 / k, 0, 31)) : 0;
        }
}
static void bake(sprite_t *o, int kind, const stage_t *s, int pose, bool hurt)
{
    static uint16_t dark[SPW * SPH];
    uint16_t *was = cv;
    cv = fb;
    clip(0, 0, SPW, SPH);
    fill(0, 0, SPW, SPH, 0x0000, 1);
    paint_micro(kind, s, pose, hurt, 0, 0);
    for (int y = 0; y < SPH; y++) memcpy(dark + y * SPW, cv + y * W, SPW * sizeof(*dark));
    fill(0, 0, SPW, SPH, 0xFFFF, 1);
    paint_micro(kind, s, pose, hurt, 0, 0);
    unmix(dark, o->px, o->al, SPW, SPH);
    clip_all();
    cv = was;
}
/* Copia uma figura; tint/ta clareia (golpe), glitch entorta as linhas como imagem fora de sincronia */
static void blit(const uint16_t *px, const uint8_t *al, int w, int h, int x, int y, uint32_t tint, float ta, int glitch)
{
    const uint16_t tk = c565(tint);
    const unsigned ti = (unsigned)clampi((int)(ta * 32 + 0.5f), 0, 32);
    for (int j = 0; j < h; j++) {
        const int py = y + j;
        if (py < cy0 || py >= cy1) continue;
        const int ox = x + (glitch ? ((j / 3 * 7 + glitch) % 5 - 2) : 0);
        uint16_t *d = cv + py * W + ox;
        for (int i = 0; i < w; i++) {
            const unsigned a = al[j * w + i];
            if (!a || ox + i < cx0 || ox + i >= cx1) continue;
            uint16_t c = px[j * w + i];
            if (ti) c = mix(c, tk, ti);
            d[i] = a >= 32 ? c : mix(d[i], c, a);
        }
    }
}
/* Um micro inteiro: a figura guardada e, por cima, as pupilas olhando para (lx, ly) */
static void draw_micro(const sprite_t *o, int kind, int x, int y, float lx, float ly, bool blink, uint32_t tint, float ta, int glitch)
{
    blit(o->px, o->al, SPW, SPH, x, y, tint, ta, glitch);
    if (glitch) return;
    const int ex = x + SPW / 2, ey = y + eye_at[kind][1] + (kind == MC_MOUSE);
    const float dx = lx - (float)ex, dy = ly - (float)ey;
    const int px = dx < -26 ? -1 : (dx > 14 ? 1 : 0), py = dy > 24 ? 0 : -1;
    for (int k = 0; k < 2; k++) {
        const int cx = x + eye_at[kind][2 * k];
        if (blink) { rect(cx - 2, ey - 2, 4, 3, INK, 0.75f); continue; }
        rect(cx - 1 + px, ey + py, 2, 2, 0x0A0D18, 1);
    }
}

/* ------------------------------------------------------------------ */
/* Invasores e naves de cada micro, ponto a ponto                     */
/*                                                                    */
/* '.' = vazio, 0-9 e a-f = numero de cor na paleta da maquina, l m r */
/* = pupila quando o invasor olha para a esquerda, o meio e a direita */
/* (senao, o branco do olho). '>' no fim: a linha espelha no segundo  */
/* passo da marcha. Para redesenhar um invasor basta mexer aqui.      */
/* ------------------------------------------------------------------ */

#define FOE_W 24        /* espaco de um invasor, em pixels */
#define FOE_H 18

/* 12 pontos largos por invasor: APPLE II, ATARI 800, AMSTRAD, C64 e BBC MICRO */
static const char fat_art[5][3][FOE_H][14] = {
    {   /* APPLE II */
        { "............", "..11111111..", ".1333333331.", "130000000031", "133300003331", "13lmr00lmr31",
          "133330033331", "130000000031", "132020020231", "130202202031", "130000000031", ".1333333331.",
          "..11111111..", "....3333....", "..33333333..", ".33......33.", ".3.......33.>", "33..........>" },
        { "............", ".3333333333.", "355555555553", "350000000053", "353300003353", "35lmr00lmr53",
          "353330033353", "350000000053", "355555555553", "344444444443", "340000000043", "340333333043",
          "340000000043", "344444444443", ".3333333333.", ".33......33.", ".3.......33.>", "33..........>" },
        { "............", "222222222222", "233333333222", "233333333202", "222222222222", "223322223322",
          "22lmr22lmr22", "223332233322", "222222222222", "222200002222", "222033330222", "222030030222",
          "222033330222", "222200002222", "222222222222", ".33......33.", ".3.......33.>", "33..........>" }
    },
    {   /* ATARI 800 */
        { "8..........8", ".f........f.", "..f......f..", "...f....f...", ".cccccccccc.", "cccccccccccc",
          "c1111111111c", "c1661111661c", "b1lmr11lmr1b", "b1666116661b", "b1111111111b", "b1611661161b",
          "b1166116611b", "bbbbbbbbbbbb", ".bbbbbbbbbb.", "..f......f..", ".ff......f..>", ".f.......ff.>" },
        { "............", ".eeeeeeeeee.", "eeeeeeeeeeee", "e8888888888e", "e8668888668e", "e8lmr88lmr8e",
          "d7666776667d", "d7777777777d", "dddddddddddd", "d1d1d11d1d1d", "dddddddddddd", "d1d1d11d1d1d",
          ".dddddddddd.", "..55.55.55..", "..55.55.55..", "..f......f..", ".ff......f..>", ".f.......ff.>" },
        { "...88.......>", "..8688......>", "..8888......>", "...77.......>", "....ff......>", ".....ff.....>",
          ".....ff.....>", "...ffffff...", ".ffffffffff.", "ffffffffffff", "f1661111661f", "f1lmr11lmr1f",
          "f1666116661f", "ffffffffffff", ".ffffffffff.", "..f......f..", ".ff......f..>", ".f.......ff.>" }
    },
    {   /* AMSTRAD */
        { "............", ".7777777777.", "766666666665", "761111111165", "768811118865", "76lmr11lmr65",
          "768881188865", "761111111165", "761a1aa1a165", "7611a11a1165", "761111111165", "766666666665",
          "655555555553", ".3333333333.", "...665533...", "..6......5..", ".66......5..>", ".6.......55.>" },
        { "............", "..88....88..", "..lmr..lmr..", "..888..888..", "...9....9...", ".aaaaaaaaaa.",
          "a99999999992", "a91919919192", "a99999999992", "a19191191912", "a99999999992", "a91111111192",
          "a99999999992", ".2222222222.", "............", "..9......9..", ".99......9..>", ".9.......99.>" },
        { "............", ".eeeeeeeeee.", "eddddddddddd", "ed88888888dd", "ed44444444dd", "ed88888888dd",
          "ed00000000dd", "e0880000880d", "e0lmr00lmr0d", "e0888008880d", "ed00000000dd", "eddddddddddd",
          "ed00000000dd", "edd0dddd0ddd", ".1111111111.", "..d......d..", ".dd......d..>", ".d.......dd.>" }
    },
    {   /* C64 */
        { "..1......1..", "...1....1...", "....d..d....", ".dddddddddd.", "d5555555555b", "d5bbbbbbbb5b",
          "d511bbbb115b", "d5lmrbblmr5b", "d5111bb1115b", "d5bbbbbbbb5b", "d5bdbddbdb5b", "d5bbdbbdbb5b",
          "d5555555555b", ".bbbbbbbbbb.", "............", "..5......5..", ".55......5..>", ".5.......55.>" },
        { "............", "..11....11..", "..lmr..lmr..", "..111..111..", "...7....7...", ".7777777777.",
          "7aaaaaaaaaab", "7ababaababab", "7aaaaaaaaaab", "7babababbabb", "7aaaaaaaaaab", "7abbbbbbbbab",
          "7aaaaaaaaaab", ".bbbbbbbbbb.", "............", "..a......a..", ".aa......a..>", ".a.......aa.>" },
        { "...22.......>", "..2122......>", "..2222......>", "...22.......>", "....ff......>", ".....fb.....>",
          ".....fb.....>", "...ffffff...", ".ffffffffff.", "f3333333333b", "f311bbbb113b", "f3lmrbblmr3b",
          "f3111bb1113b", "f3333333333b", ".bbbbbbbbbb.", "..3......3..", ".33......3..>", ".3.......33.>" }
    },
    {   /* BBC MICRO */
        { "............", ".6666666666.", "666666666666", "660000000066", "667700007766", "66lmr00lmr66",
          "667770077766", "660000000066", "660303303066", "660030030066", "660000000066", "666666666666",
          ".4444444444.", "....4444....", "..44444444..", "..6......6..", ".66......6..>", ".6.......66.>" },
        { "............", "..77....77..", "..lmr..lmr..", "..777..777..", "...1....1...", ".1111111111.",
          "111111111111", "173737737371", "111111111111", "137373373731", "111111111111", "113333333311",
          "111111111111", ".1111111111.", "............", "..3......3..", ".33......3..>", ".3.......33.>" },
        { "............", "555555555555", "577777777555", "577777777505", "577777777555", "555555555555",
          "557755557755", "55lmr55lmr55", "557775577755", "555555555555", "555000000555", "550077770055",
          "550070070055", "550077770055", "555000000555", "..7......7..", ".77......7..>", ".7.......77.>" }
    }
};

/* 24 pontos finos: PC XT, SPECTRUM e MSX (nos dois ultimos, '#' = aceso; a cor vem do bloco ou da linha) */
static const char fine_art[3][3][FOE_H][26] = {
    {   /* PC XT */
        { "........................", "..11111111111111111111..", ".1333333333333333333331.",
          "131111111111111111111131", "131000000000000000000131", "131033000000000000330131",
          "1310lmr3000000003lmr0131", "131033330000000033330131", "131000000000000000000131",
          "131003000300003000300131", "131000303030030303000131", "131000000000000000000131",
          "131111111111111111111131", ".1333333333333333333331.", "..11111111111111111111..",
          "......333......333......", "....333........333......>", "....33...........333....>" },
        { "........................", ".2222222222222222222222.", "233333333333333333333332",
          "232222222222222222222232", "232000000000000000000232", "232033000000000000330232",
          "2320lmr3000000003lmr0232", "232033330000000033330232", "232000000000000000000232",
          "232222222222222222222232", "232333333332233333333232", "232300000000000000003232",
          "232333333332233333333232", "232222222222222222222232", ".2222222222222222222222.",
          "......333......333......", "....333........333......>", "....33...........333....>" },
        { "........................", "..1111111111111111111...", "..1333333333333311111...",
          "..1322222222222311111...", "..1333333333333311101...", "..1111111111111111101...",
          "..1111111111111111111...", "..1133111111111331111...", "..113lmr111113lmr1111...",
          "..1133331111133331111...", "..1111111000011111111...", "..1111110333301111111...",
          "..1111103300330111111...", "..1111103300330111111...", "..1111110333301111111...",
          ".....3333.....3333......", "...333........333.......>", "...33..........333......>" }
    },
    {   /* SPECTRUM */
        { "....##............##....", "......##........##......", "........##....##........",
          ".######################.", "########################", "##....................##",
          "##.###............###.##", "##.##lmr........lmr##.##", "##.#####........#####.##",
          "##....................##", "##...#...#....#...#...##", "##....#.#.#..#.#.#....##",
          "########################", ".######################.", ".....##..........##.....",
          "...####..........##.....>", "...##............####...>", "........................" },
        { "...####..........####...", "..#######......#######..", "..##lmr##......##lmr##..",
          "..########....########..", "...######......######...", ".....##..........##.....",
          ".######################.", "########################", "##..##..##....##..##..##",
          "########################", "#..##..##..##..##..##..#", "########################",
          "####................####", ".######################.", "......##........##......",
          "....####........##......>", "....##..........####....>", "........................" },
        { ".######################.", "########################", "##....................##",
          "##.##################.##", "##.##################.##", "##....................##",
          "##.####..........####.##", "##.##lmr#......#lmr##.##", "##.######......######.##",
          "##....................##", "########################", "###..................###",
          "##.##################.##", ".######################.", "......##........##......",
          "....####........##......>", "....##..........####....>", "........................" }
    },
    {   /* MSX */
        { "...##..............##...", ".....##..........##.....", ".......##......##.......",
          "..####################..", ".######################.", ".##..................##.",
          ".##.##............##.##.", ".##.#lmr........lmr#.##.", ".##.####........####.##.",
          ".##..................##.", ".##...##..####..##...##.", ".##..................##.",
          ".######################.", "..####################..", "......##........##......",
          ".....###........##......>", ".....#..........###.....>", "........................" },
        { "....###..........###....", "...#####........#####...", "...#lmr#........#lmr#...",
          "...######......######...", "....####........####....", ".######################.",
          "########################", "##.##.##.##..##.##.##.##", "########################",
          "#.##.##.##.##.##.##.##.#", "########################", "###..................###",
          "########################", ".######################.", "......##........##......",
          ".....###........##......>", ".....#..........###.....>", "........................" },
        { "..####################..", ".######################.", ".##..................##.",
          ".##.###..........###.##.", ".##.#lmr#......#lmr#.##.", ".##.#####......#####.##.",
          ".##..................##.", ".######################.", ".#.#.#.##########.#.#.#.",
          ".######################.", ".#.#.#.##########.#.#.#.", "..####################..",
          "....##.##.####.##.##....", "....##.##.####.##.##....", "......##........##......",
          ".....###........##......>", ".....#..........###.....>", "........................" }
    }
};

/* ZX81: seis por quatro blocos de 4x4, os caracteres graficos do teclado dele */
static const char zx_art[3][4][7] = {
    { "#....#", "######", "#.##.#", ".#..#." },
    { ".####.", "##..##", "######", "#.##.#" },
    { "######", "#.##.#", "######", ".#..#." }
};
static const uint8_t spec_ink[3] = { 13, 14, 11 };      /* SPECTRUM: tinta de cada fileira, em brilho */
/* MSX: cada linha de oito pontos so tem uma cor sobre o preto; aqui, a cor de cada linha */
static const char msx_ink[3][FOE_H + 1] = { "fee77755544457eeee", "ffffe899886666eeee", "333332222cccbaeeee" };

static const char fat_ship[5][14][13] = {
    { ".....33.....", ".....33.....", "....3333....", "....3113....", "....3113....", "....3113....", "...333333...",
      "...311113...", "..33111133..", ".3311111133.", "331113311133", "3111.33.1113", "31...33...13", "3....22....3" },
    { ".....66.....", ".....66.....", "....6666....", "....6116....", "....6116....", "....6666....", "....cccc....",
      "....6666....", "...c6666c...", "..cc6666cc..", "..cc6666cc..", "..cc.66.cc..", "..c......c..", ".....55....." },
    { ".....88.....", ".....88.....", "....8888....", "....8228....", ".6..8228..6.", ".6..8228..6.", ".6.888888.6.",
      ".6.898898.6.", ".6889889886.", ".8899889988.", "889998899988", "8999.88.9998", "89...55...98", "8....55....8" },
    { ".....11.....", ".....11.....", "....1111....", "..f.1661.f..", "..f.1661.f..", "..f331133f..", ".3333333333.",
      "333333333333", "3ee333333ee3", "3bbbbbbbbbb3", "333333333333", ".3333333333.", "..33.33.33..", "...7....7..." },
    { ".....77.....", ".....77.....", "....7777....", "....7447....", "...374473...", "...367763...", "..36677663..",
      "..36677663..", ".3666776663.", ".3666776663.", "366667766663", "366667766663", "333333333333", "..11....11.." }
};
static const char fine_ship[3][16][13] = {     /* PC XT, SPECTRUM e MSX: metade esquerda; a outra e o espelho. 'F' = motor */
    { "...33.......", "...33.......", "..3333......", "..3113......",
      "..3113......", "..3333....33", "..3333...333", "..3333...300",
      "..1333..3300", "..1333333333", "..1331111111", ".11333333333",
      "111331111111", "11.1333..333", "1..1111...33", "....22......" },
    { "...........#", "...........#", "..........##", "..........##",
      ".........###", "..#......#..", "..#.....##..", "..#.....##..",
      "..##...####.", "..##..######", ".####.######", ".###########",
      "############", "###.###.####", "##...#...###", "#.........FF" },
    { "............", "...........#", "..........##", ".........###",
      ".........#..", "..#.....##..", "..#.....##..", "..#....#####",
      "..##..######", ".###########", "############", "############",
      "####.#######", "##....##.###", "#......#..##", "..........FF" }
};
static const char zx_ship[4][7] = { "..##..", "..##..", ".####.", "######" };

/* ---- as figuras prontas para uso ---- */

#define NAT_W 30
#define NAT_H 27
enum { PX_NONE = 0x7F, PX_MASK = 0x7E };        /* vazio; contorno que recorta o fundo. Acima de 0x80: pupila */
typedef struct { uint8_t w, h; int8_t ox, oy; uint8_t px[2][NAT_H][NAT_W]; } nat_t;     /* duas poses */
static nat_t nat[3], nat_ship[3];               /* os tres invasores da fase; a nave parada, para a esquerda e para a direita */

/* Contorno de um ponto em volta da figura, para ela se destacar do cenario */
static void outline(nat_t *o)
{
    for (int p = 0; p < 2; p++)
        for (int y = 0; y < o->h; y++)
            for (int x = 0; x < o->w; x++) {
                if (o->px[p][y][x] != PX_NONE) continue;
                for (int k = 0; k < 4; k++) {
                    const int i = x + (k == 0) - (k == 1), j = y + (k == 2) - (k == 3);
                    if (i < 0 || j < 0 || i >= o->w || j >= o->h) continue;
                    const uint8_t v = o->px[p][j][i];
                    if (v != PX_NONE && v != PX_MASK) { o->px[p][y][x] = PX_MASK; break; }
                }
            }
}
/* Le uma figura escrita em letras. stride = bytes por linha; ink = cor do '#' em cada linha */
static void bake_text(nat_t *o, const char *rows, int stride, int w, int h, const uint8_t *ink)
{
    memset(o->px, PX_NONE, sizeof o->px);
    o->w = (uint8_t)(w + 2); o->h = (uint8_t)(h + 2); o->ox = o->oy = -1;
    for (int p = 0; p < 2; p++)
        for (int y = 0; y < h; y++) {
            const char *r = rows + y * stride;
            const bool turn = p && r[w] == '>';
            for (int x = 0; x < w; x++) {
                const char ch = r[turn ? w - 1 - x : x];
                uint8_t v = PX_NONE;
                if (ch == '#') v = ink[y];
                else if (ch >= '0' && ch <= '9') v = (uint8_t)(ch - '0');
                else if (ch >= 'a' && ch <= 'f') v = (uint8_t)(ch - 'a' + 10);
                else if (ch == 'l' || ch == 'm' || ch == 'r') v = (uint8_t)(0x80 | (ch == 'l' ? 0 : ch == 'm' ? 1 : 2) << 5 | (ink ? ink[y] : vd.eye));
                if (ch == '0') v = vd.mask;         /* preto de verdade, mesmo onde o fundo muda de cor */
                o->px[p][y + 1][x + 1] = v;
            }
        }
    outline(o);
}
/* ZX81: cada letra vira um bloco de 4x4 */
static void bake_blocks(nat_t *o, const char (*rows)[7])
{
    memset(o->px, PX_NONE, sizeof o->px);
    o->w = 24; o->h = 16; o->ox = o->oy = 0;
    for (int p = 0; p < 2; p++) for (int y = 0; y < 16; y++) for (int x = 0; x < 24; x++) {
        const int c = x / 4, r = y / 4;
        bool on = rows[r][c] == '#';
        if (p && r == 3) on = (c == 0 || c == 5) ? rows[3][1] == '#' : (rows[3][c == 1 || c == 4 ? c : 1] == '#' && c != 1 && c != 4);     /* segundo passo: os pes abrem */
        if (on) o->px[p][y][x] = 1;
    }
}
/* AMIGA: uma figura suave, com transparencia, vira numeros de cor de bordas secas */
static void to_numbers(uint8_t *to, int stride, const uint16_t *px, const uint8_t *al, int w, int h)
{
    static const uint8_t all[31] = { 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31 };
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
        to[y * stride + x] = al[y * w + x] < 17 ? PX_NONE : (uint8_t)pick(px[y * w + x], all, 31, 0);
}
static void bake_smooth(nat_t *o, int pose, const uint16_t *px, const uint8_t *al, int w, int h, int ox, int oy)
{
    o->w = (uint8_t)w; o->h = (uint8_t)h; o->ox = (int8_t)ox; o->oy = (int8_t)oy;
    to_numbers(o->px[pose][0], NAT_W, px, al, w, h);
}
static uint8_t pixel_of(const nat_t *o, int pose, int look, int solid, int y, int x)
{
    const uint8_t v = o->px[pose][y][x];
    if (v == PX_NONE) return PX_NONE;
    if (v == PX_MASK) return vd.mask;
    if (v & 0x80) return (v >> 5 & 3) == look ? vd.mask : (uint8_t)(solid >= 0 ? solid : v & 31);
    return (uint8_t)(solid >= 0 && v != vd.mask ? solid : v);
}
/* Poe uma figura na tela: (x, y) = canto; look = 0 a 2, para onde olha (3 = olho fechado); solid >= 0 pinta tudo de uma cor */
static void stamp(const nat_t *o, int pose, float fx, float fy, int look, int solid)
{
    int x = (int)floorf(fx + 0.5f) - L.x0 + o->ox * PW, y = (int)floorf(fy + 0.5f) - L.y0 + o->oy;
    if (micro == M_ZX81) { x = floor_div(x + 2, 4) * 4; y = floor_div(y + 2, 4) * 4; }
    x = floor_div(x, PW);
    if (x >= VW || y >= VH || x + o->w <= 0 || y + o->h <= 0) return;
    if (micro == M_ZX81) {                      /* sobre algo escuro, o boneco ganha um contorno branco de um bloco */
        bool over = false;
        for (int j = -3; j < o->h + 4 && !over; j += 4) for (int i = -3; i < o->w + 4 && !over; i += 4)
            over = x + i >= 0 && x + i + 1 < VW && y + j >= 0 && y + j < VH && (back[(y + j) * VW + x + i] | back[(y + j) * VW + x + i + 1]);     /* dois pontos: o cinza e pontilhado */
        if (over) for (int j = 0; j < o->h; j += 4) for (int i = 0; i < o->w; i += 4)
            if (pixel_of(o, pose, look, solid, j, i) == 1) for (int q = -4; q < 8; q++) for (int p = -4; p < 8; p++) dot(x + i + p, y + j + q, 0);
    }
    if (micro == M_SPECTRUM) for (int j = 0; j < o->h; j++) for (int i = 0; i < o->w; i++) if (pixel_of(o, pose, look, solid, j, i) != PX_NONE) wipe(x + i, y + j);
    for (int j = 0; j < o->h; j++) for (int i = 0; i < o->w; i++) {
        const uint8_t c = pixel_of(o, pose, look, solid, j, i);
        if (c != PX_NONE) dot(x + i, y + j, c);
    }
}

/* Prepara os invasores e a nave da fase */
static void paint_micro(int kind, const stage_t *s, int pose, bool hurt, int x, int y);
static void draw_ship(float x, float y, float lean, int guns, float fire, float clock, float al);
static void bake_natives(int st)
{
    static const int8_t fat[MAX_STAGES] = { -1, 0, 1, -1, -1, -1, 2, 3, 4, -1 };
    const stage_t *s = &STAGES[st - 1];
    uint8_t ink[FOE_H];
    if (st == M_ZX81) {
        for (int k = 0; k < 3; k++) bake_blocks(&nat[k], zx_art[k]);
        for (int k = 0; k < 3; k++) { bake_blocks(&nat_ship[k], zx_ship); memcpy(nat_ship[k].px[1], nat_ship[k].px[0], sizeof nat_ship[k].px[0]); nat_ship[k].ox = -12; nat_ship[k].oy = -8; }
        return;
    }
    if (st == M_AMIGA) {
        static uint16_t dark[NAT_W * NAT_H], px[NAT_W * NAT_H];
        static uint8_t al[NAT_W * NAT_H];
        for (int k = 0; k < 6; k++) {
            bake(&spr[0], s->art[k / 2], s, k & 1, false);
            bake_smooth(&nat[k / 2], k & 1, spr[0].px, spr[0].al, SPW, SPH, -1, -3);
        }
        uint16_t *was = cv;
        cv = fb;
        for (int k = 0; k < 6; k++) {                   /* a nave: parada e virando, com a chama alta e baixa */
            const float to = k / 2 == 0 ? 0 : (k / 2 == 1 ? -1.0f : 1.0f), t = k & 1 ? 0.033f : 0.1f;
            clip(0, 0, NAT_W, NAT_H);
            fill(0, 0, NAT_W, NAT_H, 0x0000, 1);
            draw_ship(15, 13, to, 3, 0, t, 1);
            for (int y = 0; y < NAT_H; y++) memcpy(dark + y * NAT_W, cv + y * W, NAT_W * sizeof(*dark));
            fill(0, 0, NAT_W, NAT_H, 0xFFFF, 1);
            draw_ship(15, 13, to, 3, 0, t, 1);
            unmix(dark, px, al, NAT_W, NAT_H);
            bake_smooth(&nat_ship[k / 2], k & 1, px, al, NAT_W, NAT_H, -15, -13);
        }
        clip_all();
        cv = was;
        return;
    }
    if (fat[st - 1] >= 0) {
        for (int k = 0; k < 3; k++) bake_text(&nat[k], fat_art[fat[st - 1]][k][0], 14, 12, FOE_H, NULL);
        bake_text(&nat_ship[0], fat_ship[fat[st - 1]][0], 13, 12, 14, NULL);
        nat_ship[0].ox = -7; nat_ship[0].oy = -8;
    } else {
        const int m = st - M_PCXT;
        for (int k = 0; k < 3; k++) {
            for (int y = 0; y < FOE_H; y++) ink[y] = st == M_SPECTRUM ? spec_ink[k] : (uint8_t)(msx_ink[k][y] <= '9' ? msx_ink[k][y] - '0' : msx_ink[k][y] - 'a' + 10);
            bake_text(&nat[k], fine_art[m][k][0], 26, 24, FOE_H, ink);
        }
        static char ship[16][25];                   /* a metade desenhada e o espelho dela */
        for (int y = 0; y < 16; y++) {
            for (int x = 0; x < 12; x++) {
                char ch = fine_ship[m][y][x];
                if (ch == 'F') ch = '#';
                ship[y][x] = ship[y][23 - x] = ch;
            }
            ship[y][24] = 0;
            ink[y] = st == M_MSX ? (y < 5 ? 15 : (y < 9 ? 14 : (y < 13 ? 7 : 5))) : 15;
        }
        bake_text(&nat_ship[0], ship[0], 25, 24, 16, ink);
        nat_ship[0].ox = -13; nat_ship[0].oy = -9;
    }
    nat_ship[1] = nat_ship[2] = nat_ship[0];
}

/* ---- a nave ---- */

/* (x, y) = centro; lean de -1 a 1 inclina ao andar; guns = 1 a 3 canhoes */
static void draw_ship(float x, float y, float lean, int guns, float fire, float clock, float al)
{
    static const float wing[] = { 2.0f,-2.5f, 12.0f,4.2f, 12.0f,7.6f, 2.0f,6.4f };
    static const float wing_o[] = { 1.0f,-4.6f, 13.2f,3.5f, 13.2f,8.9f, 1.0f,7.7f };
    static const float hull[] = { 0,-10.0f, 2.4f,-5.6f, 4.2f,1.6f, 3.7f,7.0f, -3.7f,7.0f, -4.2f,1.6f, -2.4f,-5.6f };
    static const float hull_o[] = { 0,-12.0f, 3.6f,-6.2f, 5.4f,1.6f, 4.8f,8.2f, -4.8f,8.2f, -5.4f,1.6f, -3.6f,-6.2f };
    static const float glass[] = { 0,-5.4f, 1.9f,-1.6f, 1.5f,2.4f, -1.5f,2.4f, -1.9f,-1.6f };
    const xf_t t = xform(x, y, 1 - 0.12f * fabsf(lean), 1, 0.13f * lean), m = xform(x, y, -(1 - 0.12f * fabsf(lean)), 1, 0.13f * lean);
    /* chama do motor */
    const float f = 5.0f + 2.2f * sinf(clock * 47) + 1.2f * sinf(clock * 31);
    glow(x, y + 10, 9, 0xFF8A1F, 0.42f * al);
    const float fl[] = { -2.8f, 7, 2.8f, 7, 0, 7 + f }, fi[] = { -1.4f, 7, 1.4f, 7, 0, 7 + f * 0.55f };
    shape(PTS(fl), &t, 0xFFC93C, 0xFF5A1F, 0.95f * al);
    shape(PTS(fi), &t, 0xFFFFFF, 0xFFF3B0, al);
    /* asas */
    shape(PTS(wing_o), &t, INK, INK, al); shape(PTS(wing_o), &m, INK, INK, al);
    shape(PTS(hull_o), &t, INK, INK, al);
    shape(PTS(wing), &t, 0x7FD6FF, 0x1C63B8, al); shape(PTS(wing), &m, 0x9FE2FF, 0x2A78CC, al);
    for (int k = -1; k <= 1; k += 2) {
        float gx, gy;
        xf_pt(&t, (float)k * 11.4f, 3.0f, &gx, &gy);        /* luzes nas pontas das asas */
        int ix = (int)floorf(gx), iy = (int)floorf(gy);
        rect(ix - 1, iy - 1, 3, 7, INK, al);
        rect(ix, iy, 1, 3, 0xFFBE28, al); rect(ix, iy + 3, 1, 2, 0xE0501C, al);
        if (guns < 2) continue;
        xf_pt(&t, (float)k * 7.5f, -4.0f, &gx, &gy);        /* canhoes, quando o tiro e duplo ou triplo */
        ix = (int)floorf(gx); iy = (int)floorf(gy);
        rect(ix - 1, iy - 1, 4, 9, INK, al);
        rect(ix, iy, 1, 7, 0xFFF1B8, al); rect(ix + 1, iy, 1, 7, 0xE0A020, al);
    }
    /* casco, cabine e motor */
    shape(PTS(hull), &t, 0xFFFFFF, 0x7FA9D0, al);
    shape(PTS(glass), &t, 0x0E2B55, 0x49D6FF, al);
    float a, b;
    xf_pt(&t, -0.7f, -2.6f, &a, &b);
    pset((int)a, (int)b, 0xFFFFFF, 0.9f * al);
    xf_pt(&t, 0, 7.4f, &a, &b);
    rect((int)floorf(a) - 3, (int)floorf(b), 7, 1, 0xFFBE28, al);
    if (fire > 0) { glow(x, y - 12, 6, 0x9BF6FF, fire * al); disc(x, y - 11.5f, 1.6f, 0xFFFFFF, fire * al); }
}
/* Navezinha das vidas */
static void draw_life(int x, int y, bool lit)
{
    const uint32_t c = lit ? 0x5AC8FF : 0x2A3346, d = lit ? 0xFFFFFF : 0x3A455C, e = lit ? 0xFFBE28 : 0x2A3346;
    static const int8_t part[6][5] = { {0,-4,1,3,1}, {-1,-2,3,5,1}, {-2,0,1,3,0}, {2,0,1,3,0}, {-4,1,3,2,0}, {2,1,3,2,0} };      /* x, y, largura, altura, casco? */
    for (int i = 0; i < 6; i++) rect(x + part[i][0] - 1, y + part[i][1] - 1, part[i][2] + 2, part[i][3] + 2, INK, 1);
    for (int i = 0; i < 6; i++) rect(x + part[i][0], y + part[i][1], part[i][2], part[i][3], part[i][4] ? d : c, 1);
    rect(x - 1, y + 3, 3, 1, e, 1);
}

/* ---- o chefe: um micro gigante ---- */

#define BSW 126
#define BSH 66
static uint16_t boss_px[BSW * BSH];         /* rascunho */
static uint8_t boss_al[BSW * BSH];

static void paint_boss(bool hurt)
{
    const stage_t *s = &STAGES[BOSS_STAGE - 1];
    const uint32_t body = hurt ? lerp24(s->body, 0x2A1C28, 0.28f) : s->body, acc = s->accent, dark = lerp24(body, 0x0A0C18, 0.6f);
    /* unidades de disco nos ombros: sao os canhoes dos lados */
    for (int k = 0; k < 2; k++) {
        const int x = k ? 97 : 9;
        cabinet(x, 15, 20, 20, 2, lerp24(body, 0x59607A, 0.22f));
        rrect(x + 2, 19, 16, 5, 1.2f, INK, 0x20263A, 1);
        rect(x + 3, 21, 14, 1, 0x596480, 1);
        rrect(x + 5, 28, 10, 7, 1.5f, INK, 0x181C2C, 1);
        led((float)x + 16.5f, 26.5f, hurt ? 0xFF3B30 : 0x7CF29B);
        rect(x + 3, 26, 6, 1, dark, 0.9f);
    }
    /* console: um teclado de mandibula */
    {
        static const float o[] = { 12,35, 114,35, 125,57, 125,62, 1,62, 1,57 };
        static const float b[] = { 13,36, 113,36, 123.5f,57, 2.5f,57 };
        const xf_t t = xform(0, 0, 1, 1, 0);
        shape(PTS(o), &t, INK, INK, 1);
        shape(PTS(b), &t, lerp24(body, 0xFFFFFF, 0.32f), lerp24(body, 0x10131F, 0.22f), 1);
        rect(14, 36, 98, 1, lerp24(body, 0xFFFFFF, 0.8f), 1);
        rrect(2, 57, 122, 4, 1, lerp24(body, 0x10131F, 0.30f), lerp24(body, 0x10131F, 0.55f), 1);
        rect(3, 57, 120, 1, lerp24(body, 0xFFFFFF, 0.25f), 1);
        for (int r = 0; r < 4; r++) {
            const int y = 40 + r * 4, x0 = 16 - r * 2, n = r == 3 ? 0 : 18 + r;
            for (int k = 0; k < n; k++) {
                const int kx = x0 + k * 4 + (k > 14 ? 6 : 0);
                if (kx > 108 + r * 2) break;
                const uint32_t c = r == 0 && k < 10 ? lerp24(acc, 0xFFFFFF, 0.15f) : (k == 0 || k == 14 ? lerp24(body, 0x59607A, 0.45f) : lerp24(body, 0xFFFFFF, 0.45f));
                rect(kx, y + 1, 3, 2, INK, 0.75f);
                rect(kx, y, 3, 2, c, 1);
                rect(kx, y, 3, 1, lerp24(c, 0xFFFFFF, 0.5f), 1);
            }
        }
        rect(34, 53, 46, 2, INK, 0.75f); rect(34, 52, 46, 2, lerp24(body, 0xFFFFFF, 0.45f), 1); rect(34, 52, 46, 1, 0xFFFFFF, 0.6f);
    }
    /* pescoco e cabeca */
    rrect(48, 32, 30, 5, 1.5f, INK, 0x262C40, 1);
    cabinet(31, 1, 64, 33, 4, body);
    rect(36, 31, 14, 1, dark, 0.9f);
    for (int k = 0; k < 5; k++) rect(76 + k * 3, 30, 1, 2, dark, 0.8f);
    tube(36, 5, 54, 23, 0x2A3A78);
    rect(33, 31, 2, 1, acc, 1);
    if (hurt) {
        crack(70, 6); crack(73, 13); crack(44, 9); crack(20, 18); crack(103, 40); crack(28, 41); crack(84, 16);
        for (int k = 0; k < 7; k++) rect(12 + k * 17, 44 + (k * 5) % 9, 3, 2, INK, 0.8f);      /* teclas que faltam */
    }
}
static uint8_t boss_ix[2][BSW * BSH];       /* o mesmo, em numeros de cor da paleta */
static void bake_boss(void)
{
    static uint16_t dark[BSW * BSH];
    uint16_t *was = cv;
    cv = fb;
    for (int k = 0; k < 2; k++) {
        clip(0, 0, BSW, BSH);
        fill(0, 0, BSW, BSH, 0x0000, 1);
        paint_boss(k);
        for (int y = 0; y < BSH; y++) memcpy(dark + y * BSW, cv + y * W, BSW * sizeof(*dark));
        fill(0, 0, BSW, BSH, 0xFFFF, 1);
        paint_boss(k);
        unmix(dark, boss_px, boss_al, BSW, BSH);
        to_numbers(boss_ix[k], BSW, boss_px, boss_al, BSW, BSH);
    }
    clip_all();
    cv = was;
}
static int tint(uint32_t c) { return near24(c, 1, 32); }       /* a cor da paleta mais parecida */
/* Poligono convexo cheio, em pontos do micro */
static void vpoly(const float *p, int n, int c)
{
    float ya = 1e9f, yb = -1e9f;
    for (int i = 0; i < n; i++) { ya = fminf(ya, p[2 * i + 1]); yb = fmaxf(yb, p[2 * i + 1]); }
    for (int y = (int)floorf(ya); (float)y <= yb; y++) {
        const float sy = (float)y + 0.5f;
        float a = 1e9f, b = -1e9f;
        for (int i = 0, j = n - 1; i < n; j = i++) {
            const float ay = p[2 * j + 1], by = p[2 * i + 1];
            if ((ay <= sy) == (by <= sy)) continue;
            const float x = p[2 * j] + (sy - ay) * (p[2 * i] - p[2 * j]) / (by - ay);
            a = fminf(a, x); b = fmaxf(b, x);
        }
        if (a <= b) vbox((int)floorf(a + 0.5f), y, (int)(b - a + 0.5f), 1, c);
    }
}
/* Cabo com um plugue na ponta */
static void cable(float x, float y, int side, float ph)
{
    const int dark = tint(0x333344), mid = tint(0x888899), lite = tint(0xEEDDCC), gold = tint(0xFFAA33);
    float px = x, py = y;
    for (int i = 1; i <= 7; i++) {
        const float t = (float)i / 7, nx = x + (float)side * (t * 17 + 3 * sinf(ph + t * 3)), ny = y + 17 * t * t - 7 * t + 5 * sinf(ph * 0.8f + t * 4) * t;
        for (int k = -1; k <= 1; k++) vline(px, py + (float)k, nx, ny + (float)k, k ? dark : mid);
        px = nx; py = ny;
    }
    vbox((int)px - 4, (int)py - 2, 8, 7, 1); vbox((int)px - 3, (int)py - 1, 6, 5, lite);
    vbox((int)px - 2, (int)py + 5, 1, 3, gold); vbox((int)px + 1, (int)py + 5, 1, 3, gold);
}
/* (x, y) = canto; mouth de 0 a 1 abre a boca; rage de 0 a 1 avermelha os olhos */
static void draw_boss(float fx, float fy, float ph, float mouth, float rage, float lx, bool hurt, bool struck, bool arms, int glitch)
{
    const int x = (int)floorf(fx), y = (int)floorf(fy);
    if (arms) { cable(fx + 8, fy + 48, -1, ph); cable(fx + BSW - 8, fy + 48, 1, ph + 1.7f); }
    for (int k = 0; k < 3; k++) {           /* jatos que o seguram no ar */
        const float jx = fx + 25 + (float)k * 38, j = 4 + 2 * sinf(ph * 5 + (float)k * 2);
        const float fl[] = { jx - 6, fy + 61, jx + 6, fy + 61, jx, fy + 63 + j }, fi[] = { jx - 3, fy + 61, jx + 3, fy + 61, jx, fy + 62 + j * 0.5f };
        vpoly(fl, 3, 15); vpoly(fi, 3, 27);
    }
    for (int j = 0; j < BSH; j++) {
        const int ox = x - L.x0 + (glitch ? ((j / 3 * 7 + glitch) % 5 - 2) : 0);
        for (int i = 0; i < BSW; i++) { const uint8_t c = boss_ix[hurt][j * BSW + i]; if (c != PX_NONE) dot(ox + i, y - L.y0 + j, c); }
    }
    if (glitch) return;
    /* a cara, acesa no tubo */
    const uint32_t base = struck ? 0xFFFFFF : lerp24(0xFFDC5A, 0xFF3B30, rage);
    const int ink = tint(base), hot = tint(lerp24(base, 0xFFFFFF, 0.55f));
    const float look = clampf((lx - (fx + BSW * 0.5f)) / 60, -1, 1) * 3;
    for (int k = -1; k <= 1; k += 2) {
        const float ex = fx + 63 + (float)k * 14, ey = fy + 13, d = (float)k;
        const float e[] = { ex - d * 8, ey - 0.5f, ex + d * 8.5f, ey - 5, ex + d * 7, ey + 3.5f, ex - d * 5, ey + 4 };
        const float i[] = { ex - d * 6, ey - 0.2f, ex + d * 7, ey - 3.8f, ex + d * 6, ey + 1.0f, ex - d * 4, ey + 1.4f };
        vpoly(e, 4, ink); vpoly(i, 4, hot);
        vbox((int)(ex + look) - 1, (int)ey - 2, 3, 5, 1);
    }
    const int my = y + 21, open = (int)(mouth * 4 + 0.5f);
    if (open) vbox(x + 48, my - 1, 30, 1 + open, tint(0x661133));
    for (int k = 0; k < 30; k++) {          /* dentes de onda triangular */
        const int z = k % 6 < 3 ? k % 6 : 5 - k % 6;
        vbox(x + 48 + k, my - 1 + z, 1, 1, hot);
        vbox(x + 48 + k, my + 1 + open - z + 1, 1, 1, ink);
    }
}

/* ------------------------------------------------------------------ */
/* A colecao de naves                                                 */
/*                                                                    */
/* No modo colecao, a nave de um micro voa nas fases dos outros. Ela  */
/* e tirada da tela da maquina dela, ja em cores, e entra por cima da */
/* tela da fase como visita: cada mundo continua com os limites dele, */
/* e a nave continua sendo ela mesma.                                 */
/* ------------------------------------------------------------------ */

#define SKIN_W 34
#define SKIN_H 30
#define SKIN_X 17               /* centro da nave dentro da figura */
#define SKIN_Y 13
#define ALL_STAGES ((1u << MAX_STAGES) - 1)
typedef struct { uint16_t px[SKIN_W * SKIN_H]; uint8_t on[SKIN_W * SKIN_H]; } skin_t;
static skin_t fleet[MAX_STAGES];        /* a vitrine */
static skin_t guest[3][2];              /* a nave da partida: parada e virando, com a chama alta e baixa */
static uint16_t guest_shot, guest_edge, guest_hot;      /* cores do tiro, da borda dele e do clarao */

static int bits_on(unsigned v) { int n = 0; for (; v; v &= v - 1) n++; return n; }
static bool finished(int k) { return sv.done[k - 1] == ALL_STAGES; }
/* Quantas naves ja sao suas: a primeira vem liberada, e vencer as 10 fases com uma libera a seguinte */
static int fleet_size(void) { int n = 1; while (n < MAX_STAGES && finished(n)) n++; return n; }
static bool fleet_gold(void) { return fleet_size() == MAX_STAGES && finished(MAX_STAGES); }       /* a colecao inteira venceu */
/* A fase em que a nave k continua: a primeira que ela ainda nao venceu */
static int next_for(int k)
{
    for (int s = 0; s < MAX_STAGES; s++) if (!(sv.done[k - 1] >> s & 1)) return s + 1;
    return 1;
}
/* Copia a nave da maquina que esta ligada para uma figura em cores */
static void lift(skin_t *to, int turn, int pose)
{
    static uint8_t dots[SKIN_W + 2];
    static uint16_t line[SKIN_W + 2];
    const nat_t *o = &nat_ship[turn];
    memset(to, 0, sizeof *to);
    for (int y = 0; y < SKIN_H; y++) {
        uint16_t *px = to->px + y * SKIN_W;
        uint8_t *on = to->on + y * SKIN_W;
        const int j = y - SKIN_Y - o->oy, dy = y - SKIN_Y - 6 - (PW == 1);
        memset(dots, 0, sizeof dots);
        for (int x = 0; x < SKIN_W; x++) {
            const int dx = x - SKIN_X, i = floor_div(dx, PW) - o->ox;
            uint8_t c = i >= 0 && i < o->w && j >= 0 && j < o->h ? pixel_of(o, pose, 1, -1, j, i) : PX_NONE;
            if (micro != M_ZX81 && micro != M_AMIGA && dy >= 0 && dy < 2 + 2 * pose && dx >= -PW && dx < PW) c = vd.fire;       /* a chama */
            if (micro == M_SPECTRUM && c != PX_NONE && c != vd.mask && abs(2 * dx + 1) < 9 && y >= SKIN_Y + 4) c = vd.fire;     /* no bloco da chama tudo fica vermelho */
            if (c == PX_NONE) continue;
            on[x] = 1;
            px[x] = lut[c];
            dots[(x + 1) >> 1] = c;
        }
        if (micro == M_APPLE) {                 /* no APPLE II a cor sai do circuito, pela posicao do ponto */
            apple_line(dots, line, SKIN_W + 2, lut);
            for (int x = 0; x < SKIN_W; x++) if (on[x] || line[x + 1] != lut[0]) { on[x] = 1; px[x] = line[x + 1]; }
        }
    }
    if (micro == M_ZX81)                        /* preta: leva em volta um pedaco do papel branco dela */
        for (int y = 0; y < SKIN_H; y++) for (int x = 0; x < SKIN_W; x++) {
            if (to->on[y * SKIN_W + x]) continue;
            for (int k = 0; k < 9; k++) {
                const int i = x + (k % 3 - 1) * 4, j = y + (k / 3 - 1) * 4;
                if (i >= 0 && i < SKIN_W && j >= 0 && j < SKIN_H && to->on[j * SKIN_W + i] == 1) { to->on[y * SKIN_W + x] = 2; to->px[y * SKIN_W + x] = lut[0]; break; }
            }
        }
}
static void bake_fleet(void)
{
    for (int k = 1; k <= MAX_STAGES; k++) { video_on(k); bake_natives(k); lift(&fleet[k - 1], 0, 1); }
}
static void bake_guest(int k)
{
    video_on(k);
    bake_natives(k);
    for (int t = 0; t < 3; t++) for (int p = 0; p < 2; p++) lift(&guest[t][p], t, p);
    guest_shot = lut[vd.shot];
    guest_edge = micro == M_AMIGA ? lut[15] : (micro == M_ZX81 ? lut[0] : 0);
    guest_hot = lut[vd.hot];
}
/* Poe a figura no quadro, com o centro em (x, y); shade: so a silhueta, nessa cor */
static void draw_skin(const skin_t *s, int x, int y, bool shade, uint32_t c)
{
    const uint16_t flat = c565(c);
    x -= SKIN_X; y -= SKIN_Y;
    for (int j = 0; j < SKIN_H; j++) {
        if (y + j < cy0 || y + j >= cy1) continue;
        for (int i = 0; i < SKIN_W; i++) {
            const uint8_t on = s->on[j * SKIN_W + i];
            if (!on || (shade && on == 2) || x + i < cx0 || x + i >= cx1) continue;
            cv[(y + j) * W + x + i] = shade ? flat : s->px[j * SKIN_W + i];
        }
    }
}
/* A visita: a nave escolhida e os tiros dela, por cima da tela da fase */
static bool visiting(void) { return hull && hull != stage; }
static void draw_guest(void)
{
    if (!visiting() || (state == STATE_READY && state_t < BOOT_T)) return;
    clip(L.x0, L.y0, L.x1, L.y1);
    for (int i = 0; i < MAX_PBULLETS; i++) {
        if (!rays[i].on) continue;
        const int x = (int)floorf(rays[i].x), y = (int)floorf(rays[i].y);
        if (hull == M_ZX81) { fill(x - 1, y - 1, 6, 10, guest_edge, 1); fill(x, y, 4, 8, guest_shot, 1); continue; }
        fill(x - 2, y - 1, 4, 8, guest_edge, 1);
        fill(x - 1, y, 2, 6, guest_shot, 1);
    }
    if (gone_t <= 0 && !(safe_t > 0 && ((now_ms / 90) & 1)) && state != STATE_GAMEOVER) {
        const int turn = lean < -0.35f ? 1 : (lean > 0.35f ? 2 : 0), x = (int)floorf(ship_x + 0.5f), y = (int)floorf(ship_y + 0.5f);
        draw_skin(&guest[turn][now_ms / 60 & 1], x, y, false, 0);
        if (muzzle_t > 0 && hull != M_ZX81) fill(x - 2, y - 13, 4, 3, guest_hot, 1);
    }
    clip_all();
}

/* ------------------------------------------------------------------ */
/* Cenarios                                                           */
/*                                                                    */
/* A arena e a tela do micro da fase. Cada paisagem e pintada em cores */
/* cheias e depois passa pelo modo de video daquela geracao: um bit,  */
/* fosforo verde, CGA, blocos de atributo, mosaico...                 */
/* ------------------------------------------------------------------ */

/* Sorteio fixo: o mesmo lugar da sempre o mesmo valor, de 0 a 1 */
static float hashf(int i, uint32_t s)
{
    uint32_t h = (uint32_t)i * 374761393u + s * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
}
static float vnoise(float x, uint32_t s)
{
    const int i = (int)floorf(x);
    float f = x - (float)i;
    f = f * f * (3 - 2 * f);
    return hashf(i, s) + (hashf(i + 1, s) - hashf(i, s)) * f;
}
static float hills(float x, uint32_t s) { return vnoise(x, s) * 0.58f + vnoise(x * 2.1f, s + 7) * 0.27f + vnoise(x * 4.4f, s + 13) * 0.15f; }

/* Degrade vertical de n cores, com pontilhado para esconder os degraus do RGB565 */
static void sky(int y0, int y1, const uint32_t *c, int n)
{
    for (int y = y0 < cy0 ? cy0 : y0; y < y1 && y < cy1; y++) {
        const float t = (float)(y - y0) / (float)(y1 - y0 > 1 ? y1 - y0 - 1 : 1) * (float)(n - 1);
        const int i = clampi((int)t, 0, n - 2);
        const float f = t - (float)i;
        uint16_t k[4];
        for (int x = 0; x < 4; x++) {
            const float d = ((float)bayer[y & 3][x] + 0.5f) / 16;
            const float r = (float)(c[i] >> 16 & 255) * (1 - f) + (float)(c[i + 1] >> 16 & 255) * f;
            const float g = (float)(c[i] >> 8 & 255) * (1 - f) + (float)(c[i + 1] >> 8 & 255) * f;
            const float b = (float)(c[i] & 255) * (1 - f) + (float)(c[i + 1] & 255) * f;
            k[x] = (uint16_t)(clampi((int)(r / 8.2258f + d), 0, 31) << 11 | clampi((int)(g / 4.0476f + d), 0, 63) << 5 | clampi((int)(b / 8.2258f + d), 0, 31));
        }
        for (int x = cx0; x < cx1; x++) cv[y * W + x] = k[x & 3];
    }
}
/* Clarao largo: como glow, com pontilhado no lugar dos degraus */
static void haze(float x, float y, float r, uint32_t c, float al)
{
    const int x0 = clampi((int)floorf(x - r), cx0, cx1), x1 = clampi((int)ceilf(x + r), cx0, cx1);
    const int y0 = clampi((int)floorf(y - r), cy0, cy1), y1 = clampi((int)ceilf(y + r), cy0, cy1);
    const uint16_t k = c565(c);
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++) {
            const float dx = (float)i + 0.5f - x, dy = (float)j + 0.5f - y, v = 1 - (dx * dx + dy * dy) / (r * r);
            if (v <= 0) continue;
            const int a = (int)(al * v * v * 32 + ((float)bayer[j & 3][i & 3] + 0.5f) / 16);
            if (a > 0) cv[j * W + i] = mix(cv[j * W + i], k, (unsigned)a);
        }
}
static void stars(int n, uint32_t s, int y1, uint32_t c, float al)
{
    for (int i = 0; i < n; i++) {
        const int x = (int)(hashf(i, s) * (float)W), y = (int)(hashf(i, s + 1) * (float)y1);
        const float a = al * (0.25f + 0.75f * hashf(i, s + 2));
        pset(x, y, c, a);
        if (i % 6 == 0) { pset(x - 1, y, c, a * 0.4f); pset(x + 1, y, c, a * 0.4f); pset(x, y - 1, c, a * 0.4f); pset(x, y + 1, c, a * 0.4f); }
    }
}
/* Serra: silhueta com degrade e um fio de luz no topo */
static void ridge(float base, float amp, float freq, uint32_t s, uint32_t top, uint32_t bot, uint32_t rim, float ra)
{
    for (int x = 0; x < W; x++) {
        const int y0 = (int)(base - amp * hills((float)x * freq, s));
        for (int y = y0; y < H; y++) pset(x, y, lerp24(top, bot, (float)(y - y0) / (amp + 14)), 1);
        pset(x, y0, rim, ra);
    }
}
static void cloud(float x, float y, float s, uint32_t c, float al)
{
    disc(x - s * 0.9f, y, s * 0.45f, c, al); disc(x - s * 0.3f, y - s * 0.28f, s * 0.62f, c, al); disc(x + s * 0.45f, y - s * 0.12f, s * 0.52f, c, al); disc(x + s, y + s * 0.06f, s * 0.36f, c, al);
    rect((int)(x - s * 1.2f), (int)(y + s * 0.08f), (int)(s * 2.5f), (int)(s * 0.36f), c, al);
}
static void palm(float x, float y, float h, int dir, uint32_t c)
{
    float px = x, py = y;
    for (int i = 1; i <= 6; i++) {
        const float t = (float)i / 6, nx = x + (float)dir * h * 0.26f * t * t, ny = y - h * t;
        stroke(px, py, nx, ny, 1.5f - 0.7f * t, c, 1);
        px = nx; py = ny;
    }
    static const float leaf[7][2] = { {-1.0f,0.10f}, {-0.86f,-0.34f}, {-0.46f,-0.62f}, {0.06f,-0.70f}, {0.54f,-0.58f}, {0.90f,-0.28f}, {1.0f,0.14f} };
    for (int k = 0; k < 7; k++) {               /* cada folha sobe um pouco e cai em arco */
        const float r = h * 0.40f, ex = leaf[k][0] * r, up = leaf[k][1] * r * 0.75f;
        float ax = px, ay = py;
        for (int i = 1; i <= 5; i++) {
            const float t = (float)i / 5, nx = px + ex * t, ny = py + up * 2 * t * (1 - t) * 1.6f + r * 0.62f * t * t + up * 0.25f * t;
            stroke(ax, ay, nx, ny, 1.25f - 0.8f * t, c, 1);
            stroke(nx, ny, nx + 0.4f * (nx > px ? 1.0f : -1.0f), ny + r * 0.20f * (1.1f - t * 0.6f), 0.55f, c, 0.9f);        /* franja */
            ax = nx; ay = ny;
        }
    }
    disc(px, py + 1, 1.6f, c, 1);
}

/* ---- as paisagens ---- */

static int hz;                  /* linha do horizonte */

/* Chao em perspectiva */
static void grid_floor(int y0, uint32_t c, uint32_t dark, float al)
{
    rect(0, y0, W, H - y0, dark, 1);
    const float vx = (float)(L.x0 + L.x1) * 0.5f, deep = (float)(H - y0);
    for (int i = 0; i < 9; i++) { const float t = (float)i / 8; rect(0, y0 + (int)(deep * t * t), W, 1, c, al * (0.35f + 0.65f * t)); }
    for (int i = -22; i <= 22; i++) stroke(vx + (float)i * 9, (float)y0, vx + (float)i * 34, (float)H, 0.3f, c, al * 0.8f);
    rect(0, y0, W, 1, lerp24(c, 0xFFFFFF, 0.4f), al);
}

static void paint_title_sky(void)       /* a invasao vista do quarto dos micros velhos */
{
    static const uint32_t c[] = { 0x04061A, 0x0B0E3C, 0x24186A, 0x5A2A8E, 0xA8468E };
    const float mid = (float)(L.x0 + L.x1) * 0.5f, half = (float)(L.x1 - L.x0) * 0.5f;
    sky(0, H, c, 5);
    haze(mid - half * 0.7f, (float)H * 0.34f, (float)W * 0.30f, 0x2A5BFF, 0.26f);
    haze(mid + half * 0.8f, (float)H * 0.40f, (float)W * 0.32f, 0xC03AA0, 0.24f);
    stars(120, 7, H * 3 / 4, 0xFFFFFF, 1);
    hz = H - (L.tall ? 58 : 34);
    ridge((float)hz + 2, 34, 0.022f, 71, 0x2C1658, 0x160A34, 0x8A4AB8, 0.7f);
    grid_floor(hz, 0xE05AC8, 0x12082E, 0.55f);
}

/* Estrelas soltas, um ponto cada, direto na memoria do micro */
static void vstars(int n, uint32_t s, int y1, const uint8_t *c, int nc)
{
    for (int i = 0; i < n; i++)
        vdot((float)L.x0 + hashf(i, s) * (float)(L.x1 - L.x0), (float)L.y0 + hashf(i, s + 1) * (float)(y1 - L.y0), c[i % nc]);
}
/* Elipse em linha fina */
static void voval(float x, float y, float rx, float ry, int c)
{
    float px = x + rx, py = y;
    for (int i = 1; i <= 28; i++) {
        const float a = (float)i * 2 * PI_F / 28, nx = x + rx * cosine(a), ny = y + ry * sinf(a);
        vline(px, py, nx, ny, c);
        px = nx; py = ny;
    }
}

/* Pinta a paisagem da fase e guarda em back, ja com as limitacoes do micro */
static void paint_machine(int st)
{
    const float mid = (float)(L.x0 + L.x1) * 0.5f, half = (float)(L.x1 - L.x0) * 0.5f, top = (float)(L.tall ? L.y0 + 26 : L.y0);
    uint8_t *const was_vt = vt, *const was_ct = ct;
    uint16_t *const was_cv = cv;
    hz = L.y1 - (L.tall ? 60 : 36);
    const float fh = (float)hz;
    vt = back; ct = cells_back; cv = fb;        /* o quadro serve de rascunho para o que e pintado em RGB */
    memset(back, 0, (size_t)VW * (size_t)VH);
    memset(cells_back, 7, (size_t)CW * (size_t)((VH + 7) >> 3));
    clip(L.x0, L.y0, L.x1, L.y1);
    rect(0, 0, W, H, 0x000000, 1);
    switch (st) {
    case M_ZX81: {      /* a lua a lapis: branco, preto e o cinza pontilhado dos caracteres */
        rect(0, 0, W, H, 0xFFFFFF, 1);
        const float x = mid + half * 0.62f, y = fh - 54;       /* a Terra nascendo, longe da formacao */
        disc(x, y, 22, 0x808080, 1);
        ridge(fh - 1, 62, 0.017f, 3, 0x808080, 0x808080, 0x808080, 1);
        ridge(fh + 1, 34, 0.031f, 9, 0x000000, 0x000000, 0x000000, 1);
        rect(0, hz + 1, W, H, 0xFFFFFF, 1);
        rect(0, hz + 1, W, 3, 0x000000, 1);
        for (int k = 0; k < 12; k++) rect((int)(hashf(k, 15) * (float)W) & ~7, hz + 9 + (int)(hashf(k, 16) * 22), 16, 4, 0x808080, 1);
        zx_cells();
        static const char star[3][2] = { ".", "+", "*" };
        for (int i = 0; i < 22; i++) say(L.x0 + (int)(hashf(i, 11) * (float)(L.x1 - L.x0 - 8)), L.y0 + (int)(hashf(i, 12) * (fh - 66 - (float)L.y0)), star[i % 5 == 0 ? 2 : i & 1], 1, 1, -1);
        break;
    }
    case M_APPLE: {     /* desenho em linhas, como nos programas de geometria */
        static const uint8_t c[] = { 3, 1, 3, 2, 3 };
        vstars(50, 21, hz - 30, c, 5);
        const float x = mid + half * 0.56f, y = top + 38;
        vring(x, y, 21, 2, 5);
        for (int k = -2; k <= 2; k++) { const float w = sqrtf(400 - (float)(k * k) * 64); vline(x - w, y + (float)k * 8, x + w, y + (float)k * 8, k & 1 ? 4 : 5); }
        voval(x, y, 9, 20, 4); vline(x, y - 20, x, y + 20, 4);
        float py[24];
        const int n = clampi((L.x1 - L.x0) / 18 + 2, 2, 24);
        for (int l = 0; l < 2; l++) {           /* duas serras de facetas; a da frente apaga a de tras */
            const float amp = l ? 25.0f : 52.0f, base = fh + (l ? 2.0f : 0.0f);
            const int c1 = l ? 2 : 1;
            for (int i = 0; i < n; i++) py[i] = base - amp * (0.18f + 0.82f * hashf(i, 40u + (uint32_t)l * 9));
            for (int i = 0; i + 1 < n; i++) {
                const float xa = (float)(L.x0 + i * 18 - 6), xb = xa + 18;
                for (int k = 0; k <= 18; k++) { const float t = (float)k / 18; vbox((int)(xa + (float)k), (int)(py[i] + (py[i + 1] - py[i]) * t), 1, (int)(base - py[i] - (py[i + 1] - py[i]) * t) + 1, 0); }
                vline(xa, py[i], xb, py[i + 1], c1);
                vline(xa, py[i], xa + 9, base, c1); vline(xb, py[i + 1], xa + 9, base, c1);
            }
        }
        vbox(L.x0, hz + 3, W, H, 0);
        for (int i = 0; i < 5; i++) { const float t = (float)i / 4; vline((float)L.x0, fh + 3 + 33 * t * t, (float)L.x1, fh + 3 + 33 * t * t, 4); }
        for (int i = -9; i <= 9; i++) vline(mid + (float)i * 20, fh + 3, mid + (float)i * 64, (float)L.y1, 4);
        break;
    }
    case M_ATARI: {     /* canion: o ceu inteiro sai de uma cor so, trocada a cada quatro linhas */
        static const uint32_t c[] = { 0x1C0C44, 0x3C1464, 0x742870, 0xA83C58, 0xD86038, 0xF09C40 };
        static const uint8_t use[] = { 1, 2, 3, 4, 5, 7 };
        raster_sky(L.y0, hz + 2, c, 6, 3, 4);
        rect(0, 0, W, H, 0xFF00FF, 1);
        const float x = mid - half * 0.42f;
        for (int j = -26; j < 27; j++) {        /* sol cortado em faixas */
            const float w = sqrtf(fmaxf(0, 27.0f * 27 - (float)(j * j)));
            if (j > 2 && (j - 3) % 6 < 1 + (j - 3) / 6) continue;
            rect((int)(x - w), hz - 14 + j, (int)(2 * w), 1, 0xF8DC70, 1);
        }
        rect(0, hz + 2, W, H, 0x4A1C10, 1);
        static const float mesa[6][3] = { {-0.98f,20,48}, {-0.60f,15,24}, {0.10f,18,36}, {0.36f,12,58}, {0.70f,27,44}, {1.12f,22,30} };
        for (int k = 0; k < 6; k++) {
            const float mx = mid + half * mesa[k][0], w = mesa[k][1], h = mesa[k][2], b = fh + 5, s = h * 0.42f;
            const float base[] = { mx - w * 1.9f, b, mx - w * 1.02f, b - s, mx + w * 1.02f, b - s, mx + w * 1.8f, b };
            const float wall[] = { mx - w, b - s + 1, mx - w * 0.94f, b - h, mx + w * 0.92f, b - h, mx + w, b - s + 1 };
            const float lit[] = { mx - w, b - s + 1, mx - w * 0.94f, b - h, mx - w * 0.45f, b - h, mx - w * 0.55f, b - s + 1 };
            poly(base, 4, 0x4A1C10, 0x4A1C10, 1); poly(wall, 4, 0x8C3C18, 0x8C3C18, 1); poly(lit, 4, 0xD07830, 0xD07830, 1);
            rect((int)(mx - w * 0.94f), (int)(b - h * 0.74f), (int)(w * 1.88f), 2, 0x4A1C10, 1);
            rect((int)(mx - w * 0.94f), (int)(b - h * 0.60f), (int)(w * 1.88f), 1, 0x4A1C10, 1);
        }
        ridge(fh + 16, 13, 0.05f, 5, 0x000000, 0x000000, 0x8C3C18, 1);
        digitize(use, 6, 0);
        { static const uint8_t w[] = { 6 }; vstars(16, 31, (hz + L.y0) / 2 - 20, w, 1); }
        break;
    }
    case M_PCXT: {      /* metropole em ciano, magenta e branco */
        static const uint8_t c[] = { 3, 3, 1, 3, 2 };
        vstars(56, 41, hz - 40, c, 5);
        const float x = mid + half * 0.52f, y = top + 38;
        for (int j = -22; j <= 22; j++) for (int i = -22; i <= 22; i++) if (i * i + j * j < 484 && (((i + j) & 1) || (i + 6) * (i + 6) + (j + 6) * (j + 6) < 150)) vdot(x + (float)i, y + (float)j, 2);
        for (int pass = 0; pass < 2; pass++) {
            int bx = L.x0 - 6;
            for (int i = 0; bx < L.x1; i++) {
                const uint32_t s = pass ? 17 : 5;
                const int w = 12 + (int)(hashf(i, s) * 16), h = pass ? 12 + (int)(46 * hashf(i, s + 3)) : 26 + (int)(60 * hashf(i, s + 3) * hashf(i, s + 4) * 1.4f), y0 = hz + (pass ? 8 : 2) - h;
                vbox(bx, y0, w, L.y1 - y0, 0);
                if (!pass) for (int j = y0; j < hz + 2; j++) for (int k = bx; k < bx + w; k++) if (((k + j * 2) & 3) == 0) vdot((float)k, (float)j, 2);
                vbox(bx, y0, w, 1, pass ? 1 : 2); vbox(bx, y0, 1, L.y1 - y0, pass ? 1 : 2);
                if (hashf(i, s + 5) > 0.6f) vbox(bx + w / 2, y0 - 8, 1, 8, pass ? 1 : 2);
                for (int j = y0 + 4; j < hz + (pass ? 6 : 0); j += 5) for (int k = bx + 3; k < bx + w - 2; k += 4) {
                    const float v = hashf(j * 31 + k, s + 6);
                    if (v > (pass ? 0.45f : 0.72f)) vbox(k, j, 2, 2, v > 0.86f ? 3 : 1);
                }
                bx += w;
            }
        }
        vbox(L.x0, hz + 8, W, L.y1, 0);
        vbox(L.x0, hz + 8, W, 2, 1);
        for (int k = L.x0; k < L.x1; k += 18) vbox(k, L.y1 - 8, 10, 1, 2);
        break;
    }
    case M_SPECTRUM: {  /* planeta de selva: cada bloco de 8x8 fica com duas cores */
        static const uint32_t c[] = { 0x000000, 0x000000, 0x000040, 0x0000B0 };
        static const uint8_t use[] = { 0, 1, 2, 3, 4, 5, 6 };
        sky(L.y0, hz, c, 4);
        stars(30, 51, hz - 46, 0xFFFFFF, 1);
        disc(mid - half * 0.55f, top + 40, 23, 0xD7D700, 1); disc(mid - half * 0.55f + 9, top + 34, 20, 0x000000, 1);
        disc(mid + half * 0.66f, top + 28, 10, 0xD70000, 1);
        ridge(fh + 2, 74, 0.016f, 8, 0x00A8C8, 0x000060, 0x00D7D7, 1);
        ridge(fh + 8, 44, 0.030f, 23, 0x00C000, 0x001800, 0xD7D700, 1);
        rect(0, hz + 8, W, H, 0x000000, 1);
        digitize(use, 7, 110);
        split_cells();
        const int wall = (hz + 8 - L.y0) & ~7;
        for (int y = wall; y < VH; y++) for (int i = 0; i < VW; i++) {      /* um muro de tijolos e, embaixo, chao liso: a nave nao se mistura */
            const int j = y & 7, o = (y >> 2 & 1) * 4;
            back[y * VW + i] = y < wall + 8 && !((j & 3) == 3 || ((i + o) & 7) == 7);
            cells_back[(y >> 3) * CW + (i >> 3)] = 2;
        }
        for (int i = 0; i < 26; i++) { const int c = 3 + i % 4; dot((int)(hashf(i, 55) * (float)VW), wall + 12 + (int)(hashf(i, 56) * (float)(VH - wall - 13)), c); }
        break;
    }
    case M_MSX: {       /* ilha ao luar */
        static const uint32_t c[] = { 0x000000, 0x000000, 0x101040, 0x3A3AB0 }, sea[] = { 0x5455ED, 0x3030A0, 0x202060 };
        static const uint8_t use[] = { 1, 4, 5, 7, 12, 2, 10, 11, 14, 15 };
        const float ix = mid - half * 0.58f, x = mid + half * 0.40f, y = top + 42;
        sky(L.y0, hz, c, 4);
        stars(40, 61, hz - 50, 0xFFFFFF, 1);
        disc(x, y, 23, 0xCCCCCC, 1); disc(x - 2, y - 2, 20, 0xFFFFFF, 1);
        disc(x - 8, y - 5, 5, 0xCCCCCC, 1); disc(x + 7, y + 3, 6, 0xCCCCCC, 1); disc(x - 3, y + 10, 4, 0xCCCCCC, 1);
        sky(hz, H, sea, 3);
        const float isle[] = { ix - 56, fh + 7, ix - 40, fh - 2, ix - 16, fh - 8, ix + 14, fh - 7, ix + 36, fh, ix + 54, fh + 7 };
        const xf_t t = xform(0, 0, 1, 1, 0);
        blob(PTS(isle), &t, 0xE6CE80, 0xD4C154, 1);
        palm(ix - 14, fh - 5, 42, -1, 0x21B03B); palm(ix + 2, fh - 6, 52, 1, 0x21C842); palm(ix + 26, fh - 2, 31, 1, 0x21B03B);
        digitize(use, 10, 56);
        for (int k = 0; k < 110; k++) {         /* reflexos: tracos de oito pontos, do tamanho de um bloco */
            const float d = hashf(k, 65), yy = fh + 2 + d * (float)(L.y1 - hz - 4), xx = k < 60 ? x + (hashf(k, 66) - 0.5f) * (20 + d * 70) : (float)L.x0 + hashf(k, 67) * 2 * half;
            vbox(L.x0 + (((int)xx - L.x0) & ~7), (int)yy, 8, 1, k < 60 ? 15 : 7);
        }
        limit_cells(8, 1, 2, false);
        break;
    }
    case M_AMSTRAD: {   /* piramides */
        static const uint32_t c[] = { 0x000000, 0x000060, 0x0000C0, 0x5000FF, 0xFF40FF };
        static const uint8_t use[] = { 0, 1, 2, 3, 4, 5, 6, 7, 13, 14 };
        sky(L.y0, hz, c, 5);
        disc(mid - half * 0.52f, top + 38, 21, 0xFFFF80, 1); disc(mid - half * 0.52f + 5, top + 42, 13, 0xFFFF00, 1);
        rect(0, hz, W, 6, 0xFF8000, 1);
        static const float py[3][3] = { { 0.72f, 78, 60 }, { 0.12f, 60, 46 }, { -0.72f, 46, 34 } };
        for (int k = 0; k < 3; k++) {
            const float x = mid + half * py[k][0], w = py[k][1], h = py[k][2], b = fh + 6;
            const float lit[] = { x, b - h, x + w * 0.22f, b, x - w * 0.72f, b }, dk[] = { x, b - h, x + w * 0.22f, b, x + w * 0.66f, b };
            poly(lit, 3, 0xFFFF00, 0xFF8000, 1); poly(dk, 3, 0xA00000, 0x600000, 1);
            for (int j = 7; j < (int)h; j += 7) stroke(x - w * 0.72f * (float)j / h, b - h + (float)j, x + w * 0.22f * (float)j / h, b - h + (float)j, 0.35f, 0x800000, 1);
        }
        rect(0, hz + 6, W, H - hz, 0xE06000, 1);
        ridge(fh + 17, 14, 0.016f, 14, 0x800000, 0x500000, 0xFF8000, 1);
        digitize(use, 10, 120);
        { static const uint8_t s[] = { 8, 7, 9 }; vstars(40, 71, hz - 60, s, 3); }
        break;
    }
    case M_C64: {       /* castelo na serra */
        static const uint32_t c[] = { 0x000000, 0x000000, 0x40318D, 0x7869C4, 0x8B3F96 };
        static const uint8_t use[] = { 0, 4, 6, 14, 15, 10 };
        sky(L.y0, hz, c, 5);
        disc(mid + half * 0.10f, top + 38, 23, 0x9F9F9F, 1); disc(mid + half * 0.10f - 3, top + 35, 18, 0xB86962, 1);
        cloud(mid - half * 0.60f, top + 60, 15, 0x40318D, 1); cloud(mid + half * 0.62f, top + 52, 18, 0x40318D, 1);
        ridge(fh + 2, 50, 0.020f, 33, 0x7869C4, 0x40318D, 0x9F9F9F, 1);
        const int x = (int)(mid + half * 0.55f), b = hz - 14;
        static const int8_t tw[5][3] = { {-34, 12, 34}, {-20, 28, 22}, {-8, 10, 48}, {6, 22, 26}, {24, 12, 38} };
        for (int k = 0; k < 5; k++) {
            const int tx = x + tw[k][0], w = tw[k][1], h = tw[k][2];
            rect(tx, b - h, w, h + 20, 0x000000, 1);
            for (int j = 0; j < w; j += 4) rect(tx + j, b - h - 3, 2, 3, 0x000000, 1);
            if (w < 13) { const float roof[] = { (float)tx - 2, (float)(b - h - 2), (float)tx + (float)w * 0.5f, (float)(b - h - 17), (float)(tx + w + 2), (float)(b - h - 2) }; poly(roof, 3, 0x8B3F96, 0x8B3F96, 1); }
        }
        ridge(fh + 9, 24, 0.026f, 45, 0x000000, 0x000000, 0x40318D, 1);
        rect(0, hz + 8, W, H, 0x000000, 1);
        digitize(use, 6, 80);
        for (int k = 0; k < 5; k++) for (int j = 0; j < 2; j++) vbox(x + tw[k][0] + tw[k][1] / 2 - 1, b - tw[k][2] + 6 + j * 11, 2, 4, 7);
        limit_cells(4, 8, 3, true);
        { static const uint8_t s[] = { 1, 15, 14 }; vstars(36, 81, hz - 66, s, 3); }
        break;
    }
    case M_BBC: {       /* farol em oito cores puras */
        const float lx = mid - half * 0.46f, ly = fh - 70;
        for (int y = L.y0; y < hz; y++) for (int i = 0; i < VW; i++) {          /* fachos em xadrez amarelo */
            const float dx = (float)(L.x0 + i * 2) - lx, dy = (float)y - ly;
            if (dy < 2 + fabsf(dx) * 0.012f && dy > -2 - fabsf(dx) * 0.13f && ((i + y) & 1)) dot(i, y - L.y0, (y & 3) ? 3 : 0);
        }
        static const uint8_t s[] = { 7, 6, 3 };
        vstars(34, 91, hz - 56, s, 3);
        vdisc(mid + half * 0.62f, top + 34, 13, 7); vdisc(mid + half * 0.62f + 6, top + 30, 11, 0);
        vbox(L.x0, hz, W, H, 4);
        for (int y = hz + 2; y < L.y1; y += 4) for (int k = 0; k < 9; k++) vbox(L.x0 + (int)(hashf(k + y * 3, 95) * 2 * half), y, 12, 1, 6);
        static const float cliff[][2] = { {-66,15}, {-52,-5}, {-30,-17}, {20,-17}, {38,-4}, {62,15} };
        for (int k = 0; k < 5; k++) for (int i = (int)cliff[k][0]; i < (int)cliff[k + 1][0]; i += 2) {
            const float t = ((float)i - cliff[k][0]) / (cliff[k + 1][0] - cliff[k][0]);
            const int y = (int)(fh + cliff[k][1] + (cliff[k + 1][1] - cliff[k][1]) * t), e = hz + 14;
            vbox((int)lx + i, y, 2, e - y, 2);
            if (i > 8) for (int j = y; j < e; j++) if (((i >> 1) + j) & 1) vbox((int)lx + i, j, 2, 1, 0);
        }
        for (int k = 0; k < 48; k++) { const int w = 6 + k * 5 / 48; vbox((int)lx - w, (int)ly + 7 + k, w * 2, 1, (k / 8) & 1 ? 7 : 1); }
        vbox((int)lx - 10, (int)ly + 4, 20, 3, 7);
        vbox((int)lx - 6, (int)ly - 5, 12, 9, 11);      /* a lampada pisca sozinha: cor 11 */
        vbox((int)lx - 8, (int)ly - 8, 16, 3, 1); vbox((int)lx - 4, (int)ly - 11, 8, 3, 1);
        break;
    }
    default: {          /* AMIGA: o ceu e a agua saem do copper, uma cor de 4096 por linha */
        static const uint32_t c[] = { 0x080A26, 0x1A1348, 0x4A1F6E, 0x9A3274, 0xE0605E, 0xFFAE62 }, lake[] = { 0xD8686C, 0x7E3276, 0x2C164A, 0x120C2A };
        static const uint8_t use[] = { 1, 13, 16, 17, 18, 19, 20, 21, 22, 23, 24, 29, 30 };
        raster_sky(L.y0, hz, c, 6, 4, 1);
        {
            static uint16_t keep[MAX_W];
            memcpy(keep, raster, sizeof(*raster) * (size_t)clampi(hz - L.y0, 0, MAX_W));
            raster_sky(hz, L.y1, lake, 4, 4, 1);
            memcpy(raster, keep, sizeof(*raster) * (size_t)clampi(hz - L.y0, 0, MAX_W));
        }
        rect(0, 0, W, H, 0xFF00FF, 1);
        const float sx = mid + half * 0.16f, sy = fh - 45;
        disc(sx, sy, 22, 0xFFCCAA, 1); disc(sx, sy, 20, 0xFFEE99, 1);
        for (int k = 0; k < 6; k++) rect((int)(sx - 90 + 150 * (hashf(k, 105) - 0.4f)), hz - 58 + k * 7, 40 + (int)(50 * hashf(k, 106)), 2, 0xEE7766, 1);
        ridge(fh + 1, 60, 0.013f, 112, 0x773366, 0xAA4466, 0xFFAA88, 1);
        ridge(fh + 1, 40, 0.020f, 125, 0x552255, 0x773366, 0xEE7766, 1);
        ridge(fh + 1, 20, 0.034f, 133, 0x221133, 0x442255, 0xAA4466, 1);
        rect(0, hz + 1, W, H, 0xFF00FF, 1);
        for (int k = 0; k < 120; k++) {
            const float d = hashf(k, 107), y = fh + 1 + d * d * (float)(L.y1 - hz - 3), w = 3 + d * 14, x = sx + (hashf(k, 108) - 0.5f) * (24 + d * 70);
            rect((int)(x - w * 0.5f), (int)y, (int)w, 1, d < 0.5f ? 0xFFEE99 : 0xFFAA88, 1);
        }
        const float shore = (float)L.y1 - 5;
        palm(mid - half * 0.80f, shore, 74, 1, 0x001122); palm(mid - half * 0.94f, shore + 2, 56, -1, 0x001122); palm(mid + half * 0.93f, shore, 62, -1, 0x001122);
        for (int x = L.x0; x < L.x1; x++) { const int h = 4 + (int)(4 * hills((float)x * 0.07f, 120)); rect(x, L.y1 - h, 1, h, 0x001122, 1); }
        digitize(use, 13, 26);
        { static const uint8_t s[] = { 2, 27, 2 }; vstars(60, 101, L.y0 + (hz - L.y0) / 2, s, 3); }
        break;
    }
    }
    clip_all();
    vt = was_vt; cv = was_cv; ct = was_ct;
}

/* ------------------------------------------------------------------ */
/* Medidas                                                            */
/* ------------------------------------------------------------------ */

static void logo_make(int w);
static void paint_scene(void);

static void free_buffers(void)
{
    free(fb); free(scene);
    fb = scene = cv = NULL;
    video_off();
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
    if (W < 150 || H < 140) return false;
    tiny = false;

    fb = malloc((size_t)W * (size_t)H * sizeof(*fb));
    scene = malloc((size_t)W * (size_t)H * sizeof(*scene));
    if (!fb || !scene) { free_buffers(); return false; }

    L.tall = W * 10 < H * 11;
    const int aw = L.tall ? W - 11 : W * 73 / 100;
    L.x0 = (W - aw) / 2; L.x1 = L.x0 + aw;
    if (L.tall) {               /* em pe: placar em cima, botoes embaixo */
        const int foot = clampi(H * 15 / 100, 40, 64);      /* longe dos cantos: o vidro e arredondado */
        L.y0 = 35; L.y1 = H - foot - 2;
        L.er = clampi(foot / 2 - 5, 15, 24);
        L.ex = W / 2; L.ey = H - foot / 2 - 2;
        L.bw = W / 2 - 9 - L.er; L.bh = foot - 8;
        L.lx = 5; L.rx = W - 5 - L.bw; L.by0 = H - foot + 2;
        L.ppw = 25; L.pph = 19; L.px = W - L.ppw - 7; L.pyy = 8;
    } else {                    /* deitado: placar e botoes nas laterais */
        const int side = L.x0 - 3;
        L.y0 = 3; L.y1 = H;
        L.by0 = H * 51 / 100; L.bw = side - 8; L.bh = H - L.by0 - 6;
        L.lx = 4; L.rx = W - 4 - L.bw;
        L.er = clampi(side / 2 - 5, 14, 22);
        L.ex = W - side / 2; L.ey = L.by0 - 5 - L.er;
        L.ppw = 34; L.pph = 22; L.px = side / 2 - L.ppw / 2; L.pyy = L.by0 - 31;
    }
    L.py = L.y1 - 15;
    L.cols = clampi((aw - 40) / 26, 5, 8);
    L.rows = L.cols >= 7 ? 3 : (L.cols == 6 ? 4 : 5);
    L.gx = L.gx0 = clampi((aw - 72) / (L.cols - 1), 26, 30);
    L.gy = L.gy0 = 21;
    L.fx = L.x0 + 6;
    L.fy = L.y0 + 8;
    const int room = L.py - 12 - (L.fy + (L.rows - 1) * L.gy + FOE_H);
    L.step = clampf((float)(aw - 6 - (L.cols - 1) * L.gx - FOE_W) / 7.0f, 3, 7);
    L.drop = (float)room / 10.5f;
    const float tallness = sqrtf((float)(L.y1 - L.y0) / 170.0f);
    L.speed = tallness * sqrtf(tallness);           /* campo mais alto, tiro mais rapido (potencia 0,75) */
    L.pace = L.speed * (L.tall ? 1.15f : 0.82f);
    L.wait = L.tall ? 0.64f : 1.18f;
    ship_y = (float)L.py;

    if (!video_alloc()) { free_buffers(); return false; }
    clip_all();
    logo_make(L.tall ? W - 14 : W * 54 / 100);
    paint_scene();
    return true;
}

/* ------------------------------------------------------------------ */
/* Enfeites: cacos, explosoes, textos que sobem                       */
/* ------------------------------------------------------------------ */

static void spawn_part(float x, float y, float vx, float vy, float life, int col)
{
    for (int i = 0; i < MAX_PARTS; i++)
        if (parts[i].life <= 0) {
            const part_t p = { x, y, vx, vy, life, life, (uint8_t)col };
            parts[i] = p;
            return;
        }
}
static void burst(float x, float y, int col, int n, float force)
{
    for (int k = 0; k < n; k++) {
        const float a = frnd(0, 2 * PI_F), v = frnd(0.3f, 1) * force;
        spawn_part(x, y, cosine(a) * v, sinf(a) * v - force * 0.25f, frnd(0.25f, 0.55f), col);
    }
}
static void spawn_boom(float x, float y, float size)
{
    int k = 0;
    for (int i = 0; i < MAX_BOOMS; i++) if (booms[i].life < booms[k].life) k = i;
    const boom_t b = { x, y, 1, size };
    booms[k] = b;
}
static void spawn_pop(float x, float y, const char *s, int col)
{
    int k = 0;
    for (int i = 0; i < MAX_POPS; i++) if (pops[i].life < pops[k].life) k = i;
    pops[k].x = x; pops[k].y = y; pops[k].life = 0.95f; pops[k].col = (uint8_t)col;
    snprintf(pops[k].s, sizeof(pops[k].s), "%s", s);
}
/* Uma figura se desfaz nos proprios pontos, cada um com a sua cor */
static void shatter(const nat_t *o, int pose, float x, float y, int stride, float force)
{
    if (micro == M_ZX81) { burst(x + 12, y + 8, 1, 4, force); return; }
    for (int j = stride / 2; j < o->h; j += stride)
        for (int i = 1; i < o->w; i += PW == 2 ? (stride + 1) / 2 : stride) {
            const uint8_t c = o->px[pose][j][i];
            if (c >= PX_MASK) continue;
            const float dx = ((float)i / (float)o->w - 0.5f) * 2, dy = ((float)j / (float)o->h - 0.5f) * 2;
            spawn_part(x + (float)(i * PW), y + (float)j, dx * force + frnd(-18, 18), dy * force * 0.8f - force * 0.45f + frnd(-18, 18), frnd(0.30f, 0.7f), c);
        }
}
static void update_effects(float dt)
{
    for (int i = 0; i < MAX_PARTS; i++) {
        part_t *p = &parts[i];
        if (p->life <= 0) continue;
        p->life -= dt;
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        p->vy += 170 * dt;
    }
    for (int i = 0; i < MAX_BOOMS; i++) if (booms[i].life > 0) booms[i].life -= dt * 2.6f;
    for (int i = 0; i < MAX_POPS; i++) if (pops[i].life > 0) { pops[i].life -= dt; pops[i].y -= 15 * dt; }
    if (shake_t > 0) shake_t -= dt;
    if (muzzle_t > 0) muzzle_t -= dt;
    if (ready_t > 0) ready_t -= dt;
}

/* ------------------------------------------------------------------ */
/* Regras                                                             */
/* ------------------------------------------------------------------ */

static const stage_t *cfg(void) { return &STAGES[clampi(stage, 1, MAX_STAGES) - 1]; }
static int guns(void) { return stage >= 7 ? 3 : (stage >= 4 ? 2 : 1); }     /* toda nave evolui: tiro duplo na fase 4, triplo na 7 */
static float ground(void) { return (float)L.y1; }

static void add_score(int pts)
{
    score += pts;
    if (demo || score <= sv.best) return;
    sv.best = score;
    new_best = save_dirty = true;
}
static int foes_left(void)
{
    int n = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) n += foes[i].on;
    return n;
}
static int waves(void) { return stage == BOSS_STAGE ? 1 : WAVES; }
/* Segundos por passo: quanto menos micros sobram, mais depressa eles marcham */
static float march_period(void)
{
    return (float)cfg()->step * 0.016f * (0.50f + 0.50f * (float)foes_left() / (float)(form.total > 0 ? form.total : 1));
}
/* Quanto do passo ja andou, de 0 a 1: anda rapido e espera o proximo compasso */
static float march_ease(void)
{
    const float k = clampf(form.t / fminf(march_period() * 0.6f, 0.13f), 0, 1);
    return k * k * (3 - 2 * k);
}
/* Entrada em cena: cada micro cai do alto, passa um pouco do lugar e volta */
static float drop_in(const foe_t *f)
{
    if (form.age > 1.3f || wave > 0) return 0;
    const float k = clampf((form.age - 0.10f - (float)(f->row * 2 + f->col) * 0.045f) / 0.42f, 0, 1) - 1;
    return (2.4f * k * k * k + 1.4f * k * k) * (float)(L.fy + (f->row + 1) * L.gy + 20);
}
/* Desenho da onda: reta, ondulando, ou em V que abre e fecha */
static float wave_shape(int col)
{
    if (wave == 0) return 0;
    const float side = fabsf((float)col - (float)(L.cols - 1) * 0.5f);
    return wave & 1 ? 5.0f * sinf(clock_s * 2.4f + (float)col * 0.9f) : 4.0f * ((float)(L.cols - 1) * 0.5f - side);
}
/* O lugar de um invasor na formacao (canto de cima, a esquerda) */
static void slot_pos(const foe_t *f, float *x, float *y)
{
    const float k = march_ease(), open = wave == 2 ? 1.6f * sinf(clock_s * 1.7f) : 0;
    *x = form.px + (form.x - form.px) * k + (float)(f->col * L.gx) + open * ((float)f->col - (float)(L.cols - 1) * 0.5f);
    *y = form.py + (form.y - form.py) * k + (float)(f->row * L.gy) - 2.2f * sinf(PI_F * k) + wave_shape(f->col) + drop_in(f);
}
static void foe_pos(const foe_t *f, float *x, float *y)
{
    if (f->mode != FOE_FORM) { *x = f->x; *y = f->y; return; }
    slot_pos(f, x, y);
    *x += f->ox;
}

static void kill_foe(foe_t *f, int pts)
{
    float x, y;
    char s[12];
    foe_pos(f, &x, &y);
    const bool diver = f->mode == FOE_DIVE;
    f->on = false;
    if (diver) {                        /* derrubado em pleno ataque: vale o dobro */
        pts *= 2;
        snprintf(s, sizeof s, "%d", pts);
        spawn_pop(x + FOE_W * 0.5f, y - 4, s, vd.low);
    }
    add_score(pts);
    shatter(&nat[f->type], form.pose, x, y, foes_left() > 12 && pulse.on ? 7 : 5, 62);
    spawn_boom(x + FOE_W * 0.5f, y + FOE_H * 0.5f, 15);
    if (charge < BOMB_KILLS && !pulse.on) {     /* o E recarrega com os abates da nave, nao com os dele mesmo */
        charge += diver ? 2 : 1;
        if (charge >= BOMB_KILLS) {
            charge = BOMB_KILLS;
            ready_t = 1;
            spawn_pop(ship_x, ship_y - 20, "E PRONTO!", vd.low);
            SFX({WV_PULSE, 46, 880, 880, 70, 60}, {WV_PULSE, 46, 1319, 1319, 130, 130});
            buzz(LAP_HAPTIC_CLICK);
        }
    }
}
static void hit_foe(foe_t *f, int n)
{
    f->hp -= n;
    f->hit = 0.14f;
    if (f->hp > 0) {
        SFX({WV_SQUARE, 26, 1500, 1180, 38, 0});
        return;
    }
    kill_foe(f, (pulse.on ? 100 : 50) * stage);
    static const uint16_t tone[3] = { 640, 520, 420 };          /* cada fileira explode num tom */
    const uint16_t hz1 = tone[f->type];
    const note_t n2[2] = { {WV_NOISE, 58, 4200, 500, 150, 0}, {WV_SQUARE, 40, hz1, (uint16_t)(hz1 / 5), 130, 0} };
    play(n2, 2);
}

static void hurt_boss(int n)
{
    if (!boss.on || boss.hp <= 0) return;
    const int was = boss.hp;
    boss.hp -= n;
    boss.hit = 0.09f;
    add_score(5 * n);
    if (boss.hp > 0) {
        if (was > BOSS_HP / 2 && boss.hp <= BOSS_HP / 2) {      /* na metade da vida ele racha e se zanga */
            boss.glitch = 0.5f;
            shake_t = 0.35f;
            for (int k = 0; k < 5; k++) spawn_boom(boss.x + frnd(10, BSW - 10), boss.y + frnd(6, BSH - 10), frnd(14, 24));
            burst(boss.x + BSW * 0.5f, boss.y + 20, vd.fire, 24, 150);
            SFX({WV_NOISE, 90, 5200, 300, 420, 0}, {WV_SAW, 60, 500, 60, 500, 0});
            buzz(LAP_HAPTIC_ALERT);
        }
        return;
    }
    boss.hp = 0;
    state = STATE_DYING;
    state_t = 0;
    memset(bits, 0, sizeof bits);
    for (int i = 0; i < MAX_ENEMIES; i++) if (foes[i].on) kill_foe(&foes[i], 500);
    add_score(2500);
    music_stop();
    SFX({WV_NOISE, 100, 5200, 200, 900, 0}, {WV_SAW, 80, 260, 40, 1100, 0});
    buzz(LAP_HAPTIC_ALERT);
}

static void fire_bit(float x, float y, float vx, float vy)
{
    for (int i = 0; i < MAX_EBULLETS; i++)
        if (!bits[i].on) { const bit_t b = { true, (uint8_t)(rnd() >> 9 & 1), x, y, vx, vy, ship_x }; bits[i] = b; return; }
}
static void fire_ray(float x, float y)
{
    for (int i = 0; i < MAX_PBULLETS; i++)
        if (!rays[i].on) { const ray_t r = { true, x, y }; rays[i] = r; return; }
}

/* O especial: um anel sai da nave, apaga os tiros e atinge tudo por onde passa */
static void fire_pulse(void)
{
    if (state != STATE_PLAYING || charge < BOMB_KILLS || gone_t > 0) {
        if (state == STATE_PLAYING && charge < BOMB_KILLS) SFX({WV_SQUARE, 26, 180, 140, 70, 0});
        return;
    }
    charge = 0;
    pulse.on = true; pulse.struck = false;
    pulse.x = ship_x; pulse.y = ship_y - 6; pulse.r = 4;
    vflash = 2;
    shake_t = 0.25f;
    SFX({WV_SAW, 60, 160, 1500, 260, 0}, {WV_NOISE, 60, 700, 6500, 420, 40}, {WV_SINE, 80, 120, 40, 420, 0});
    buzz(LAP_HAPTIC_CONFIRM);
}
static void update_pulse(float dt)
{
    if (!pulse.on) return;
    const float was = pulse.r;
    pulse.r += 430 * L.speed * dt;
    for (int i = 0; i < MAX_EBULLETS; i++) {
        bit_t *b = &bits[i];
        if (b->on && hypotf(b->x - pulse.x, b->y - pulse.y) < pulse.r) { b->on = false; burst(b->x, b->y, vd.bit, 2, 40); }
    }
    for (int i = 0; i < MAX_ENEMIES; i++) {
        foe_t *f = &foes[i];
        if (!f->on) continue;
        float x, y;
        foe_pos(f, &x, &y);
        const float d = hypotf(x + FOE_W * 0.5f - pulse.x, y + FOE_H * 0.5f - pulse.y);
        if (d >= was && d < pulse.r) hit_foe(f, 2);
    }
    if (boss.on && !pulse.struck && pulse.r > pulse.y - boss.y - BSH * 0.6f) {
        pulse.struck = true;
        boss.glitch = 0.35f;
        hurt_boss(BOSS_HP / 6);
    }
    if (pulse.r > hypotf((float)W, (float)H)) pulse.on = false;
}

/* ---- a nave ---- */

static void move_ship(float dt, float dir, float drag, bool digital)
{
    static float hold;
    const float vmax = (float)(L.x1 - L.x0) * 0.78f, was = ship_x, edge = 14;
    if (gone_t > 0) dir = drag = 0;
    /* botao: comeca devagar (ajuste fino) e pega velocidade em um quinto de segundo */
    hold = dir != 0 && digital ? fminf(hold + dt * 5, 1) : 0;
    ship_x += dir * vmax * (digital ? 0.42f + 0.58f * hold : 1.1f) * dt + drag;
    ship_x = clampf(ship_x, (float)L.x0 + edge, (float)L.x1 - edge);
    ship_v = dt > 0 ? (ship_x - was) / dt : 0;
    lean += (clampf(ship_v / 130, -1, 1) - lean) * fminf(1, dt * 12);
}
static void ai_relief(void);
static void lose_ship(void)
{
    lives--;
    if (charge < BOMB_KILLS) charge = 0;        /* a contagem do E recomeca; um E ja cheio continua seu */
    gone_t = 0.85f;
    safe_t = 2.3f;
    shake_t = 0.35f;
    ai_relief();
    burst(ship_x, ship_y, vd.hot, 14, 120);
    burst(ship_x, ship_y, vd.fire, 14, 90);
    spawn_boom(ship_x, ship_y, 26);
    SFX({WV_NOISE, 95, 5200, 260, 620, 0}, {WV_SAW, 70, 520, 60, 620, 0});
    buzz(LAP_HAPTIC_WARN);
}
static void update_rays(float dt)
{
    if (state == STATE_PLAYING && gone_t <= 0) {
        fire_t -= dt;
        if (fire_t <= 0) {                                      /* tiro automatico */
            const int n = guns();
            fire_t = fmaxf(fire_t, -0.02f) + 0.200f - 0.007f * (float)(stage - 1);
            muzzle_t = 0.06f;
            if (n != 2) fire_ray(ship_x, ship_y - 11);
            if (n >= 2) { fire_ray(ship_x - 8.5f, ship_y - 4); fire_ray(ship_x + 8.5f, ship_y - 4); }
            SFX({WV_PULSE, 7, 1700, 620, 50, 0});
        }
    }
    for (int i = 0; i < MAX_PBULLETS; i++) {
        ray_t *r = &rays[i];
        if (!r->on) continue;
        r->y -= 250 * L.speed * dt;
        if (r->y < (float)L.y0 - 6) { r->on = false; continue; }
        for (int e = 0; e < MAX_ENEMIES && r->on; e++) {
            float x, y;
            if (!foes[e].on) continue;
            foe_pos(&foes[e], &x, &y);
            if (r->x < x || r->x > x + FOE_W || r->y > y + FOE_H || r->y < y - 3) continue;
            r->on = false;
            burst(r->x, r->y, vd.shot, 2, 50);
            hit_foe(&foes[e], 1);
        }
        if (r->on && boss.on && boss.hp > 0) {
            const float bx = r->x - boss.x, by = r->y - boss.y;
            const float under = bx > 30 && bx < 96 ? 8 : (bx > 8 && bx < 118 ? 20 : 40);       /* a cabeca e mais alta que os ombros */
            if (bx > 3 && bx < BSW - 3 && by < BSH - 4 && by > under) {
                r->on = false;
                burst(r->x, r->y, vd.fire, 2, 60);
                hurt_boss(1);
                if ((boss.hp & 7) == 0) SFX({WV_NOISE, 34, 2600, 900, 60, 0}, {WV_SQUARE, 26, 240, 150, 70, 0});
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* A inteligencia dos invasores                                       */
/*                                                                    */
/* Ela observa quem joga: por onde a nave costuma ficar, para que     */
/* lado foge de um tiro e se a partida vai bem ou mal. Com isso       */
/* escolhe quem atira, onde mirar, quem sai da formacao num rasante   */
/* e quando apertar ou dar um respiro.                                */
/* ------------------------------------------------------------------ */

#define HABITS 12
static struct {
    float habit[HABITS];        /* tempo da nave em cada pedaco da arena; o passado distante pesa menos */
    float juke;                 /* para que lado ela costuma desviar, de -1 a 1 */
    float heat;                 /* pressao, de 0 a 1: sobe enquanto o jogador vai bem */
    float next;                 /* espera ate o proximo ataque */
} ai;

static float ai_skill(void) { return clampf((float)cfg()->aim * 0.01f * (0.75f + 0.45f * ai.heat), 0, 1); }
static void ai_reset(void) { memset(&ai, 0, sizeof ai); ai.heat = 0.35f; }
static void ai_relief(void) { ai.heat = fmaxf(0, ai.heat - 0.30f); ai.next = fmaxf(ai.next, 1.6f); }        /* perdeu uma nave: um respiro */
static void ai_watch(float dt)
{
    const int at = clampi((int)((ship_x - (float)L.x0) * HABITS / (float)(L.x1 - L.x0)), 0, HABITS - 1);
    for (int i = 0; i < HABITS; i++) ai.habit[i] *= 1 - 0.06f * dt;
    ai.habit[at] += dt;
    if (gone_t <= 0) ai.heat = fminf(1, ai.heat + 0.014f * dt);
}
/* O pedaco da arena onde a nave mais fica */
static float ai_haunt(void)
{
    int k = 0;
    for (int i = 1; i < HABITS; i++) if (ai.habit[i] > ai.habit[k]) k = i;
    return (float)L.x0 + ((float)k + 0.5f) * (float)(L.x1 - L.x0) / HABITS;
}
/* Onde a nave deve estar daqui a t segundos: soma o rumo dela e o lado para onde costuma fugir */
static float ai_guess(float t)
{
    const float s = ai_skill(), far = (float)(L.x1 - L.x0) * 0.34f;
    const float x = ship_x + clampf(ship_v * t * 0.8f, -far, far) * s + ai.juke * 13 * s * fminf(t, 1) + frnd(-1, 1) * (25 - 19 * s);
    return clampf(x, (float)L.x0 + 14, (float)L.x1 - 14);
}
/* Atira do ponto (x, y) na velocidade v; to = lugar do chao que quer acertar */
static void ai_shoot(float x, float y, float v, float to)
{
    const float t = (ship_y - y) / v, lim = v * (0.18f + 0.55f * ai_skill());
    if (t < 0.32f) return;                      /* perto demais: ninguem conseguiria desviar */
    fire_bit(x, y, clampf((to - x) / t, -lim, lim), v);
}
static float shot_speed(void) { return (float)cfg()->shot * L.pace * (0.90f + 0.16f * ai.heat); }

static void update_bits(float dt)
{
    for (int i = 0; i < MAX_EBULLETS; i++) {
        bit_t *b = &bits[i];
        if (!b->on) continue;
        const float was = b->y;
        b->x += b->vx * dt;
        b->y += b->vy * dt;
        if (was < ship_y && b->y >= ship_y && gone_t <= 0 && fabsf(ship_x - b->from) > 6)       /* aprende para que lado a nave fugiu */
            ai.juke += ((ship_x > b->from ? 1.0f : -1.0f) - ai.juke) * 0.12f;
        if (b->y > ground() + 5 || b->x < (float)L.x0 - 4 || b->x > (float)L.x1 + 4) { b->on = false; continue; }
        if (gone_t > 0 || safe_t > 0) continue;
        if (fabsf(b->x - ship_x) < 6.5f && fabsf(b->y - ship_y) < 7) { b->on = false; lose_ship(); }     /* raspar na asa nao conta */
    }
}

/* ---- voo: um invasor fora da formacao vira aos poucos para o alvo, como um aviao ---- */

static void fly(foe_t *f, float tx, float ty, float v, float turn, float dt)
{
    float d = atan2f(ty - f->y, tx - f->x) - f->ang;
    while (d > PI_F) d -= 2 * PI_F;
    while (d < -PI_F) d += 2 * PI_F;
    f->ang += clampf(d, -turn * dt, turn * dt);
    f->v += clampf(v - f->v, -420 * dt, 420 * dt);
    f->x += cosine(f->ang) * f->v * dt;
    f->y += sinf(f->ang) * f->v * dt;
}
static void ai_launch(foe_t *f, int plan, int side, float wait)
{
    float x, y;
    foe_pos(f, &x, &y);
    f->x = x; f->y = y;
    f->mode = FOE_DIVE; f->plan = (uint8_t)plan; f->leg = 0; f->side = (int8_t)side;
    /* sai da formacao numa volta para fora; colado na parede, para dentro, para a volta aparecer inteira */
    f->ox = side < 0 ? (x < (float)L.x0 + 40 ? 1 : -1) : (x + FOE_W > (float)L.x1 - 40 ? -1 : 1);
    f->ang = f->ox < 0 ? -2.2f : -0.94f;
    f->v = 70; f->t = -wait; f->ow = 0;
    f->shot = 0.55f + frnd(0, 0.3f);
}
/* Escolhe quem ataca e com que plano */
static void ai_attack(float dt)
{
    int divers = 0, ready = 0, lo = 99, hi = -1;
    for (int i = 0; i < MAX_ENEMIES; i++) if (foes[i].on) {
        divers += foes[i].mode == FOE_DIVE;
        if (foes[i].mode != FOE_FORM) continue;
        ready++;
        if (foes[i].col < lo) lo = foes[i].col;
        if (foes[i].col > hi) hi = foes[i].col;
    }
    ai.next -= dt;
    if (!ready || form.age < 1.8f || gone_t > 0 || safe_t > 1.0f || pulse.on || ai.next > 0) return;
    const int wing = cfg()->wing + (ai.heat > 0.85f);
    if (divers >= wing) return;
    ai.next = (float)cfg()->dive * 0.1f * L.wait * (1.30f - 0.65f * ai.heat) * frnd(0.8f, 1.2f);
    if (foes_left() <= 4) ai.next *= 0.5f;      /* os ultimos nao tem nada a perder */

    const int luck = irnd(100);
    if (stage >= 3 && wing - divers >= 2 && ready >= 2 && luck < 28) {          /* pinca: um de cada lado ao mesmo tempo */
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < MAX_ENEMIES; i++) if (foes[i].on && foes[i].mode == FOE_FORM && foes[i].col == (s < 0 ? lo : hi)) { ai_launch(&foes[i], stage >= 6 && irnd(2) ? PLAN_DIVE : PLAN_SWOOP, s, 0); break; }
        SFX({WV_PULSE, 30, 500, 1100, 160, 0}, {WV_PULSE, 30, 1100, 420, 300, 160});
        return;
    }
    /* o lider: de uma ponta, ou de cima do lugar onde a nave mais fica */
    const float want = irnd(100) < cfg()->aim ? ai_haunt() : (irnd(2) ? (float)L.x0 : (float)L.x1);
    int lead = -1;
    float best = 1e9f;
    for (int i = 0; i < MAX_ENEMIES; i++) if (foes[i].on && foes[i].mode == FOE_FORM) {
        float x, y;
        foe_pos(&foes[i], &x, &y);
        const float d = fabsf(x + 12 - want) - y * 0.35f + frnd(0, 14);
        if (d < best) { best = d; lead = i; }
    }
    if (lead < 0) return;
    float x, y;
    foe_pos(&foes[lead], &x, &y);
    const int side = x + 12 < (float)(L.x0 + L.x1) * 0.5f ? -1 : 1;
    const int deck[4] = { PLAN_SWOOP, PLAN_DIVE, stage >= 4 ? PLAN_WEAVE : PLAN_SWOOP, stage >= 7 ? PLAN_CHASE : PLAN_DIVE };
    const int plan = deck[irnd(4)];
    ai_launch(&foes[lead], plan, side, 0);
    if (stage >= 5 && luck > 62) {              /* escolta: os vizinhos vao atras, em fila */
        int n = wing - divers - 1;
        for (int i = 0; i < MAX_ENEMIES && n > 0; i++)
            if (foes[i].on && foes[i].mode == FOE_FORM && abs(foes[i].col - foes[lead].col) <= 1 && abs(foes[i].row - foes[lead].row) <= 1) ai_launch(&foes[i], plan, side, 0.22f * (float)(wing - divers - n--));
    }
    SFX({WV_PULSE, 26, 900, 1500, 90, 0}, {WV_PULSE, 26, 1500, 380, 330, 90});
}
static void go_home(foe_t *f)                   /* saiu da arena: volta por cima e procura o lugar dele */
{
    if (f->stray) { f->on = false; return; }
    float x, y;
    slot_pos(f, &x, &y);
    f->mode = FOE_BACK; f->t = 0; f->leg = 0;
    f->x = clampf(x + frnd(-40, 40), (float)L.x0, (float)L.x1 - FOE_W); f->y = (float)L.y0 - FOE_H - 8;
    f->ang = PI_F * 0.5f; f->v = 90;
}
static void update_flight(foe_t *f, float dt)
{
    const float k = L.pace, mid = f->x + FOE_W * 0.5f, low = (float)L.y1;
    const float vmax = (96 + 7.0f * (float)stage) * k * (0.92f + 0.16f * ai.heat);
    if ((f->t += dt) < 0) { if (f->mode == FOE_DIVE) { float x, y; slot_pos(f, &x, &y); f->x = x; f->y = y; } return; }
    if (f->mode == FOE_BACK) {
        float x, y;
        slot_pos(f, &x, &y);
        if (fabsf(x - f->x) + fabsf(y - f->y) < 30 || f->t > 4.5f) {       /* perto do lugar: encaixa sem dar voltas */
            f->x += (x - f->x) * fminf(1, dt * 11); f->y += (y - f->y) * fminf(1, dt * 11);
            if (fabsf(x - f->x) + fabsf(y - f->y) < 3) { f->mode = FOE_FORM; f->ox = f->ow = 0; }
        } else fly(f, x, y, 150 * k, 5.2f, dt);
        return;
    }
    if (f->leg == 0) {                          /* a volta de saida */
        fly(f, f->x + f->ox * 60, f->y + (f->t < 0.18f ? -70.0f : 40.0f), 100 * k, 7.5f, dt);      /* aqui, ox guarda o lado da volta */
        if (f->t > 0.45f) { f->leg = 1; f->t = 0; }
        return;
    }
    f->shot -= dt;
    switch (f->plan) {
    case PLAN_SWOOP: {                          /* rasante: desce pela lateral e cruza a arena largando tiros */
        const float level = ship_y - 60 * (L.tall ? 1.25f : 1.0f) - FOE_H * 0.5f, edge = f->side < 0 ? (float)L.x0 + 10 : (float)L.x1 - 10 - FOE_W;
        if (f->leg == 1) {
            fly(f, edge, level - 6, vmax, 4.6f, dt);
            if (f->y > level - 24 || f->t > 2.2f) { f->leg = 2; f->t = 0; }
        } else {
            const float to = f->side < 0 ? (float)L.x1 + 60 : (float)L.x0 - 60 - FOE_W;
            fly(f, to, level + 7 * sinf(f->t * 6), vmax * 1.12f, 5.0f, dt);
            const float drop = (ship_y - f->y - FOE_H) / (shot_speed() * 1.1f), lead = ship_x + ship_v * drop * 0.6f * ai_skill();
            if (f->shot <= 0 && fabsf(mid + cosine(f->ang) * f->v * drop * 0.35f - lead) < 34) {
                f->shot = 0.62f - 0.026f * (float)stage;
                fire_bit(mid, f->y + FOE_H, cosine(f->ang) * f->v * 0.35f, shot_speed() * 1.1f);
                SFX({WV_TRI, 18, 1100, 420, 70, 0});
            }
            if (mid < (float)L.x0 - 14 || mid > (float)L.x1 + 14) go_home(f);
        }
        break;
    }
    case PLAN_WEAVE: {                          /* zigue-zague: desce fugindo dos tiros da nave */
        float push = 0;
        for (int i = 0; i < MAX_PBULLETS; i++) if (rays[i].on && rays[i].y > f->y && rays[i].y < f->y + 70 && fabsf(rays[i].x - mid) < 20) push += rays[i].x > mid ? -1.0f : 1.0f;
        fly(f, clampf(ship_x + 52 * sinf(f->t * 4.4f + (float)f->col), (float)L.x0, (float)L.x1) - 12 + clampf(push, -2, 2) * 34, f->y + 62, vmax * 0.92f, 6.0f, dt);
        break;
    }
    case PLAN_CHASE:                            /* perseguicao: cola na nave ate a altura dela */
        if (f->y < ship_y - 34 && gone_t <= 0) fly(f, ship_x - 12, ship_y, vmax * 1.05f, 2.3f + 0.05f * (float)stage, dt);
        else fly(f, f->x + cosine(f->ang) * 60, f->y + 60, vmax * 1.05f, 1.0f, dt);
        break;
    default:                                    /* mergulho: mira uma vez e desce */
        if (f->leg == 1) { f->leg = 2; f->ox = ai_guess(clampf((ship_y - f->y) / vmax, 0, 1.4f)); }    /* em voo, ox guarda o ponto escolhido */
        fly(f, f->ox - 12, f->y < ship_y - 50 ? ship_y : f->y + 60, vmax, 3.4f, dt);
        break;
    }
    if (f->plan != PLAN_SWOOP) {
        const float deep = (f->y - (float)L.y0) / (ship_y - (float)L.y0);
        if (f->shot <= 0 && deep > 0.12f && deep < 0.66f && gone_t <= 0 && f->plan != PLAN_CHASE) {
            f->shot = 0.75f - 0.035f * (float)stage;
            ai_shoot(mid, f->y + FOE_H, shot_speed() * 1.12f, ai_guess((ship_y - f->y) / (shot_speed() * 1.12f)));
            SFX({WV_TRI, 18, 1000, 380, 80, 0});
        }
        if (f->y > low + 8 || mid < (float)L.x0 - 40 || mid > (float)L.x1 + 40) go_home(f);
    }
}
/* Esquiva: quem esta na mira de um tiro da nave da um passo para o lado */
static void ai_duck(foe_t *f, float dt)
{
    f->ox += (f->ow - f->ox) * fminf(1, dt * 13);
    if ((f->duck -= dt) > 0) return;
    f->ow = 0;
    if (!cfg()->duck || form.age < 1.6f) return;
    float x, y;
    foe_pos(f, &x, &y);
    for (int i = 0; i < MAX_PBULLETS; i++) {
        if (!rays[i].on || rays[i].y < y + FOE_H + 8 || rays[i].y > y + FOE_H + 46 || fabsf(rays[i].x - x - 12) > 12) continue;
        if (irnd(100) < cfg()->duck) {
            const float to = rays[i].x > x + 12 ? -16.0f : 16.0f;
            f->ow = x + to < (float)L.x0 + 2 || x + to + FOE_W > (float)L.x1 - 2 ? -to : to;
            f->duck = 0.42f;
        } else f->duck = 0.55f;
        return;
    }
}

/* ---- a formacao ---- */

static void march_sound(void)
{
    static uint8_t beat;
    static const uint16_t tone[4] = { 110, 98, 87, 98 };
    beat = (uint8_t)((beat + 1) & 3);
    zx_beat++;                                 /* no ZX81, a marcha e a musica */
    if (sv.sound == 2) return;                 /* com musica, ela ja marca a marcha */
    const note_t n = { WV_TRI, 62, tone[beat], (uint16_t)(tone[beat] * 7 / 10), 90, 0 };
    play(&n, 1);
}
/* A formacao atira: o invasor mais baixo de uma coluna, de preferencia a que esta na frente da nave */
static void form_fire(float dt)
{
    form.fire -= dt;
    if (form.fire > 0 || pulse.on || gone_t > 0) return;
    form.fire = (float)cfg()->fire * 0.1f * L.wait * (1.18f - 0.42f * ai.heat) * frnd(0.75f, 1.25f);
    const float v = shot_speed(), aim = ai_guess((ship_y - 60) / v);
    int pick_ = -1, seen = 0;
    float best = 1e9f;
    const bool smart = irnd(100) < cfg()->aim;
    for (int c = 0; c < L.cols; c++) {
        int low = -1;
        for (int i = 0; i < MAX_ENEMIES; i++) if (foes[i].on && foes[i].mode == FOE_FORM && foes[i].col == c && (low < 0 || foes[i].row > foes[low].row)) low = i;
        if (low < 0) continue;
        float x, y;
        foe_pos(&foes[low], &x, &y);
        const float d = fabsf(x + 12 - aim) + frnd(0, 20);
        if (smart ? d < best : irnd(++seen) == 0) { best = d; pick_ = low; }
    }
    if (pick_ < 0) return;
    float x, y;
    foe_pos(&foes[pick_], &x, &y);
    if (form.volley == 0 && stage >= 4 && irnd(100) < 8 + 2 * stage) form.volley = 3;       /* barragem: tres seguidos, o segundo e o terceiro fechando os lados */
    if (form.volley > 0) {
        static const int8_t at[4] = { 0, 30, -30, 0 };
        ai_shoot(x + 12, y + FOE_H, v, ship_x + (float)at[form.volley]);
        if (--form.volley > 0) form.fire = 0.20f;
    } else ai_shoot(x + 12, y + FOE_H, v, aim);
    foes[pick_].hit = fmaxf(foes[pick_].hit, 0.05f);
    SFX({WV_TRI, 18, 900, 320, 80, 0});
}
static void update_form(float dt)
{
    for (int i = 0; i < MAX_ENEMIES; i++) if (foes[i].on) { if (foes[i].mode == FOE_FORM) ai_duck(&foes[i], dt); else update_flight(&foes[i], dt); }
    if (form.age < (wave ? 1.9f : 1.15f)) return;       /* a onda ainda esta entrando */
    form.t += dt;
    if (form.t >= march_period()) {
        form.t -= march_period();
        int lo = 99, hi = -1;
        for (int i = 0; i < MAX_ENEMIES; i++) if (foes[i].on) { if (foes[i].col < lo) lo = foes[i].col; if (foes[i].col > hi) hi = foes[i].col; }
        if (hi < 0) return;
        form.px = form.x; form.py = form.y;
        const float nx = form.x + (float)form.dir * L.step;
        if (nx + (float)(lo * L.gx) < (float)L.x0 + 1 || nx + (float)(hi * L.gx + FOE_W) > (float)L.x1 - 1) {
            form.dir = -form.dir;
            form.y += L.drop;
        } else {
            form.x = nx;
            if (irnd(1000) < 14 * stage) form.dir = -form.dir;          /* finta: volta antes da parede */
        }
        form.pose ^= 1;
        march_sound();
    }
    ai_attack(dt);
    form_fire(dt);
}

/* ---- o chefe ---- */

static float boss_home(void) { return (float)L.y0 + 13; }
/* Os ombros do chefe soltam ajudantes, que ja saem em ataque */
static void boss_minion(int side)
{
    int out = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) out += foes[i].on;
    if (out >= 4) return;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (foes[i].on) continue;
        foe_t *f = &foes[i];
        memset(f, 0, sizeof *f);
        f->on = f->stray = true; f->type = (uint8_t)(irnd(2) ? 1 : 2); f->hp = f->max = 2;
        f->x = boss.x + (side < 0 ? 7.0f : 95.0f); f->y = boss.y + 24; f->ox = (float)side;
        f->mode = FOE_DIVE; f->side = (int8_t)side; f->plan = (uint8_t)(irnd(3) ? PLAN_SWOOP : PLAN_WEAVE);
        f->ang = side < 0 ? 2.6f : 0.5f; f->v = 60; f->shot = 0.7f;
        return;
    }
}
static void update_boss(float dt)
{
    const float rage = 1 - (float)boss.hp / BOSS_HP;
    boss.ph += dt * (1.4f + 1.4f * rage);
    if (boss.hit > 0) boss.hit -= dt;
    if (boss.glitch > 0) boss.glitch -= dt;
    boss.mouth = fmaxf(0, boss.mouth - dt * 4);
    for (int i = 0; i < MAX_ENEMIES; i++) if (foes[i].on) update_flight(&foes[i], dt);
    if (state != STATE_PLAYING) return;
    boss.x += boss.dir * (48 + 46 * rage) * dt;
    const float lo = (float)L.x0 + (L.tall ? 3 : 14), hi = (float)L.x1 - (L.tall ? 3 : 14) - BSW;
    if (boss.x < lo) { boss.x = lo; boss.dir = 1; }
    if (boss.x > hi) { boss.x = hi; boss.dir = -1; }
    boss.y = boss_home() + 3 * sinf(boss.ph * 1.3f);
    if (rage > 0.5f && irnd(14) == 0) spawn_boom(boss.x + frnd(10, BSW - 10), boss.y + frnd(6, 40), 8);
    if (boss.rain > 0 && (form.fire -= dt) <= 0) {        /* rajada alternada dos ombros, que persegue a nave */
        boss.rain--;
        form.fire = 0.16f;
        ai_shoot(boss.x + (boss.rain & 1 ? 19 : 107), boss.y + 36, (ship_y - boss.y - 36) / 1.25f, ship_x);
        SFX({WV_TRI, 28, 1000, 360, 70, 0});
    }
    ai.next -= dt;
    if (ai.next <= 0 && gone_t <= 0) {
        ai.next = (5.2f - 2.0f * rage) * L.wait;
        const int s = irnd(2) ? 1 : -1;
        boss_minion(s);
        if (rage > 0.5f) boss_minion(-s);
        SFX({WV_PULSE, 26, 900, 1500, 90, 0}, {WV_PULSE, 26, 1500, 380, 330, 90});
    }
    boss.shot -= dt;
    if (boss.shot < 0.22f) boss.mouth = fmaxf(boss.mouth, 1 - fmaxf(boss.shot, 0) / 0.22f);
    if (boss.shot > 0 || pulse.on) return;
    boss.shot = (1.65f - 0.35f * rage + frnd(0, 0.15f)) * L.wait;
    const float y = boss.y + 36, v = (ship_y - y) / 1.60f, mx = boss.x + BSW * 0.5f;      /* o tiro leva o mesmo tempo para descer em qualquer tela */
    boss.turn++;
    if (rage > 0.66f && boss.turn % 3 == 2) { boss.rain = 5; form.fire = 0; boss.shot += 0.6f; }       /* zangado: rajada */
    else if (rage > 0.33f && boss.turn & 1)     /* leque de cinco pela boca */
        for (int k = -2; k <= 2; k++) fire_bit(mx + (float)k * 4, boss.y + 26, (float)k * 29, v);
    else {                                      /* tres canhoes; o do meio mira onde a nave vai estar */
        fire_bit(boss.x + 19, y, 0, v);
        fire_bit(mx, boss.y + 26, clampf((ai_guess(1.6f) - mx) / (ship_y - y) * v, -52, 52), v);
        fire_bit(boss.x + 107, y, 0, v);
    }
    SFX({WV_SAW, 44, 300, 130, 130, 0}, {WV_TRI, 30, 900, 320, 90, 0});
}
/* Trombada: um invasor em voo derruba a nave, e cai junto */
static void crash_check(void)
{
    if (gone_t > 0 || safe_t > 0) return;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        foe_t *f = &foes[i];
        if (!f->on || f->mode == FOE_FORM || fabsf(f->x + 12 - ship_x) > 16 || fabsf(f->y + 9 - ship_y) > 13) continue;
        kill_foe(f, 50 * stage);
        lose_ship();
        return;
    }
}

/* ---- passagem de estados ---- */

static void clear_effects(void)
{
    memset(parts, 0, sizeof parts); memset(booms, 0, sizeof booms); memset(pops, 0, sizeof pops);
    shake_t = muzzle_t = ready_t = 0;
    vflash = 0;
}
static void set_state(int s) { state = s; state_t = 0; }

/* Poe em cena uma onda da fase: na ultima fase vem uma menor, antes do chefe.
   A primeira cai do alto; as outras entram voando em fila, pelos lados. */
static void load_wave(int n)
{
    const stage_t *s = cfg();
    const bool mini = stage == BOSS_STAGE;
    const int nrows = mini ? (L.rows + 1) / 2 : L.rows;
    wave = n;
    memset(foes, 0, sizeof foes);
    form.x = form.px = (float)L.fx + (float)((L.x1 - L.x0) - 12 - (L.cols - 1) * L.gx - FOE_W) * 0.5f;
    form.y = form.py = (float)L.fy;
    form.dir = irnd(2) ? 1 : -1; form.pose = 0; form.t = form.age = 0; form.fire = 0.5f; form.volley = 0;
    form.total = nrows * L.cols;
    ai.next = 1.2f;
    for (int r = 0; r < nrows; r++)
        for (int c = 0; c < L.cols; c++) {
            foe_t *f = &foes[r * L.cols + c];
            f->on = true; f->row = (uint8_t)r; f->col = (uint8_t)c;
            f->type = (uint8_t)(mini ? r * 3 / nrows : r * 3 / L.rows);
            f->hp = f->max = mini ? 2 : s->hp;
            if (n == 0) continue;
            const int side = (n == 1 ? r : c * 2 / L.cols) & 1 ? 1 : -1, order = side < 0 ? L.cols - 1 - c : c;
            f->mode = FOE_BACK; f->side = (int8_t)side;
            f->x = side < 0 ? (float)L.x0 - FOE_W - 6 : (float)L.x1 + 6;
            f->y = (float)L.y0 + (float)(L.y1 - L.y0) * (0.50f - 0.06f * (float)r);
            f->ang = side < 0 ? -0.35f : PI_F + 0.35f; f->v = 150;
            f->t = -0.10f * (float)order - 0.16f * (float)r;
        }
}
/* Veste a arena para a fase: circuito de video, invasores, chefe e paisagem */
static void dress_stage(void)
{
    if (visiting()) bake_guest(hull);
    video_on(stage);
    L.gx = micro == M_ZX81 ? 28 : L.gx0;
    L.gy = micro == M_ZX81 ? 20 : L.gy0;
    bake_natives(stage);
    if (stage == BOSS_STAGE) bake_boss();
    paint_machine(stage);
    paint_scene();
}
static void load_stage(int st)
{
    stage = clampi(st, 1, MAX_STAGES);
    memset(rays, 0, sizeof rays); memset(bits, 0, sizeof bits);
    memset(&boss, 0, sizeof boss); memset(&pulse, 0, sizeof pulse);
    set_state(STATE_READY);
    dress_stage();
    load_wave(0);
    gone_t = safe_t = fire_t = next_t = 0;
    ship_y = (float)L.py;
    clear_effects();
    if (demo) return;
    if (!hull) start_stage = stage;
    music_start(stage, true);
    lap_hold_rotation(true);
}
static void start_match(int st)
{
    score = 0;
    lives = START_LIVES;
    charge = BOMB_KILLS;
    paused = new_best = invaded = false;
    ship_x = (float)(L.x0 + L.x1) * 0.5f;
    ai_reset();
    load_stage(st);
}
static void bake_title(void)            /* um micro de cada geracao para o desfile */
{
    static const uint8_t art[MAX_STAGES] = { MC_TV, MC_GABINETE, MC_JOYSTICK, MC_DISCO5, MC_FITA, MC_CARTUCHO, MC_MONITOR, MC_TECLADO, MC_DISCO5, MC_MOUSE };
    for (int g = 0; g < MAX_STAGES; g++)
        for (int p = 0; p < 2; p++) bake(&spr[g * 2 + p], art[g], &STAGES[g], p, false);
}
static void to_title(void)
{
    set_state(STATE_TITLE);
    paused = demo = false;
    hull = 0;
    clear_effects();
    memset(&boss, 0, sizeof boss);
    lap_hold_rotation(false);
    if (fb) { bake_title(); paint_scene(); }
    music_start(0, false);
}
static void to_hangar(void)
{
    to_title();
    set_state(STATE_HANGAR);
    if (fb) { bake_fleet(); paint_scene(); }
}
/* Fase vencida: na colecao, fica marcada na nave da partida; quem vence as 10 libera a proxima */
static void stage_won(void)
{
    won_ship = 0;
    if (demo || !hull) return;
    const int had = fleet_size();
    sv.done[hull - 1] |= (uint16_t)(1u << (stage - 1));
    if (fleet_size() > had) sv.pick = (uint8_t)(won_ship = fleet_size());
    save_dirty = true;
}
static void end_match(bool win)
{
    set_state(win ? STATE_VICTORY : STATE_GAMEOVER);
    if (demo) { to_title(); return; }
    music_stop();
    if (win) SFX({WV_PULSE, 60, 523, 523, 110, 0}, {WV_PULSE, 60, 659, 659, 110, 110}, {WV_PULSE, 60, 784, 784, 110, 220},
                 {WV_PULSE, 60, 1047, 1047, 420, 330}, {WV_TRI, 60, 1319, 1319, 420, 330});
    if (win && won_ship) SFX({WV_PULSE, 50, 1568, 1568, 80, 1000}, {WV_PULSE, 50, 2093, 2093, 80, 1090}, {WV_PULSE, 50, 2637, 2637, 320, 1180});
    if (!win) SFX({WV_TRI, 80, 392, 392, 170, 0}, {WV_TRI, 80, 330, 330, 170, 180}, {WV_TRI, 80, 262, 262, 170, 360}, {WV_TRI, 80, 196, 180, 480, 540});
}

/* ------------------------------------------------------------------ */
/* Entrada: toque, teclado, controle e inclinacao                     */
/* ------------------------------------------------------------------ */

enum { ZONE_NONE = 0, ZONE_PADS, ZONE_ARENA, ZONE_PAUSE, ZONE_E };
static struct { bool down; int x, y, x0, y0, zone; uint32_t t0, seen; } finger;
static struct {
    float dir, drag;            /* direcao (-1 a 1) e arrasto do dedo, em pixels */
    bool digital;               /* direcao veio de botao, nao do analogico */
    bool act, pause, back;      /* confirmar (tecla ou controle), pausar, voltar */
    bool pulse;                 /* soltar o especial */
    bool any;                   /* alguem mexeu em alguma coisa */
    bool tap;                   /* dedo levantou: (sx,sy) onde encostou, (tx,ty) onde saiu */
    int sx, sy, tx, ty;
} in;
static uint32_t key_l, key_r;           /* tecla sem aviso de soltar: vale por um instante */
static bool key_act, key_pause, key_back, fake_tap;
static bool eat_tap;                    /* o toque que encerrou a demonstracao nao aperta botao */
static int fake_x, fake_y;
static uint32_t last_input, title_since;

static bool playing(void) { return state != STATE_TITLE && state != STATE_HANGAR && state != STATE_GAMEOVER && state != STATE_VICTORY; }
static bool inside(int px, int py, int x, int y, int w, int h) { return px >= x && px < x + w && py >= y && py < y + h; }
static bool on_e(int x, int y) { return (x - L.ex) * (x - L.ex) + (y - L.ey) * (y - L.ey) <= (L.er + 5) * (L.er + 5); }

static int zone_at(int x, int y)
{
    if (on_e(x, y)) return ZONE_E;
    if (inside(x, y, L.px - 8, L.pyy - 8, L.ppw + 16, L.pph + 14)) return ZONE_PAUSE;
    if (L.tall) return y >= L.y1 ? ZONE_PADS : (y >= L.y0 ? ZONE_ARENA : ZONE_NONE);
    if (x >= L.x0 && x < L.x1) return ZONE_ARENA;
    return y >= L.by0 - 6 ? ZONE_PADS : ZONE_NONE;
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
            finger.t0 = now_ms;
            finger.zone = zone_at(x, y);
            if (finger.zone == ZONE_E) in.pulse = true;
        }
        const int dx = x - finger.x;
        finger.x = x; finger.y = y; finger.seen = now_ms;
        in.any = true;
        /* a tela so sente um dedo: quem apertou o E pode escorregar dali para uma seta */
        if (finger.zone == ZONE_E && !on_e(x, y) && zone_at(x, y) == ZONE_PADS) finger.zone = ZONE_PADS;
        if (finger.zone == ZONE_PADS && playing()) { in.dir = x < W / 2 ? -1 : 1; in.digital = true; }
        if (finger.zone == ZONE_ARENA) in.drag = (float)dx * 1.5f;
    } else if (finger.down && eat_tap) eat_tap = false;
    else if (finger.down) {
        in.tap = true;
        in.sx = finger.x0; in.sy = finger.y0; in.tx = finger.x; in.ty = finger.y;
        if (finger.zone == ZONE_PAUSE) in.pause = true;
    }
    finger.down = down;
    if (fake_tap && !in.tap) {          /* tela remota que so manda o toque pronto */
        in.tap = in.any = true;
        in.sx = in.tx = fake_x; in.sy = in.ty = fake_y;
        in.pulse |= zone_at(fake_x, fake_y) == ZONE_E;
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

    /* inclinacao: o angulo do aparelho diz onde a nave deve estar */
    if (sv.tilt && playing() && !demo && in.dir == 0 && in.drag == 0) {
        static float tilt;
        lap_motion_t m;
        if (lap_motion(&m)) {
            tilt += (clampf(-m.ax * 2.6f, -1, 1) - tilt) * 0.45f;
            const float aim_x = (float)(L.x0 + L.x1) * 0.5f + tilt * (float)(L.x1 - L.x0) * 0.5f;
            in.dir = clampf((aim_x - ship_x) / 16, -1.3f, 1.3f);
            if (fabsf(aim_x - ship_x) < 1.5f) in.dir = 0;
        }
    }
    in.pulse |= in.act;
    key_act = key_pause = key_back = fake_tap = false;
    if (in.any) last_input = now_ms;
}

/* Joga sozinho na demonstracao: foge dos bits que vao acertar e persegue o alvo mais baixo */
static float bot_dir(void)
{
    const float lo = (float)L.x0 + 14, hi = (float)L.x1 - 14, v = (float)(L.x1 - L.x0) * 0.6f;
    float danger = 0;
    for (int i = 0; i < MAX_EBULLETS; i++) {
        const bit_t *b = &bits[i];
        if (!b->on || b->vy <= 0) continue;
        const float t = (ship_y - 6 - b->y) / b->vy;
        if (t < -0.12f || t > 0.75f) continue;
        const float d = ship_x - (b->x + b->vx * t);
        if (fabsf(d) < 15) danger += (d >= 0 ? 1.0f : -1.0f) * (1.2f - t);
    }
    for (int i = 0; i < MAX_ENEMIES; i++) {                 /* e sai da frente de quem vem voando baixo */
        const foe_t *f = &foes[i];
        if (!f->on || f->mode == FOE_FORM || f->y < ship_y - 80) continue;
        const float d = ship_x - (f->x + 12 + cosine(f->ang) * f->v * 0.25f);
        if (fabsf(d) < 34 && sinf(f->ang) > -0.3f) danger += (d >= 0 ? 1.0f : -1.0f) * 1.3f;
    }
    if (danger != 0) {
        if (ship_x < lo + 6) return 1;
        if (ship_x > hi - 6) return -1;
        return danger > 0 ? 1 : -1;
    }
    float tx = ship_x, near = 1e9f;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!foes[i].on) continue;
        float x, y;
        foe_pos(&foes[i], &x, &y);
        const float t = (ship_y - y) / (250 * L.speed), ax = x + FOE_W * 0.5f + (foes[i].mode == FOE_FORM ? (float)form.dir * L.step * t / march_period() : cosine(foes[i].ang) * foes[i].v * t);
        const float cost = fabsf(ax - ship_x) - y * 0.25f;
        if (cost < near) { near = cost; tx = ax; }
    }
    if (boss.on) tx = boss.x + BSW * 0.5f + 34 * sinf(clock_s * 0.9f);
    const float d = clampf(tx, lo, hi) - ship_x;
    return fabsf(d) < 2.5f ? 0 : clampf(d / 12, -1, 1) * fminf(1, v / 100);
}

/* ------------------------------------------------------------------ */
/* Andamento da partida                                               */
/* ------------------------------------------------------------------ */

static bool foes_landed(void)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        float x, y;
        if (!foes[i].on || foes[i].mode != FOE_FORM) continue;
        foe_pos(&foes[i], &x, &y);
        if (y + FOE_H >= ship_y - 10) return true;
    }
    return false;
}

static void update_game(float dt)
{
    state_t += dt;
    update_effects(dt);
    if (demo) {
        in.dir = bot_dir(); in.digital = false; in.drag = 0;
        int near = 0;
        for (int i = 0; i < MAX_EBULLETS; i++) near += bits[i].on && bits[i].y > ship_y - 50;
        in.pulse = charge >= BOMB_KILLS && (near >= 3 || (state_t > 5 && (foes_left() >= 8 || boss.on)));
    }
    for (int i = 0; i < MAX_ENEMIES; i++) if (foes[i].hit > 0) foes[i].hit -= dt;
    if (safe_t > 0) safe_t -= dt;
    if (state != STATE_READY || state_t > BOOT_T) form.age += dt;
    if (gone_t > 0 && (gone_t -= dt) <= 0) {        /* a nave volta de onde estava, piscando */
        if (lives <= 0) { end_match(false); return; }
        SFX({WV_SINE, 50, 400, 1000, 160, 0});
    }
    if (lives > 0 || gone_t > 0) move_ship(dt, in.dir, in.drag, in.digital);

    switch (state) {
    case STATE_READY:
        if (state_t < BOOT_T && state_t > 0.4f && (in.tap || in.pulse || in.act)) { state_t = BOOT_T; in.pulse = false; boot_skip(); }      /* um toque pula a abertura */
        if (state_t > BOOT_T + 1.25f) set_state(STATE_PLAYING);
        break;
    case STATE_PLAYING:
        ai_watch(dt);
        if (in.pulse) fire_pulse();
        update_pulse(dt);
        if (state != STATE_PLAYING) break;
        update_rays(dt);
        if (state != STATE_PLAYING) break;
        if (boss.on) update_boss(dt);
        else {
            update_form(dt);
            if (!foes_left()) {
                if (wave + 1 < waves()) {           /* um respiro e vem a proxima onda */
                    if ((next_t += dt) > 0.45f) { next_t = 0; load_wave(wave + 1); }
                    update_bits(dt);
                    break;
                }
                if (stage == BOSS_STAGE) {          /* fim da mini-onda: o chefe se apresenta */
                    set_state(STATE_ALERT);
                    memset(bits, 0, sizeof bits);
                    boss.on = true; boss.hp = BOSS_HP; boss.dir = irnd(2) ? 1 : -1; boss.shot = 1.4f;
                    boss.x = (float)(L.x0 + L.x1 - BSW) * 0.5f; boss.y = -(float)BSH - 12;
                    music_start(SONG_BOSS, false);
                    ai.next = 7;
                    buzz(LAP_HAPTIC_ALERT);
                } else {
                    set_state(STATE_CLEAR);
                    stage_won();
                    if (lives > 0 && lives < START_LIVES) lives++, spawn_pop(ship_x, ship_y - 20, "+1 NAVE", vd.low);     /* cada fase vencida devolve uma nave */
                    for (int i = 0; i < MAX_EBULLETS; i++) if (bits[i].on) burst(bits[i].x, bits[i].y, vd.bit, 3, 50);
                    memset(bits, 0, sizeof bits);
                    SFX({WV_PULSE, 56, 659, 659, 90, 0}, {WV_PULSE, 56, 784, 784, 90, 100}, {WV_PULSE, 56, 988, 988, 90, 200}, {WV_PULSE, 56, 1319, 1319, 340, 300});
                    buzz(LAP_HAPTIC_CONFIRM);
                }
                break;
            }
            if (foes_landed()) {                    /* chegaram ao chao: a invasao venceu */
                invaded = true;
                lives = 0;
                burst(ship_x, ship_y, vd.hot, 20, 130);
                shake_t = 0.6f;
                buzz(LAP_HAPTIC_WARN);
                SFX({WV_NOISE, 95, 5200, 260, 700, 0});
                end_match(false);
                return;
            }
        }
        update_bits(dt);
        crash_check();
        break;
    case STATE_ALERT: {
        update_rays(dt);
        update_boss(dt);
        const float was = state_t - dt;
        for (int k = 0; k < 3; k++)                 /* sirene */
            if (was < 0.55f * (float)k + 0.02f && state_t >= 0.55f * (float)k + 0.02f) SFX({WV_SAW, 46, 420, 700, 260, 0}, {WV_SAW, 46, 700, 420, 240, 260});
        const float k = clampf((state_t - 1.1f) / 1.1f, 0, 1);
        boss.y = -(float)BSH - 12 + (boss_home() + (float)BSH + 12) * (1 - (1 - k) * (1 - k) * (1 - k));
        if (state_t > 2.4f) { set_state(STATE_PLAYING); boss.ph = 0; }
        break;
    }
    case STATE_CLEAR:
        update_rays(dt);
        update_pulse(dt);
        if (state_t > 1.1f) ship_y -= (30 + 420 * (state_t - 1.1f)) * dt;   /* a nave decola para a proxima geracao */
        if (state_t > 2.35f) { ship_y = (float)L.py; load_stage(stage + 1); }
        break;
    case STATE_DYING:
        update_rays(dt);
        update_boss(0);
        boss.y += 9 * dt;
        boss.glitch = ((int)(state_t * 9) & 1) ? 0.1f : 0;
        boss.mouth = 1;
        if (irnd(3) == 0) {
            const float x = boss.x + frnd(8, BSW - 8), y = boss.y + frnd(4, BSH - 8);
            spawn_boom(x, y, frnd(12, 24));
            burst(x, y, vd.fire, 6, 90);
            shake_t = 0.12f;
            SFX({WV_NOISE, 50, 3000, 400, 160, 0});
        }
        if (state_t > 2.4f && boss.on) {
            boss.on = false;
            for (int j = 4; j < BSH; j += 7) for (int i = 4 + (j & 3); i < BSW; i += 7) {      /* ele se desfaz nos proprios pontos */
                const uint8_t c = boss_ix[1][j * BSW + i];
                if (c != PX_NONE) spawn_part(boss.x + (float)i, boss.y + (float)j, ((float)i / BSW - 0.5f) * 260 + frnd(-20, 20), ((float)j / BSH - 0.7f) * 150 + frnd(-20, 20), frnd(0.5f, 1.2f), c);
            }
            spawn_boom(boss.x + BSW * 0.5f, boss.y + BSH * 0.5f, 90);
            spawn_boom(boss.x + BSW * 0.5f, boss.y + BSH * 0.5f, 55);
            vflash = 2;
            shake_t = 0.5f;
            SFX({WV_NOISE, 100, 5600, 120, 1200, 0}, {WV_SINE, 100, 160, 34, 900, 0});
            buzz(LAP_HAPTIC_ALERT);
        }
        if (state_t > 3.8f) { stage_won(); end_match(true); }
        break;
    default:
        if (state == STATE_VICTORY && irnd(3) == 0)
            spawn_part(frnd((float)L.x0 + 4, (float)L.x1 - 4), (float)L.y0 + 2, frnd(-12, 12), frnd(0, 20), 1.3f, 2 + irnd(28));
        break;
    }
    if (demo && (demo_t += dt) > 40) to_title();
}

/* ------------------------------------------------------------------ */
/* Telas                                                              */
/* ------------------------------------------------------------------ */

#define PANEL 0x3E62C8          /* cor dos controles: a mesma em todas as fases, igual a do menu */

static void draw_arrow(int x, int y, int w, int h, int dir, bool lit, uint32_t c)
{
    const float a = fminf((float)w * 0.33f, (float)h * 0.30f);
    static const float tip[] = { 1.0f,0, 0.05f,-0.95f, 0.05f,-0.42f, -0.95f,-0.42f, -0.95f,0.42f, 0.05f,0.42f, 0.05f,0.95f };
    xf_t t = xform((float)x + (float)w * 0.5f + 1, (float)y + (float)h * 0.5f + 1.5f, a * (float)dir, a, 0);
    shape(PTS(tip), &t, 0x04081A, 0x04081A, 0.6f);
    t.x -= 1; t.y -= 1.5f;
    shape(PTS(tip), &t, lit ? 0xFFFFFF : lerp24(c, 0xFFFFFF, 0.55f), lit ? 0xFFE27A : c, 1);
}
/* Botao de vidro */
static void glass(int x, int y, int w, int h, float rad, bool lit, uint32_t c)
{
    rrect(x, y, w, h, rad, lerp24(c, 0xFFFFFF, lit ? 0.5f : 0.05f), lerp24(c, 0x060A1A, lit ? 0.25f : 0.62f), 1);
    rrect(x + 1, y + 1, w - 2, h - 2, rad - 1, lerp24(c, 0x060A1A, lit ? 0.20f : 0.62f), lerp24(c, 0x060A1A, lit ? 0.52f : 0.86f), 1);
}
static void draw_pad_button(int x, int dir, bool lit)
{
    glass(x, L.by0, L.bw, L.bh, 7, lit, PANEL);
    draw_arrow(x, L.by0, L.bw, L.bh, dir, lit, 0x7FB4FF);
}
static void draw_pause_icon(void)
{
    const uint32_t c = 0x7FB4FF;
    glass(L.px, L.pyy, L.ppw, L.pph, 5, false, PANEL);
    const int cx = L.px + L.ppw / 2, cy = L.pyy + L.pph / 2;
    rect(cx - 4, cy - 4, 3, 8, lerp24(c, 0xFFFFFF, 0.5f), 1);
    rect(cx + 1, cy - 4, 3, 8, lerp24(c, 0xFFFFFF, 0.5f), 1);
}
/* O botao E: vermelho e pulsando quando carregado; o anel em volta mostra a carga */
static void draw_e(void)
{
    const float x = (float)L.ex, y = (float)L.ey, r = (float)L.er, k = (float)charge / BOMB_KILLS;
    const bool full = charge >= BOMB_KILLS, lit = finger.down && finger.zone == ZONE_E;
    const float beat = full ? 0.5f + 0.5f * sinf(clock_s * 5.5f) : 0;
    if (full) glow(x, y, r * 1.45f, 0xFF3B30, 0.30f + 0.35f * beat);
    disc(x, y, r, 0x05070F, 1);
    const int x0 = clampi((int)(x - r) - 1, 0, W), x1 = clampi((int)(x + r) + 2, 0, W), y0 = clampi((int)(y - r) - 1, 0, H), y1 = clampi((int)(y + r) + 2, 0, H);
    const uint16_t on = c565(full ? lerp24(0xFFD23F, 0xFFFFFF, beat * 0.5f) : 0xFFB02E), off = c565(0x2A3046);
    for (int j = y0; j < y1; j++)               /* anel de carga, no sentido do relogio */
        for (int i = x0; i < x1; i++) {
            const float dx = (float)i + 0.5f - x, dy = (float)j + 0.5f - y, d = sqrtf(dx * dx + dy * dy);
            const float v = fminf(r - 0.6f - d, d - (r - 4.2f)) + 0.5f;
            if (v <= 0) continue;
            float a = atan2f(dx, -dy) / (2 * PI_F);
            if (a < 0) a += 1;
            put(i, j, a <= k ? on : off, v < 1 ? v : 1);
        }
    const float q = r - 5.2f;
    const uint32_t c = full ? 0xF03C3C : 0x4A5066;
    disc(x, y + 1.4f, q, lerp24(c, 0, 0.55f), 1);                       /* botao de fliperama */
    disc(x, y - (lit ? 0 : 0.8f), q, c, 1);
    disc(x, y - (lit ? 0 : 0.8f) - q * 0.12f, q * 0.80f, lerp24(c, 0xFFFFFF, full ? 0.20f + 0.15f * beat : 0.12f), 1);
    disc(x - q * 0.38f, y - q * 0.50f, q * 0.20f, 0xFFFFFF, full ? 0.75f : 0.30f);
    if (full) {
        text2((int)x - 5 + 1, (int)y - 7 + 1, "E", 2, 0x05070F, 0x05070F, 0.7f);
        text2((int)x - 5, (int)y - 7 - (lit ? 0 : 1), "E", 2, 0xFFFFFF, 0xFFE9C0, 1);
        return;
    }
    char s[12];                                 /* enchendo: quantos ja cairam, de quantos precisa */
    snprintf(s, sizeof s, "%d", charge);
    const int sx = (int)x - text_w(s, 2) / 2 + 1, sy = (int)y - 10;
    text2(sx + 1, sy + 1, s, 2, 0x05070F, 0x05070F, 0.7f);
    text2(sx, sy, s, 2, 0xFFFFFF, 0xFFD98A, 1);
    snprintf(s, sizeof s, "/%d", BOMB_KILLS);
    for (int i = 0; s[i]; i++)
        for (int p = 0; p < 15; p++) if (tiny_px[find_char(tiny_set, s[i])] >> (14 - p) & 1) pset((int)x - 5 + i * 4 + p % 3, sy + 16 + p / 3, 0xD5DBEA, 1);
}

/* Tudo o que nao se mexe: o painel com os controles, igual em todas as fases, ou o fundo do titulo */
static void title_piles(void);
static void screw(int x, int y)
{
    disc((float)x, (float)y, 2.2f, 0x080A14, 1); disc((float)x, (float)y - 0.4f, 1.6f, 0x5A648C, 1);
    stroke((float)x - 1, (float)y + 0.6f, (float)x + 1, (float)y - 1.2f, 0.3f, 0x141830, 1);
}
static void paint_scene(void)
{
    uint16_t *was = cv;
    cv = scene;
    clip_all();
    rect(0, 0, W, H, 0x000000, 1);
    if (state == STATE_TITLE) { paint_title_sky(); title_piles(); cv = was; return; }
    if (state == STATE_HANGAR) { paint_title_sky(); rect(0, 0, W, H, 0x05061A, 0.45f); cv = was; return; }
    rrect(0, 0, W, H, 0.1f, 0x232846, 0x0C0E1C, 1);             /* metal escuro, escovado na horizontal */
    for (int y = 0; y < H; y++) if (hashf(y, 700) > 0.5f) rect(0, y, W, 1, 0xFFFFFF, 0.02f + 0.03f * hashf(y, 701));
    static const uint32_t edge[3] = { 0x080A14, 0x6F7DB4, 0x262C48 };       /* moldura de tres tons em volta da tela */
    for (int k = 0; k < 3; k++) {
        rect(L.x0 - 3 + k, L.y0 - 3 + k, 1, L.y1 - L.y0 + 6 - 2 * k, edge[k], 1);
        rect(L.x1 + 2 - k, L.y0 - 3 + k, 1, L.y1 - L.y0 + 6 - 2 * k, edge[k], 1);
        rect(L.x0 - 3 + k, L.y0 - 3 + k, L.x1 - L.x0 + 6 - 2 * k, 1, edge[k], 1);
        rect(L.x0 - 3 + k, L.y1 + 2 - k, L.x1 - L.x0 + 6 - 2 * k, 1, edge[k], 1);
    }
    draw_pad_button(L.lx, -1, false);
    draw_pad_button(L.rx, 1, false);
    draw_pause_icon();
    if (!L.tall) {
        const int lc = (L.x0 - 3) / 2, rc = W - lc;
        screw(L.x0 - 8, 7); screw(L.x1 + 7, 7);
        text_c(lc, 7, "PONTOS", 1, 0xA9BCF0);
        text_c(lc, 32, "RECORDE", 1, 0xA9BCF0);
        text_c(rc, 7, "FASE", 1, 0xA9BCF0);
    }
    cv = was;
}

/* ---- placar ---- */

static void draw_hud(void)
{
    char s[24];
    if (L.tall) {
        snprintf(s, sizeof s, "%06d", score);
        text(9, 9, s, 1, 0xFFFFFF);
        snprintf(s, sizeof s, "REC %06d", sv.best);
        text(9, 20, s, 1, 0xA9BCF0);
        const int m = W / 2 + 18;
        snprintf(s, sizeof s, "FASE %d", stage);
        text_c(m, 9, s, 1, 0xFFE27A);
        for (int i = 0; i < START_LIVES; i++) draw_life(m + (i - 1) * 14, 24, i < lives);
    } else {
        const int lc = (L.x0 - 3) / 2, rc = W - lc;
        snprintf(s, sizeof s, "%06d", score);
        text_c(lc, 17, s, 1, 0xFFFFFF);
        snprintf(s, sizeof s, "%06d", sv.best);
        text_c(lc, 42, s, 1, 0xFFE27A);
        snprintf(s, sizeof s, "%d/%d", stage, MAX_STAGES);
        text_c(rc, 17, s, 1, 0xFFFFFF);
        for (int i = 0; i < START_LIVES; i++) draw_life(rc + (i - 1) * 14, 32, i < lives);
    }
    draw_e();
}

/* ------------------------------------------------------------------ */
/* A tela do micro                                                    */
/* ------------------------------------------------------------------ */

/* O que se mexe na paisagem, com os truques de cada maquina */
static void draw_ambient(void)
{
    const float mid = (float)(L.x0 + L.x1) * 0.5f, half = (float)(L.x1 - L.x0) * 0.5f;
    if (micro != M_ZX81 && micro != M_ATARI)
        for (int i = 0; i < 7; i++)             /* estrelas que piscam */
            if (sinf(clock_s * (1.1f + 0.3f * (float)(i % 4)) + (float)i * 2.1f) > 0.3f)
                vdot((float)L.x0 + hashf(i, 301) * 2 * half, (float)L.y0 + 3 + hashf(i, 302) * (float)(hz - L.y0) * 0.42f, vd.ink);
    switch (micro) {
    case M_PCXT:                                /* janelas que acendem e apagam */
        for (int i = 0; i < 8; i++)
            if (hashf(i + (int)(clock_s * 0.6f + (float)i * 0.37f) * 13, 311) > 0.45f)
                vbox(L.x0 + (int)(hashf(i, 312) * 2 * half), hz - 4 - (int)(hashf(i, 313) * 34), 2, 2, i & 1 ? 3 : 1);
        break;
    case M_SPECTRUM:                            /* FLASH: um bloco troca tinta e papel, como no atributo dele */
        if (fmodf(clock_s, 0.64f) < 0.32f) for (int k = 0; k < 2; k++) {
            uint8_t *a = &cells[((hz - L.y0 - 30 - k * 8) >> 3) * CW + ((int)(half * (k ? 1.7f : 0.5f)) >> 3)];
            *a = (uint8_t)(*a << 4 | *a >> 4);
        }
        break;
    case M_MSX: case M_AMIGA:                   /* brilho andando na agua */
        for (int i = 0; i < 12; i++) {
            const float d = hashf(i, 321), sx = mid + half * (micro == M_MSX ? 0.40f : 0.16f);
            if (sinf(clock_s * 2.2f + (float)i * 1.7f) < 0) continue;
            const int x = (int)(sx + (hashf(i, 322) - 0.5f) * (26 + d * 70)), y = hz + 2 + (int)(d * (float)(L.y1 - hz - 5));
            if (micro == M_MSX) vbox(L.x0 + ((x - L.x0) & ~7), y, 8, 1, 15); else vbox(x, y, 4 + (int)(d * 12), 1, 13);
        }
        break;
    case M_C64:                                 /* raios de luz nas janelas do castelo */
        for (int i = 0; i < 3; i++) if (hashf((int)(clock_s * 1.3f) + i * 17, 331) > 0.6f) vbox((int)(mid + half * 0.55f) - 18 + i * 9, hz - 26 - i * 3, 2, 3, 7);
        break;
    default: break;
    }
}
/* Barras de cor que ondulam no fundo: o truque do Atari e do Amiga */
static void sway_raster(void)
{
    static uint16_t still[MAX_W];
    static int of;
    if (!ras_on) { of = 0; return; }
    if (of != stage * 4096 + VH) { of = stage * 4096 + VH; memcpy(still, raster, (size_t)VH * sizeof(*raster)); }
    memcpy(raster, still, (size_t)VH * sizeof(*raster));
    const int n = micro == M_AMIGA && !boss.on ? 0 : 3;
    static const uint32_t ink[2][3] = { { 0xFF8A3C, 0xE05A6A, 0xB04A9A }, { 0xFF55BB, 0xFFAA33, 0x33BBFF } };
    for (int b = 0; b < n; b++) {
        const int y = 34 + (int)(22 * sinf(clock_s * 1.0f + (float)b * 0.7f)), h = micro == M_AMIGA ? 8 : 6;
        for (int j = 0; j < h; j++) {
            const float k = 1 - fabsf(((float)j + 0.5f) / (float)h * 2 - 1);
            if (y + j >= 0 && y + j < VH) raster[y + j] = c565(lerp24(lerp24(0x140C30, ink[micro == M_AMIGA][b], 0.25f + 0.75f * k), 0xFFFFFF, k * k * 0.3f));
        }
    }
}

/* ---- mundo ---- */

static void draw_ray(const ray_t *r)
{
    const int x = (int)floorf(r->x), y = (int)floorf(r->y);
    if (micro == M_ZX81) { vbox(x, y, 4, 8, 1); return; }
    if (micro == M_AMIGA) { vbox(x - 2, y - 1, 4, 8, 15); vbox(x - 1, y, 2, 6, 2); return; }
    vbox(x - 1, y, 2, 6, vd.shot);
}
/* O tiro dos micros: um bit, 0 ou 1, escrito com as letras da maquina */
static void draw_bit(const bit_t *b)
{
    static const char glyph[2][2] = { "0", "1" };
    const int x = (int)floorf(b->x), y = (int)floorf(b->y);
    if (micro == M_ZX81) { say(x - 4, y - 4, glyph[b->bit], 1, 0, 1); return; }           /* video invertido */
    if (PW == 2) {
        vbox(x - 4, y - 6, 8, 13, vd.box);
        if (micro == M_APPLE || micro == M_AMSTRAD || micro == M_ATARI) vbox(x - 4, y - 6, 8, 1, vd.fire), vbox(x - 4, y + 6, 8, 1, vd.fire);
        say(x - 3, y - 5, glyph[b->bit], 1, vd.bit, -1);
        return;
    }
    if (micro != M_SPECTRUM) { vbox(x - 4, y - 5, 8, 11, vd.box); vbox(x - 3, y - 6, 6, 1, vd.fire); vbox(x - 3, y + 6, 6, 1, vd.fire); vbox(x - 5, y - 4, 1, 9, vd.fire); vbox(x + 4, y - 4, 1, 9, vd.fire); }
    const uint8_t *g = font_px[find_char(font_set, glyph[b->bit][0])];
    for (int k = 0; k < 9; k++) wipe(x - L.x0 + (k % 3 - 1) * 3, y - L.y0 + (k / 3 - 1) * 4);
    for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (g[r] >> (4 - k) & 1) dot(x - 2 + k - L.x0, y - 3 + r - L.y0, vd.bit);
}
static void draw_foe(const foe_t *f)
{
    float x, y;
    foe_pos(f, &x, &y);
    if (f->mode == FOE_BACK && f->t < 0) return;
    const float dx = ship_x - x - 12;
    const bool blink = (now_ms / 130 + (uint32_t)(f->row * 8 + f->col) * 7) % 41 == 0;
    const int look = blink ? 3 : (dx < -26 ? 0 : (dx > 26 ? 2 : 1)), pose = f->mode == FOE_FORM ? form.pose : (int)(now_ms / 110 & 1);
    stamp(&nat[f->type], pose, x, y, look, f->hit > 0.03f ? vd.ink : -1);
    if (f->hp < f->max && f->max > 1 && f->hit <= 0 && ((now_ms / 90 + (uint32_t)f->col) & 3) == 0)        /* avariado: solta faiscas */
        vdot(x + 4 + hashf((int)(now_ms / 90), f->col) * 16, y + 3 + hashf((int)(now_ms / 90), f->row + 9u) * 10, vd.fire);
}
static void draw_boom(const boom_t *b)
{
    const float t = 1 - b->life, r = b->size * (0.35f + 0.75f * t);
    if (micro == M_ZX81) {                      /* asteriscos e pontos */
        static const char mark[3][2] = { "*", "+", "." };
        for (int k = 0; k < 5; k++) say((int)(b->x + r * cosine((float)k * 1.257f)) - 4, (int)(b->y + r * 0.8f * sinf((float)k * 1.257f)) - 4, mark[clampi((int)(t * 3), 0, 2)], 1, 1, -1);
        return;
    }
    const int s = (int)(1.5f + 4 * b->life);
    if (t < 0.22f) vdisc(b->x, b->y, b->size * 0.55f, vd.hot);
    for (int k = 0; k < 10; k++) {
        const float a = (float)k * 0.628f + b->x, d = r * (k & 1 ? 1 : 0.62f);
        vbox((int)(b->x + d * cosine(a)) - s / 2, (int)(b->y + d * sinf(a)) - s / 2, s, s, (k & 1) == (t < 0.4f) ? vd.hot : vd.fire);
    }
}
static void draw_boot(void);
static void draw_world(void)
{
    memcpy(vram, back, (size_t)VW * (size_t)VH);
    memcpy(cells, cells_back, (size_t)CW * (size_t)((VH + 7) >> 3));
    memset(wiped, 0, (size_t)CW * (size_t)((VH + 7) >> 3));
    vt = vram; ct = cells;
    sway_raster();
    if (state == STATE_READY && state_t < BOOT_T) { draw_boot(); return; }
    draw_ambient();

    float low = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) if (foes[i].on && foes[i].mode == FOE_FORM) { float x, y; foe_pos(&foes[i], &x, &y); low = fmaxf(low, y + FOE_H); }
    if (low > ship_y - 40 && state == STATE_PLAYING && ((now_ms / 220) & 1))        /* perto demais: linha de perigo */
        for (int x = L.x0 + 2; x < L.x1; x += 8) vbox(x, L.py - 13, 4, 1, vd.fire);

    if (boss.on) draw_boss(boss.x, boss.y, boss.ph, boss.mouth, 1 - (float)boss.hp / BOSS_HP, ship_x, boss.hp <= BOSS_HP / 2, boss.hit > 0, !L.tall, boss.glitch > 0 ? 1 + (int)(now_ms / 40 % 5) : 0);
    for (int pass = 0; pass < 2; pass++)        /* quem esta em voo passa por cima da formacao */
        for (int i = 0; i < MAX_ENEMIES; i++) if (foes[i].on && (foes[i].mode != FOE_FORM) == pass) draw_foe(&foes[i]);
    if (!visiting()) for (int i = 0; i < MAX_PBULLETS; i++) if (rays[i].on) draw_ray(&rays[i]);

    if (!visiting() && gone_t <= 0 && !(safe_t > 0 && ((now_ms / 90) & 1)) && state != STATE_GAMEOVER) {
        const int turn = lean < -0.35f ? 1 : (lean > 0.35f ? 2 : 0), pose = (int)(now_ms / 60 & 1);
        stamp(&nat_ship[turn], pose, ship_x, ship_y, 1, -1);
        if (micro != M_ZX81 && micro != M_AMIGA) vbox((int)ship_x - 1, (int)ship_y + 6 + (PW == 1), 2, 2 + 2 * pose, vd.fire);
        if (muzzle_t > 0 && micro != M_ZX81) vbox((int)ship_x - 2, (int)ship_y - 13, 4, 3, vd.hot);
    }
    for (int i = 0; i < MAX_EBULLETS; i++) if (bits[i].on) draw_bit(&bits[i]);

    if (pulse.on) {
        vring(pulse.x, pulse.y, pulse.r, 4, micro == M_BBC ? 9 : vd.wave);
        vring(pulse.x, pulse.y, pulse.r - 5, 2, vd.ink);
    }
    for (int i = 0; i < MAX_BOOMS; i++) if (booms[i].life > 0) draw_boom(&booms[i]);
    for (int i = 0; i < MAX_PARTS; i++) if (parts[i].life > 0) vbox((int)parts[i].x, (int)parts[i].y, 2, 2, parts[i].col);
    for (int i = 0; i < MAX_POPS; i++)
        if (pops[i].life > 0) {
            const int half = say_w(pops[i].s, 1) / 2;
            say_c(clampi((int)pops[i].x, L.x0 + half + 2, L.x1 - half - 3), (int)pops[i].y, pops[i].s, 1, pops[i].col, vd.mask);
        }
    if (boss.on && boss.hp > 0 && state != STATE_ALERT) {       /* barra de vida do chefe */
        const int w = (L.x1 - L.x0) * 6 / 10, x = (L.x0 + L.x1 - w) / 2, y = L.y0 + 3;
        vbox(x - 1, y - 1, w + 2, 6, 1);
        vbox(x, y, w * boss.hp / BOSS_HP, 4, boss.hp > BOSS_HP / 2 ? 8 : 25);
        vbox(x, y, w * boss.hp / BOSS_HP, 1, 24);
    }
}

/* ---- a tela de abertura: cada micro liga do seu jeito e carrega a fase ---- */

static const char boot_text[MAX_STAGES][5][22] = {      /* video, som, e o que se digita */
    { "32X24 LETRAS",       "SEM SOM",              "",                  "",                   "LOAD \"INVASORES\"" },
    { "280X192, 6 CORES",   "SOM: ESTALO 1 BIT",    "]",                 "]CATALOG",           "]BRUN INVASORES" },
    { "160X192, 128 CORES", "SOM: POKEY, 4 VOZES",  "",                  "READY",              "RUN\"D:INVASORES\"" },
    { "320X200, 4 CORES",   "SOM: BIPE, 1 VOZ",     "",                  "128 KB OK",          "A>INVASORES.COM" },
    { "256X192 15 CORES",   "SOM: BIPE 1 BIT",      "",                  "LOAD \"\"",          "BYTES: INVASOR" },
    { "256X192, 15 CORES",  "SOM: PSG, 3 VOZES",    "",                  "OK",                 "BLOAD\"INVASOR\",R" },
    { "160X200, 16 CORES",  "SOM: AY, 3 VOZES",     "",                  "READY",              "RUN\"INVASORES" },
    { "160X200 16 CORES",   "SOM: SID 3 VOZES",     "",                  "READY.",             "LOAD\"*\",8,1" },
    { "160X256, 8 CORES",   "SOM: 3 VOZES+CHIADO",  "",                  "BASIC",              ">*RUN INVASORES" },
    { "320X256, 32 CORES",  "SOM: 4 CANAIS PCM",    "",                  "1.>",                "1.>RUN INVASORES" }
};
static void draw_boot(void)
{
    static const uint8_t paper[MAX_STAGES] = { 0, 0, 11, 0, 7, 4, 1, 6, 0, 16 }, ink[MAX_STAGES] = { 1, 3, 6, 3, 8, 15, 6, 14, 7, 2 }, loud[MAX_STAGES] = { 1, 2, 5, 1, 10, 11, 8, 1, 3, 11 };
    const stage_t *g = cfg();
    const int xc = (L.x0 + L.x1) / 2, k = stage - 1, line = PW == 2 ? 15 : (micro == M_ZX81 || micro == M_SPECTRUM ? 16 : 12);
    char s[32];
    if (micro == M_SPECTRUM) memset(cells, 0x70, (size_t)CW * (size_t)((VH + 7) >> 3));      /* tinta preta, papel branco */
    memset(vram, micro == M_SPECTRUM ? 0 : paper[k], (size_t)VW * (size_t)VH);
    if (micro == M_SPECTRUM || micro == M_C64) {        /* faixas na borda enquanto o programa entra */
        static const uint8_t stripe[2][4] = { { 1, 6, 1, 6 }, { 6, 14, 4, 3 } };
        for (int y = 0; y < VH; y++) {
            const int c = stripe[micro == M_C64][((y + (int)(now_ms / 7)) / (micro == M_C64 ? 3 : 5) + (int)(hashf((int)(now_ms / 40) + y / 9, 5) * 2)) & 3], e = (y < 12 || y >= VH - 12) ? VW : (L.tall ? 8 : 12) / PW;
            if (state_t < 0.9f) break;
            for (int x = 0; x < VW; x++) if (x < e || x >= VW - e) {
                if (micro != M_SPECTRUM) { vram[y * VW + x] = (uint8_t)c; continue; }
                if (x & 7) continue;
                cells[(y >> 3) * CW + (x >> 3)] = (uint8_t)(0x10 | 6);
                for (int i = x; i < x + 8 && i < VW; i++) vram[y * VW + i] = c == 6;
            }
        }
    }
    int top = (L.y1 - L.y0) * (L.tall ? 22 : 12) / 100 + 6;
    if (line == 16) top = (top + 4) & ~7;       /* estes so escrevem em casas de 8x8 */
    top += L.y0;
    snprintf(s, sizeof s, "FASE %d", stage);
    say_c(xc, top, s, 1, ink[k], -1);
    say_c(xc, top + line + (line != 16), g->name, 2, loud[k], -1);
    const int y1 = top + line + (line == 16 ? 24 : 6 + say_h(2)), info = micro == M_C64 ? 15 : ink[k];
    snprintf(s, sizeof s, "%d, %d KB", g->year, g->kb);
    say_c(xc, y1, s, 1, info, -1);
    say_c(xc, y1 + line, boot_text[k][0], 1, info, -1);
    say_c(xc, y1 + 2 * line, boot_text[k][1], 1, info, -1);
    /* a ultima linha e digitada, com o cursor da casa */
    const int x0 = L.x0 + 10 + (micro == M_SPECTRUM || micro == M_C64 ? (L.tall ? 6 : 14) : 0), y2 = y1 + 3 * line + (L.tall ? 26 : 8), n = (int)strlen(boot_text[k][4]);
    const int at = clampi((int)((state_t - 0.35f) * 22), 0, n);
    static int typed;
    if (at != typed) { typed = at; if (at && at < n && (at & 1) && micro != M_ZX81) SFX({WV_SQUARE, 9, 2400, 2000, 10, 0}); }
    if (boot_text[k][3][0]) say(x0, y2, boot_text[k][3], 1, ink[k], -1);
    snprintf(s, sizeof s, "%s", boot_text[k][4]);
    s[at] = 0;
    say(x0, y2 + line, s, 1, ink[k], -1);
    const int cx = x0 + say_w(s, 1);
    if (micro == M_ZX81) say(cx, y2 + line, at < n ? "K" : "L", 1, 0, 1);        /* cursor em video invertido */
    else if ((now_ms / 260) & 1) {
        if (micro == M_PCXT || micro == M_BBC) vbox(cx, y2 + line + (PW == 2 ? 9 : 7), 6, 2, ink[k]);
        else say(cx, y2 + line, " ", 1, ink[k], ink[k]);
    }
}

/* ---- janelas e botoes de menu ---- */

static void panel(int x, int y, int w, int h)
{
    rrect(x + 2, y + 3, w, h, 8, 0, 0, 0.35f);
    rrect(x, y, w, h, 8, 0xB9A8FF, 0x4A3AA8, 1);
    rrect(x + 1, y + 1, w - 2, h - 2, 7, 0x221C5C, 0x0A0826, 1);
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
static void click(void) { SFX({WV_SQUARE, 34, 1200, 1500, 28, 0}); buzz(LAP_HAPTIC_CLICK); }

static const char sound_label[3][16] = { "SOM: MUDO", "SOM: EFEITOS", "SOM: LIGADO" };
static void next_sound(void)
{
    sv.sound = (uint8_t)((sv.sound + 2) % 3);         /* ligado -> efeitos -> mudo -> ligado */
    save_dirty = true;
    if (mus_ready && sv.sound != 2) lap_mixer_clear(LAP_MIX_MUSIC);
    click();
}

enum { DO_NOTHING = 0, DO_START, DO_RESUME, DO_TITLE, DO_EXIT, DO_HANGAR, DO_FLY };

static int draw_pause(void)
{
    int act = DO_NOTHING;
    rect(0, 0, W, H, 0x04040F, 0.50f);
    const int w = 128, h = 104, x = (W - w) / 2, y = (H - h) / 2;
    panel(x, y, w, h);
    head_c(W / 2, y + 8, "PAUSA", 2, 0xFFFFFF, 0xB9A8FF);
    if (button(x + 10, y + 29, w - 20, 20, "CONTINUAR", 1, 0x2FAF6A)) act = DO_RESUME;
    if (button(x + 10, y + 53, w - 20, 20, sound_label[sv.sound], 1, 0x3E62C8)) next_sound();
    if (button(x + 10, y + 77, w - 20, 20, "SAIR DA PARTIDA", 1, 0xB8434F)) act = DO_TITLE;
    return act;
}
static int draw_end(void)
{
    const bool win = state == STATE_VICTORY;
    int act = DO_NOTHING;
    const bool gift = win && won_ship;                  /* a vitoria liberou outra nave: ela aparece no painel */
    const int more = !hull ? 0 : (gift ? 47 : 13);      /* na colecao, uma linha a mais com o que a nave ja venceu */
    const int w = 134, h = 104 + more, x = (L.x0 + L.x1 - w) / 2, y = (H - h) / 2;
    char s[32];
    panel(x, y, w, h);
    head_c(x + w / 2, y + 9, win ? "VITÓRIA!" : (invaded ? "INVASÃO!" : "FIM DE JOGO"), win || invaded ? 2 : 1, 0xFFFFFF, win ? 0x7CF29B : 0xFF9A9A);
    snprintf(s, sizeof s, "%d", score);
    head_c(x + w / 2, y + (win || invaded ? 28 : 21), s, 2, 0xFFF3B0, 0xFF9A2E);
    if (new_best) { if ((now_ms / 260) & 1) text_c(x + w / 2, y + 47, "NOVO RECORDE!", 1, 0xFFE27A); }
    else { snprintf(s, sizeof s, "RECORDE %d", sv.best); text_c(x + w / 2, y + 47, s, 1, 0xB9A8FF); }
    if (gift) {
        const float yy = (float)y + 80;
        glow((float)(x + w / 2), yy + 2, 30, 0xFFD23F, 0.35f + 0.15f * sinf(clock_s * 4));
        draw_skin(&fleet[won_ship - 1], x + w / 2, (int)(yy + 0.5f + 1.6f * sinf(clock_s * 3)), false, 0);
        snprintf(s, sizeof s, "NAVE NOVA: %s", STAGES[won_ship - 1].name);
        text_c(x + w / 2, y + 59, s, 1, 0xFFD23F);
    } else if (hull) {
        const int n = bits_on(sv.done[hull - 1]);
        if (n < MAX_STAGES) snprintf(s, sizeof s, "%s: %d DE %d", STAGES[hull - 1].name, n, MAX_STAGES);
        else if (fleet_gold()) snprintf(s, sizeof s, "COLEÇÃO COMPLETA!");
        else snprintf(s, sizeof s, "%s COMPLETA!", STAGES[hull - 1].name);
        text_c(x + w / 2, y + 59, s, 1, n < MAX_STAGES ? 0x9BE8FF : 0xFFD23F);
    }
    if (state_t < 0.8f) return DO_NOTHING;              /* segura um instante para nao pular sem querer */
    if (gift) snprintf(s, sizeof s, "JOGAR COM ELA");
    else if (win) snprintf(s, sizeof s, "JOGAR DE NOVO");
    else snprintf(s, sizeof s, "TENTAR A FASE %d", stage);
    if (button(x + 8, y + 58 + more, w - 16, 20, s, 1, 0x2FAF6A) || in.act) act = gift ? DO_FLY : DO_START;
    if (button(x + 8, y + 81 + more, w - 16, 17, hull ? "COLEÇÃO" : "MENU", 1, 0x3E62C8) || in.back) act = DO_TITLE;
    return act;
}

/* Avisos escritos com as letras do micro */
static void draw_banner(void)
{
    char s[48];
    const int xc = (L.x0 + L.x1) / 2, box = vd.mask;
    if (state == STATE_PLAYING && wave > 0 && form.age < 1.5f && !boss.on && (form.age > 0.25f || ((now_ms / 60) & 1))) {
        snprintf(s, sizeof s, "ONDA %d DE %d", wave + 1, waves());
        say_c(xc, L.y0 + (L.py - L.y0) / 2 + 22, s, 1, vd.ink, box);
    }
    if (state == STATE_READY && state_t > BOOT_T + 0.15f && (stage == 4 || stage == 7) && ((now_ms / 130) & 3))      /* a nave evoluiu */
        say_c(xc, L.y0 + (L.py - L.y0) / 2 + 22, stage == 4 ? "TIRO DUPLO!" : "TIRO TRIPLO!", 1, vd.ink, box);
    if (demo && state != STATE_READY && ((now_ms / 600) & 1)) say_c(xc, L.py - 26, "DEMONSTRAÇÃO", 1, vd.ink, box);
    if (state == STATE_ALERT) {
        const int h = 30, ya = (L.y0 + L.py) / 2 - h / 2 + (state_t > 1.1f ? 26 : 10), off = (int)(clock_s * 40);
        vbox(L.x0, ya, L.x1 - L.x0, h, tint(0x661133));
        for (int k = 0; k < 2; k++)             /* faixas de perigo */
            for (int j = 0; j < 4; j++)
                for (int x = L.x0; x < L.x1; x++) vdot((float)x, (float)(ya + (k ? h - 4 : 0) + j), (((x + j + (k ? -off : off)) % 16 + 16) & 15) < 8 ? 11 : 1);
        if ((now_ms / 200) % 3) say_c(xc, ya + 9, "CHEFE FINAL", L.tall ? 1 : 2, 2, -1);
    }
    if (state == STATE_CLEAR && state_t < 1.75f) {
        const int yc = L.y0 + (L.py - L.y0) / 2 - 18;
        say_c(xc, yc, "FASE CONCLUÍDA", 1, vd.ink, box);
        snprintf(s, sizeof s, "A SEGUIR: %s", STAGES[clampi(stage, 0, MAX_STAGES - 1)].name);
        say_c(xc, yc + 20, s, 1, vd.low, box);
    }
}

/* A arena e um tubo de imagem: entre as fases ele apaga num risco e acende de novo.
   k = quanto da altura aparece, de 0 a 1. */
static void tube_power(float k)
{
    const int h = L.y1 - L.y0, c = L.y0 + h / 2, w = L.x1 - L.x0;
    const float v = fmaxf(k, 0.012f);
    for (int d = 0; d <= h / 2; d++)                /* do meio para fora, para poder usar o proprio quadro */
        for (int side = 0; side < 2; side++) {
            const int y = side ? c + d : c - 1 - d;
            if (y < L.y0 || y >= L.y1) continue;
            const int from = side ? c + (int)((float)d / v) : c - 1 - (int)((float)d / v);
            uint16_t *to = fb + y * W + L.x0;
            if (from < L.y0 || from >= L.y1) memset(to, 0, (size_t)w * sizeof(*to));
            else if (from != y) memcpy(to, fb + from * W + L.x0, (size_t)w * sizeof(*to));
        }
    const float a = 1 - k, half = (float)w * 0.5f * (k < 0.10f ? k / 0.10f : 1);
    const int hh = (int)((float)h * k * 0.5f) + 1;
    rect((int)((float)(L.x0 + L.x1) * 0.5f - half), c - hh, (int)(half * 2), hh * 2, 0xEAF6FF, a * a * 0.9f);
}

/* ---- logotipo: letras de traco grosso, calculadas uma vez ---- */

static uint16_t *logo_px;
static uint8_t *logo_al;
static int logo_w, logo_h;

/* cada letra: tracos em pontos (x,y) numa altura de 20; 99 separa os tracos */
static const int8_t logo_pts[] = {
    0,20, 0,0, 7,10, 14,0, 14,20, 99,99,                                                                    /* M */
    0,0, 0,20, 99,99,                                                                                       /* I */
    11,3, 8,0, 3,0, 0,3, 0,17, 3,20, 8,20, 11,17, 99,99,                                                    /* C */
    0,20, 0,0, 8,0, 11,3, 11,7, 8,10, 0,10, 99,0, 6,10, 11,20, 99,99,                                       /* R */
    3,0, 0,3, 0,17, 3,20, 9,20, 12,17, 12,3, 9,0, 3,0, 99,99,                                               /* O */
    0,0, 0,20, 99,99,                                                                                       /* I */
    0,20, 0,0, 12,20, 12,0, 99,99,                                                                          /* N */
    0,0, 6,20, 7,20, 13,0, 99,99,                                                                           /* V */
    0,20, 0,4, 4,0, 8,0, 12,4, 12,20, 99,0, 0,12, 12,12, 99,99,                                             /* A */
    0,0, 0,20, 7,20, 11,16, 11,4, 7,0, 0,0, 99,99,                                                          /* D */
    10,0, 0,0, 0,20, 10,20, 99,0, 0,10, 8,10, 99,99,                                                        /* E */
    0,20, 0,0, 8,0, 11,3, 11,7, 8,10, 0,10, 99,0, 6,10, 11,20, 99,99,                                       /* R */
    11,3, 8,0, 3,0, 0,3, 0,7, 3,10, 8,10, 11,13, 11,17, 8,20, 3,20, 0,17, 99,99                             /* S */
};
static const uint8_t logo_adv[13] = { 14, 0, 11, 11, 12, 0, 12, 13, 12, 11, 10, 11, 11 };
enum { LOGO_CUT = 5, LOGO_N = 13 };             /* MICRO numa linha, INVADERS na outra */

static void logo_line(const int8_t *p, int from, int to, float k, float x0, float y0, const uint32_t *ink)
{
    const float r = 2.7f, gap = 2.4f, pad = 2.3f;
    float ox = pad + r;
    for (int i = from; i < to; i++) {
        const int8_t *end = p;
        while (!(end[0] == 99 && end[1] == 99)) end += 2;
        const int a = clampi((int)(x0 + (ox - r - pad) * k), 0, logo_w), b = clampi((int)(x0 + (ox + (float)logo_adv[i] + r + pad) * k) + 1, 0, logo_w);
        const int ya = clampi((int)y0, 0, logo_h), yb = clampi((int)(y0 + (20 + 2 * r + 2 * pad) * k) + 1, 0, logo_h);
        for (int y = ya; y < yb; y++)
            for (int x = a; x < b; x++) {
                const float ux = ((float)x + 0.5f - x0) / k - ox, uy = ((float)y + 0.5f - y0) / k - pad - r;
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
                uint32_t c = v < 0.5f ? lerp24(ink[0], ink[1], v * 2) : lerp24(ink[1], ink[2], v * 2 - 1);
                c = lerp24(c, 0xFFFFFF, 0.75f * clampf((r * 0.30f - sqrtf(h2)) * k + 0.5f, 0, 1));
                c = lerp24(0x0A0828, c, fil);
                const int at = y * logo_w + x, al = (int)(out * 32);
                if (al >= logo_al[at] || fil > 0.5f) { logo_al[at] = (uint8_t)(al > logo_al[at] ? al : logo_al[at]); logo_px[at] = c565(c); }
            }
        ox += (float)logo_adv[i] + 2 * r + gap;
        p = end + 2;
    }
}
static float logo_units(int from, int to)
{
    float u = 2.3f * 2 - 2.4f;
    for (int i = from; i < to; i++) u += (float)logo_adv[i] + 5.4f + 2.4f;
    return u;
}
static void logo_make(int w)
{
    static const uint32_t cool[3] = { 0xF2FFFF, 0x49DCF5, 0x2A62E8 }, hot[3] = { 0xFFF6B8, 0xFFA62E, 0xF0347C };
    const float k2 = (float)w / logo_units(LOGO_CUT, LOGO_N), k1 = k2 * 0.72f, line = 20 + 5.4f + 4.6f;
    free(logo_px); free(logo_al);
    logo_w = w;
    logo_h = (int)(line * k1 + line * k2 - 3.4f * k2) + 2;
    logo_px = malloc((size_t)logo_w * (size_t)logo_h * sizeof(*logo_px));
    logo_al = calloc((size_t)logo_w * (size_t)logo_h, 1);
    if (!logo_px || !logo_al) { free(logo_px); free(logo_al); logo_px = NULL; logo_al = NULL; return; }
    const int8_t *p = logo_pts;
    for (int i = 0; i < LOGO_CUT; i++) { while (!(p[0] == 99 && p[1] == 99)) p += 2; p += 2; }
    logo_line(p, LOGO_CUT, LOGO_N, k2, 0, line * k1 - 3.4f * k2, hot);
    logo_line(logo_pts, 0, LOGO_CUT, k1, ((float)w - logo_units(0, LOGO_CUT) * k1) * 0.5f, 0, cool);
}
/* De tempos em tempos o logotipo chia, como imagem fora de sintonia, e um brilho passa por ele */
static void draw_logo(int xc, int y)
{
    if (!logo_px) { head_c(xc, y + 6, "MICRO INVADERS", 2, 0xFFF3B0, 0xFF7A1F); return; }
    const int x0 = xc - logo_w / 2;
    const float beat = fmodf(clock_s, 4.2f), shine = (beat - 1.2f) * 260;
    const bool noisy = beat > 3.95f;
    for (int j = 0; j < logo_h; j++) {
        const int sy = y + j;
        if (sy < cy0 || sy >= cy1) continue;
        const int dx = noisy ? (int)(hashf(j / 4 + (int)(now_ms / 45) * 31, 401) * 9) - 4 : 0;
        const int sh = (int)shine - j / 2;
        for (int x = 0; x < logo_w; x++) {
            const unsigned a = logo_al[j * logo_w + x];
            const int sx = x0 + x + dx, far = abs(x - sh);
            if (!a || sx < cx0 || sx >= cx1) continue;
            uint16_t c = logo_px[j * logo_w + x];
            if (far < 13) c = mix(c, 0xFFFF, (unsigned)(18 - far * 18 / 13));
            uint16_t *d = cv + sy * W + sx;
            *d = a >= 32 ? c : mix(*d, c, a);
        }
    }
}

/* ---- tela de titulo ---- */

/* Pilhas de sucata acesa nos cantos */
static void crt(int x, int y, int w, int h, uint32_t body, uint32_t ink, int face)
{
    cabinet(x, y, w, h, 3, body);
    const int tw = w - 12, th = h - 9;
    tube(x + 3, y + 4, tw, th, ink);
    glow((float)x + 3 + (float)tw * 0.5f, (float)y + 4 + (float)th * 0.5f, (float)tw * 0.62f, ink, 0.35f);
    disc((float)(x + w) - 4.5f, (float)y + 7, 1.6f, lerp24(body, 0x080A14, 0.6f), 1);
    disc((float)(x + w) - 4.5f, (float)y + 12, 1.6f, lerp24(body, 0x080A14, 0.6f), 1);
    for (int k = 0; k < 3; k++) rect(x + w - 7, y + h - 11 + k * 3, 5, 1, lerp24(body, 0x080A14, 0.55f), 1);
    const float cx = (float)x + 3 + (float)tw * 0.5f, cy = (float)y + 4 + (float)th * 0.45f, s = (float)tw * 0.22f;
    const uint32_t lamp = lerp24(ink, 0xFFFFFF, 0.55f);
    for (int k = -1; k <= 1; k += 2) {
        const float ex = cx + (float)k * s;
        const float e[] = { ex - (float)k * 3.6f, cy - 0.4f, ex + (float)k * 3.8f, cy - 3.2f, ex + (float)k * 3.2f, cy + 2.4f, ex - (float)k * 2.4f, cy + 2.6f };
        poly(e, 4, 0xFFFFFF, lamp, 1);
    }
    for (int k = 0; k < 12; k++) rect((int)cx - 6 + k, (int)(cy + (float)th * 0.26f) + (face ? (k % 4 < 2 ? k % 4 : 4 - k % 4) - 1 : (k & 1)), 1, 1, lamp, 1);
}
static void board(int x, int y, int w, uint32_t body, uint32_t acc)    /* teclado de lado */
{
    const float b[] = { (float)x + 3, (float)y, (float)(x + w) - 3, (float)y, (float)(x + w), (float)y + 10, (float)x, (float)y + 10 };
    const float o[] = { (float)x + 2, (float)y - 1.2f, (float)(x + w) - 2, (float)y - 1.2f, (float)(x + w) + 1.4f, (float)y + 11.2f, (float)x - 1.4f, (float)y + 11.2f };
    poly(o, 4, INK, INK, 1);
    poly(b, 4, lerp24(body, 0xFFFFFF, 0.25f), lerp24(body, 0x10131F, 0.35f), 1);
    rect(x + 3, y, w - 6, 1, lerp24(body, 0xFFFFFF, 0.7f), 1);
    for (int r = 0; r < 3; r++) for (int k = 0; k < (w - 8) / 3; k++) rect(x + 5 - r + k * 3, y + 2 + r * 2 + r / 2, 2, 1, r == 0 && k < 3 ? acc : lerp24(body, 0x080A14, 0.65f), 1);
    rect(x + w / 4, y + 9, w / 2, 1, lerp24(body, 0x080A14, 0.55f), 1);
}
static void floppy(float x, float y, float ang, uint32_t c)
{
    static const float o[] = { -8.6f,-8.6f, 8.6f,-8.6f, 8.6f,8.6f, -8.6f,8.6f }, b[] = { -7.6f,-7.6f, 7.6f,-7.6f, 7.6f,7.6f, -7.6f,7.6f };
    static const float m[] = { -4,-7.6f, 4,-7.6f, 4,-2.6f, -4,-2.6f }, l[] = { -5.6f,0.4f, 5.6f,0.4f, 5.6f,7.6f, -5.6f,7.6f };
    const xf_t t = xform(x, y, 1, 1, ang);
    shape(PTS(o), &t, INK, INK, 1); shape(PTS(b), &t, lerp24(c, 0xFFFFFF, 0.2f), lerp24(c, 0, 0.3f), 1);
    shape(PTS(m), &t, 0xE6EDF4, 0x8E9BAA, 1); shape(PTS(l), &t, 0xFBFDFF, 0xC9D3DE, 1);
}
static int title_by(void) { return L.tall ? H * 47 / 100 : H - 79; }        /* altura do botao JOGAR */
static int title_row(void) { return clampi((H - title_by() - 44) / 4, 21, 25); }    /* em pe: distancia entre os outros botoes */
static void title_piles(void)
{
    const int g = H - 5, r = W;
    if (L.tall) {
        if (title_by() + 40 + 4 * title_row() > g - 50) return;     /* tela quase quadrada: os botoes ocupam o lugar */
        crt(6, g - 36, 46, 36, 0xD7CDB9, 0x35C65A, 0);
        board(10, g - 49, 38, 0x4A5068, 0xFF5A3C);
        crt(r - 50, g - 34, 44, 34, 0xE6C382, 0xFF821E, 1);
        floppy((float)r - 58, (float)g - 8, -0.3f, 0x3E62C8);
        return;
    }
    const int w = clampi(W / 2 - 137, 32, 50), m = 3 + w / 2;       /* largura que sobra ao lado dos botoes */
    crt(3, g - 38, w, 38, 0xD7CDB9, 0x35C65A, 0);
    board(6, g - 51, w - 7, 0x4A5068, 0xFF5A3C);
    stroke((float)m - 1, (float)g - 55, (float)m + 3, (float)g - 65, 2.0f, INK, 1); stroke((float)m - 1, (float)g - 55, (float)m + 3, (float)g - 65, 1.0f, 0xAEBBC8, 1);
    cabinet(m - 11, g - 58, 20, 6, 2, 0x3A3F55);
    disc((float)m + 3.5f, (float)g - 67, 4.2f, INK, 1); disc((float)m + 3.5f, (float)g - 67, 3.3f, 0xF0347C, 1); disc((float)m + 2.4f, (float)g - 68.2f, 1.1f, 0xFFFFFF, 0.85f);
    floppy((float)w + 13, (float)g - 9, 0.35f, 0xF0347C);

    cabinet(r - w - 7, g - 13, w + 3, 13, 1.6f, 0xEBE1CD);
    rrect(r - w - 3, g - 10, w / 2, 4, 1, INK, 0x1C2030, 1); rect(r - w - 3, g - 4, w / 2, 1, INK, 0.8f);
    led((float)r - 10, (float)g - 7.5f, 0x7CF29B);
    crt(r - w - 3, g - 50, w - 4, 36, 0xEBE1CD, 0xFF50B4, 1);
    const int k = r - m - 17;
    cabinet(k, g - 62, 27, 11, 1.6f, 0x4A8FD8);
    rrect(k + 3, g - 60, 21, 6, 2, INK, 0x20242F, 1);
    for (int i = 0; i < 2; i++) { disc((float)(k + 8 + i * 11), (float)g - 57, 2.4f, 0xFFFFFF, 1); disc((float)(k + 8 + i * 11), (float)g - 57, 1.0f, INK, 1); }
    floppy((float)(r - w) - 16, (float)g - 9, -0.25f, 0x35C65A);
}

static void draw_tip(int xc, int y)
{
    static const char tip[7][24] = {
        "SEGURE PARA ANDAR", "O TIRO SAI SOZINHO", "O BOTÃO E ACERTA TODOS", "50 NAVES SEM MORRER", "DESVIE DO 0 E DO 1", "COLECIONE AS 10 NAVES", "MICROS DE 1977 A 1987"
    };
    const int k = (int)(clock_s / 3.0f) % 7;
    if (PAD.on && (k & 1)) { text_c(xc, y + 3, k & 2 ? "START ABRE A COLEÇÃO" : "CONTROLE: A JOGA, B SAI", 1, 0x7CF29B); return; }
    const int w = 20 + text_w(tip[k], 1), x = xc - w / 2;
    const float ix = (float)x + 5, iy = (float)y + 6.5f;
    rrect(x - 7, y - 3, w + 14, 19, 8, 0x0A0826, 0x0A0826, 0.62f);
    if (k == 0) { draw_arrow(x - 4, y + 1, 12, 12, -1, false, 0x49DCF5); draw_arrow(x + 4, y + 1, 12, 12, 1, false, 0x49DCF5); }
    else if (k == 1) { stroke(ix, iy - 5, ix, iy + 1, 0.8f, 0xE8FDFF, 1); stroke(ix, iy - 5, ix, iy + 1, 2.0f, 0x37B9FF, 0.4f); draw_life((int)ix, (int)iy + 4, true); }
    else if (k == 2 || k == 3) { disc(ix, iy, 7, 0xFFD23F, 1); disc(ix, iy, 5.6f, 0xF03C3C, 1); text2((int)ix - 2, (int)iy - 3, "E", 1, 0xFFFFFF, 0xFFFFFF, 1); }
    else if (k == 4) { text2(x + 1, y + 3, "0", 1, 0xFFFFFF, 0xFF78D2, 1); text2(x + 8, y + 3, "1", 1, 0xFFFFFF, 0x50FFFF, 1); }
    else if (k == 5) draw_life((int)ix, (int)iy + 1, true);
    else floppy(ix, iy, 0.12f, 0x3E62C8);
    text(x + 19, y + 3, tip[k], 1, 0xF1ECFF);
}
static int draw_title(void)
{
    int act = DO_NOTHING;
    char s[40];
    const int xc = W / 2;
    for (int i = 0; i < 12; i++) {              /* estrelas que piscam */
        const float a = sinf(clock_s * (0.9f + 0.3f * (float)(i % 4)) + (float)i * 2.4f);
        const int x = (int)(hashf(i, 331) * (float)W), y = (int)(hashf(i, 332) * (float)H * 0.55f);
        if (a > 0) { pset(x, y, 0xFFFFFF, a); pset(x - 1, y, 0xFFFFFF, a * 0.4f); pset(x + 1, y, 0xFFFFFF, a * 0.4f); pset(x, y - 1, 0xFFFFFF, a * 0.4f); pset(x, y + 1, 0xFFFFFF, a * 0.4f); }
    }
    const int bw = L.tall ? W - 76 : 116, bh = 32, bx = xc - bw / 2, by = title_by();
    const int ly = L.tall ? H * 7 / 100 : 2, gap = by - ly - logo_h;      /* espaco entre o logotipo e o botao */
    const int lane = L.tall ? ly + logo_h + (gap > 90 ? 28 : (gap - SPH) / 2) : by - SPH + 1 - ((W - logo_w) / 2 > 80 ? 0 : 26);

    static const uint8_t art[MAX_STAGES] = { MC_TV, MC_GABINETE, MC_JOYSTICK, MC_DISCO5, MC_FITA, MC_CARTUCHO, MC_MONITOR, MC_TECLADO, MC_DISCO5, MC_MOUSE };
    const float beat = clock_s * 2.6f, span = (float)(W + 60);
    const int step = (int)beat;
    const float walk = ((float)step + fminf(1, (beat - (float)step) * 2.2f)) * 9;
    for (int i = 0; i < MAX_STAGES; i++) {      /* o desfile dos micros */
        const float x = fmodf(walk + (float)i * span / MAX_STAGES, span) - 40;
        const float hop = 2.5f * sinf(PI_F * fminf(1, (beat - (float)step) * 2.2f));
        const int g = MAX_STAGES - 1 - i;
        draw_micro(&spr[g * 2 + ((step + i) & 1)], art[g], (int)x, lane - (int)((step + i) & 1 ? hop : 0), finger.down ? (float)finger.x : (float)xc, finger.down ? (float)finger.y : (float)H, (now_ms / 130 + (uint32_t)i * 9) % 37 == 0, 0, 0, 0);
    }
    draw_logo(xc, ly);

    snprintf(s, sizeof s, L.tall ? "RECORDE %06d" : "%06d", sv.best);
    if (sv.best && L.tall) text_c(xc, ly - 13, s, 1, 0xFFE27A);
    else if (sv.best) { text_c(W - 40, 24, "RECORDE", 1, 0xB9A8FF); text_c(W - 40, 34, s, 1, 0xFFE27A); }
    if (button(bx, by, bw, bh, NULL, 1, 0x2FAF6A) || in.act) act = DO_START;
    text_c(xc, by + 4, "JOGAR", 2, 0xFFFFFF);
    snprintf(s, sizeof s, "FASE %d - %s", start_stage, STAGES[start_stage - 1].name);
    text_c(xc, by + 21, s, 1, 0xD6FFE4);
    {                                           /* escolhe por qual geracao comecar */
        const bool l = button(bx - 34, by, 28, bh, NULL, 1, 0x3E62C8), r = button(bx + bw + 6, by, 28, bh, NULL, 1, 0x3E62C8);
        draw_arrow(bx - 34, by, 28, bh, -1, false, 0x7FB4FF);
        draw_arrow(bx + bw + 6, by, 28, bh, 1, false, 0x7FB4FF);
        static bool held;
        const int d = (r || (in.dir > 0.5f && in.digital && !held)) - (l || (in.dir < -0.5f && in.digital && !held));
        held = in.digital && in.dir != 0;
        if (d) { start_stage = (start_stage - 1 + d + MAX_STAGES) % MAX_STAGES + 1; click(); }
    }
    static const char tilt_label[2][16] = { "INCLINAR: NÃO", "INCLINAR: SIM" };
    snprintf(s, sizeof s, "COLEÇÃO %d/%d", fleet_size(), MAX_STAGES);
    if (in.pause && !in.tap) act = DO_HANGAR;   /* tecla P ou START do controle */
    if (L.tall) {
        const int d = title_row(), y = by + bh + 8, w = W - 28;
        if (button(14, y, w, 20, s, 1, 0x8A4AD0)) act = DO_HANGAR;
        if (button(14, y + d, w, 20, sound_label[sv.sound], 1, 0x3E62C8)) next_sound();
        if (button(14, y + 2 * d, w, 20, tilt_label[sv.tilt], 1, 0x3E62C8)) { sv.tilt ^= 1; save_dirty = true; click(); }
        if (button(14, y + 3 * d, w, 20, "SAIR", 1, 0xB8434F)) act = DO_EXIT;
        if (gap > 90) draw_tip(xc, by - 32);
    } else {
        const int y = H - 41, w = 85, x = xc - w * 3 / 2 - 6;
        if (button(x, y, w, 20, sound_label[sv.sound], 1, 0x3E62C8)) next_sound();
        if (button(x + w + 6, y, w, 20, tilt_label[sv.tilt], 1, 0x3E62C8)) { sv.tilt ^= 1; save_dirty = true; click(); }
        if (button(x + 2 * w + 12, y, w, 20, "SAIR", 1, 0xB8434F)) act = DO_EXIT;
        /* a colecao fica no canto livre ao lado do logotipo; em tela menos comprida, acima do JOGAR */
        const int side = (W - logo_w) / 2, bw2 = side > 80 ? 68 : 96, x2 = side > 80 ? 10 : xc - 48, y2 = side > 80 ? 14 : by - 26, h2 = side > 80 ? 30 : 20;
        if (button(x2, y2, bw2, h2, side > 80 ? NULL : s, 1, 0x8A4AD0)) act = DO_HANGAR;
        if (side > 80) {
            text_c(x2 + bw2 / 2, y2 + 7, "COLEÇÃO", 1, 0xFFFFFF);
            snprintf(s, sizeof s, "%d DE %d", fleet_size(), MAX_STAGES);
            text_c(x2 + bw2 / 2, y2 + 18, s, 1, 0xE6D4FF);
        }
        draw_tip(xc, H - 17);
    }
    if (in.back && PAD.on) act = DO_EXIT;
    return act;
}

/* ---- a vitrine da colecao ---- */

static void padlock(int x, int y, uint32_t c)
{
    rrect(x - 3, y - 6, 7, 8, 3, c, c, 1);
    rect(x - 1, y - 4, 3, 5, 0x0D1130, 1);
    rrect(x - 5, y - 1, 11, 8, 1.5f, c, lerp24(c, 0x000000, 0.35f), 1);
    rect(x, y + 1, 1, 3, 0x0D1130, 1);
}
static int draw_hangar(void)
{
    int act = DO_NOTHING;
    char s[40];
    const int n = L.tall ? 2 : 5, m = MAX_STAGES / n, gap = 4, x0 = L.tall ? 8 : 11, top = L.tall ? 45 : 27, foot = L.tall ? 70 : 39;
    const int cw = (W - 2 * x0 - (n - 1) * gap) / n, ch = clampi((H - top - foot - (m - 1) * gap) / m, 24, 58);

    const int mine_n = fleet_size();

    head_c(W / 2, L.tall ? 13 : 7, "COLEÇÃO", 2, 0xFFFFFF, 0xC9A8FF);
    if (fleet_gold()) snprintf(s, sizeof s, "COMPLETA!"); else snprintf(s, sizeof s, "%d DE %d", mine_n, MAX_STAGES);
    if (L.tall) text_c(W / 2, 33, s, 1, fleet_gold() ? 0xFFD23F : 0xB9A8FF); else text_c(W - 48, 11, s, 1, fleet_gold() ? 0xFFD23F : 0xB9A8FF);

    static bool held;                           /* setas do teclado ou do controle passeiam pela vitrine */
    const int d = held || !in.digital ? 0 : (in.dir > 0.5f) - (in.dir < -0.5f);
    held = in.digital && in.dir != 0;
    int go = d ? (sv.pick - 1 + d + MAX_STAGES) % MAX_STAGES + 1 : 0;

    for (int k = 1; k <= MAX_STAGES; k++) {
        const int x = x0 + (k - 1) % n * (cw + gap), y = top + (k - 1) / n * (ch + gap), xc = x + cw / 2, got = bits_on(sv.done[k - 1]);
        const bool mine = k <= mine_n, sel = k == sv.pick, gold = mine && got == MAX_STAGES;
        if (sel) rrect(x - 2, y - 2, cw + 4, ch + 4, 8, 0xFFF3B0, 0xFFB02E, 0.75f + 0.25f * sinf(clock_s * 5));
        rrect(x, y, cw, ch, 6, gold ? 0xFFE27A : (mine ? 0x6C86E8 : 0x343A66), gold ? 0xB87818 : (mine ? 0x2A3A8A : 0x1C2148), 1);
        rrect(x + 1, y + 1, cw - 2, ch - 2, 5, mine ? (sel ? 0x2C3F9C : 0x1D2A6C) : 0x13173A, mine ? 0x0B1034 : 0x0A0C22, 1);
        const int sy = y + (ch - (ch >= 44 ? 17 : 0)) / 2 + (sel && mine ? (int)floorf(1.6f * sinf(clock_s * 3) + 0.5f) : 0);
        draw_skin(&fleet[k - 1], xc, sy, !mine, 0x3A4680);
        if (!mine) padlock(xc, sy, 0xAEB7E6);
        if (ch < 44) { /* celula baixa: so a nave */ }
        else {
            if (text_w(STAGES[k - 1].name, 1) <= cw - 2) text_c(xc, y + ch - 17, STAGES[k - 1].name, 1, gold ? 0xFFE27A : (mine ? 0xFFFFFF : 0x7E88BE));
            for (int i = 0; i < MAX_STAGES; i++) {      /* uma luz para cada fase que a nave ja venceu */
                const int px = xc - MAX_STAGES * 5 / 2 + i * 5;
                rect(px, y + ch - 7, 4, 3, 0x05070F, mine ? 1 : 0.5f);
                if (mine) rect(px, y + ch - 7, 4, 3, sv.done[k - 1] >> i & 1 ? (gold ? 0xFFD23F : 0x7CF29B) : 0x3A4580, 1);
            }
        }
        if (in.tap && inside(in.sx, in.sy, x, y, cw, ch) && inside(in.tx, in.ty, x, y, cw, ch) && !sel) go = k;
    }
    if (go) { sv.pick = (uint8_t)go; save_dirty = true; click(); }

    const int k = sv.pick, bh = 32, bw = L.tall ? W - 28 : clampi(W - 106, 60, 178), bx = L.tall ? 14 : clampi((W - bw) / 2, 92, W), by = L.tall ? H - foot + 4 : H - bh - 4;
    const bool mine = k <= mine_n;
    if (button(bx, by, bw, bh, NULL, 1, mine ? 0x2FAF6A : 0x6A5A9A) || in.act) {
        if (mine) act = DO_FLY; else { sv.pick = (uint8_t)mine_n; save_dirty = true; click(); }     /* trancada: mostra a nave da vez */
    }
    if (mine) {
        text_c(bx + bw / 2, by + 4, "JOGAR", 2, 0xFFFFFF);
        if (bits_on(sv.done[k - 1]) == MAX_STAGES) snprintf(s, sizeof s, "%s - COMPLETA", STAGES[k - 1].name);
        else snprintf(s, sizeof s, "%s - FASE %d", STAGES[k - 1].name, next_for(k));
        text_c(bx + bw / 2, by + 21, s, 1, 0xD6FFE4);
    } else {
        text_c(bx + bw / 2, by + bh / 2 - 9, "VENÇA AS 10 FASES", 1, 0xFFFFFF);
        snprintf(s, sizeof s, "COM A NAVE DO %s", STAGES[k - 2].name);
        text_c(bx + bw / 2, by + bh / 2 + 3, s, 1, 0xE6D4FF);
    }
    if (L.tall ? button(14, by + bh + 5, W - 28, 18, "VOLTAR", 1, 0x3E62C8) : button(18, by + 6, 66, 20, "VOLTAR", 1, 0x3E62C8)) act = DO_TITLE;
    if (in.back) act = DO_TITLE;
    return act;
}

/* ------------------------------------------------------------------ */
/* Recorde e opcoes no cartao                                         */
/* ------------------------------------------------------------------ */

#define SLOT "dados"            /* vira /sdcard/apps_data/micro_invaders/save_dados */

static void save_load(void)
{
    memset(&sv, 0, sizeof sv);
    const int n = lap_load(SLOT, &sv, sizeof sv);
    if (n != (int)sizeof sv && n != OLD_SAVE) {                 /* primeira vez, ou arquivo estragado */
        memset(&sv, 0, sizeof sv);
        sv.sound = 2;
    }
    if (sv.best < 0 || sv.best > 999999) sv.best = 0;
    if (sv.sound > 2) sv.sound = 2;
    if (sv.tilt > 1) sv.tilt = 0;
    if (sv.pick < 1 || sv.pick > MAX_STAGES) sv.pick = 1;
    for (int k = 0; k < MAX_STAGES; k++) sv.done[k] &= ALL_STAGES;
}
static void save_now(void)
{
    save_job = lap_save(SLOT, &sv, sizeof sv);
    /* cartao ocupado: tenta no proximo quadro; sem cartao: desiste e segue o jogo */
    if (save_job != LAP_SD_EBUSY) save_dirty = false;
    if (save_job < 0) save_job = -1;
}
/* O recorde sobe a cada micro abatido, mas so vai ao cartao fora da acao: na pausa,
   entre as fases, no fim da partida, no titulo e ao fechar o jogo */
static void save_pump(void)
{
    if (save_job >= 0 && lap_sd_poll(save_job) != LAP_SD_PENDING) save_job = -1;
    if (save_dirty && save_job < 0 && (state != STATE_PLAYING || paused)) save_now();
}

/* ------------------------------------------------------------------ */
/* O aplicativo                                                       */
/* ------------------------------------------------------------------ */

/* Sai da partida: na colecao, de volta para a vitrine */
static void quit_match(void) { if (hull) to_hangar(); else to_title(); }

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
        if (ok) lap_immersive(true);
        if (ok && state == STATE_TITLE) bake_title();
        else if (ok && state == STATE_HANGAR) bake_fleet();
        else if (ok) {                  /* a tela mudou de tamanho no meio da partida: remonta a onda */
            ship_x = (float)(L.x0 + L.x1) * 0.5f;
            if (playing() && lives > 0) load_stage(stage);
            else {
                dress_stage();
                if (playing()) end_match(false);        /* era a ultima nave explodindo */
            }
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

    if (demo && in.any) { to_title(); eat_tap = finger.down; memset(&in, 0, sizeof in); }
    if (state != STATE_TITLE) title_since = now_ms;
    else if (now_ms - last_input > 25000 && now_ms - title_since > 25000) {     /* ninguem mexe: o jogo se mostra */
        const int keep = start_stage;
        demo = true;
        hull = 0;
        demo_t = 0;
        start_match(1 + irnd(MAX_STAGES));
        start_stage = keep;
    }
    if (playing() && !demo) {
        if (paused) { if (in.pause || in.act) paused = in.pulse = false; else if (in.back) { quit_match(); in.tap = false; } }
        else if (in.pause || in.back) paused = true;
        if (paused && mus_ready && music_on && in.any) lap_mixer_clear(LAP_MIX_MUSIC);
    }
    if (!paused && state != STATE_TITLE && state != STATE_HANGAR) update_game(dt);
    audio_pump();
    save_pump();
    lap_keep_awake((playing() && !paused && !demo) || now_ms - last_input < 60000);    /* parado no menu a tela pode apagar */

    cv = fb;
    clip_all();
    memcpy(fb, scene, (size_t)W * (size_t)H * sizeof(*fb));
    int act = DO_NOTHING;
    if (state == STATE_TITLE) act = draw_title();
    else if (state == STATE_HANGAR) act = draw_hangar();
    else {
        draw_world();                   /* a tela do micro, na memoria de video dele... */
        draw_banner();
        scan_out();                     /* ...e dali para o quadro, pelo circuito de video dele */
        draw_guest();
        if (vflash > 0) vflash--;
        if (shake_t > 0) {              /* tremida: desloca a imagem da arena */
            const int dx = (int)(sinf(clock_s * 90) * 2.6f);
            if (dx) for (int y = L.y0; y < L.y1; y++) memmove(fb + y * W + L.x0 + (dx > 0 ? dx : 0), fb + y * W + L.x0 - (dx < 0 ? dx : 0), (size_t)(L.x1 - L.x0 - abs(dx)) * sizeof(*fb));
        }
        if (state == STATE_READY && state_t < 0.26f) tube_power(state_t / 0.26f * state_t / 0.26f);
        if (state == STATE_CLEAR && state_t > 2.0f) { const float k = clampf(1 - (state_t - 2.0f) / 0.32f, 0, 1); tube_power(k * k); }
        draw_hud();
        if (in.dir < -0.3f && playing() && !paused && !demo) draw_pad_button(L.lx, -1, true);
        if (in.dir > 0.3f && playing() && !paused && !demo) draw_pad_button(L.rx, 1, true);
        if (paused) act = draw_pause();
        else if (!playing()) act = draw_end();
    }
    lap_image(0, 0, cols, rows, fb, W, H, ++serial);

    switch (act) {
    case DO_START:  click(); demo = false; start_match(state == STATE_TITLE ? start_stage : (state == STATE_GAMEOVER ? stage : (hull ? next_for(hull) : 1))); break;
    case DO_RESUME: click(); paused = false; break;
    case DO_TITLE:  click(); quit_match(); break;
    case DO_HANGAR: click(); to_hangar(); break;
    case DO_FLY:                        /* da vitrine, ou da vitoria: joga com a nave escolhida, de onde ela parou */
        click();
        hull = sv.pick;
        start_match(next_for(hull));
        break;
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
    stage = 1;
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
    if (save_dirty) save_now();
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
    if (k == LAP_KEY_ENTER || (k == LAP_KEY_CHAR && (ch == ' ' || ch == 'e')) || (k == LAP_KEY_UP && playing())) { key_act = true; return true; }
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

/* Icone colorido: um micro zangado e a nave. Cada bloco de 2x3 pontos mostra so duas cores.
   SDK antigo usa o desenho em letras, abaixo. */
#ifdef LAP_ICON_PX
LAP_ICON_PX("...ff..........ff...",
            ".....f........f.....",
            "......ff....ff......",
            "..7777777777777777..",
            "..7444444444444447..",
            "..7444444444444447..",
            "..74bb44444444bb47..",
            "..744bbb4444bbb447..",
            "..7444bb4444bb4447..",
            "..7444444444444447..",
            "..74b4b4b44b4b4b47..",
            "..744b4b4bb4b4b447..",
            "..7777777777777777..",
            "...77..........77...",
            "..77............77..",
            ".........ff.........",
            ".......cffffc.......",
            ".....cccffffccc.....");
#endif

LAP_GROUP(LAP_GROUP_USER);
LAP_APP(
    .id = "micro_invaders", .name = "MICRO INVADERS", .sub = "10 geracoes space invaders",
    .version = "3.2.0", .author = "wmo586, Gemini & Claude", .icon = LAP_ICON_STAR,
    .color = LAP_CYAN,
    .icon_art = { "  \\   /   ", " .-----.  ", " |\\ /|o|  ", " |vvv|:|  ", " '-----'  ", "    ^     " },
    .enter = enter, .leave = leave, .draw = draw, .key = key, .touch = touch
);
