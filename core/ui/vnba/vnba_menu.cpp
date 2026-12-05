// DOLPHIN BLUE - RECOMP: launcher and pause menu (see vnba_menu.h). Emulator-independent part.
// Same menu as Virtua NBA - Recomp (drawing engine ported from Planet Harriers - Recomp, same author):
// a premultiplied RGBA canvas drawn on the CPU with anti-aliased shapes and stb_truetype text.
// Look: deep-sea panels, aqua / sunlight-gold accents, light rays, bubbles and a dolphin.
#include "vnba_menu.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <iterator>
typedef uint8_t u8;
typedef uint32_t u32;
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"
#include "fonts_embed.h"

namespace {

VnbaMenuHost *host;
// ---------------------------------------------------------------- colours
struct Col { float r, g, b; };
// kOrange is the accent colour (sea cyan here), kGold the highlight (sunlight)
const Col kGold = { 255, 220, 120 }, kOrange = { 0, 176, 255 }, kHolo = { 120, 226, 255 },
	kText = { 226, 238, 246 }, kDim = { 124, 154, 178 }, kPanelTop = { 6, 30, 56 }, kPanelBot = { 2, 8, 22 },
	kFrame = { 10, 36, 64 }, kBlack = { 0, 0, 0 }, kSand = { 196, 170, 116 }, kDeep = { 1, 10, 28 };
Col mix(Col a, Col b, float t) { return Col{ a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }

// ---------------------------------------------------------------- canvas
std::vector<u32> canvas;
u32 *C; int CW, CH;
float S;	// layout units: the layout is made for 720 lines

inline void blend(int x, int y, Col c, float a)	// a = coverage * opacity, 0..1
{
	if (x < 0 || y < 0 || x >= CW || y >= CH || a <= 0.002f) return;
	if (a > 1) a = 1;
	u32 d = C[y * CW + x];
	float k = 1 - a;
	int r = (int)(c.r * a + (d & 255) * k + 0.5f), g = (int)(c.g * a + ((d >> 8) & 255) * k + 0.5f),
		b = (int)(c.b * a + ((d >> 16) & 255) * k + 0.5f), al = (int)(255 * a + (d >> 24) * k + 0.5f);
	r = std::min(r, 255); g = std::min(g, 255); b = std::min(b, 255); al = std::min(al, 255);
	C[y * CW + x] = (u32)r | (u32)g << 8 | (u32)b << 16 | (u32)al << 24;
}
float rr_cov(float px, float py, float x, float y, float w, float h, float rad)	// rounded-rect coverage
{
	float cx = px < x + rad ? x + rad : px > x + w - rad ? x + w - rad : px;
	float cy = py < y + rad ? y + rad : py > y + h - rad ? y + h - rad : py;
	float dx = px - cx, dy = py - cy;
	if (dx == 0 && dy == 0) {
		float e = std::min(std::min(px - x, x + w - px), std::min(py - y, y + h - py));
		return e >= 0.5f ? 1 : e + 0.5f > 0 ? e + 0.5f : 0;
	}
	float dist = rad - std::sqrt(dx * dx + dy * dy);
	return dist >= 0.5f ? 1 : dist + 0.5f > 0 ? dist + 0.5f : 0;
}
void rrect_v(float x, float y, float w, float h, float rad, Col c0, float a0, Col c1, float a1)
{
	int ix0 = (int)std::floor(x), iy0 = (int)std::floor(y), ix1 = (int)std::ceil(x + w), iy1 = (int)std::ceil(y + h);
	for (int py = std::max(iy0, 0); py < std::min(iy1, CH); py++) {
		float t = h > 1 ? (py + 0.5f - y) / h : 0; t = std::clamp(t, 0.f, 1.f);
		Col c = mix(c0, c1, t); float a = a0 + (a1 - a0) * t;
		for (int px = std::max(ix0, 0); px < std::min(ix1, CW); px++) {
			float cov;
			if (rad > 0) cov = rr_cov(px + 0.5f, py + 0.5f, x, y, w, h, rad);
			else { float e = std::min(std::min(px + 1 - x, x + w - px), std::min(py + 1 - y, y + h - py)); cov = e < 1 ? (e > 0 ? e : 0) : 1; }
			blend(px, py, c, cov * a);
		}
	}
}
void rrect_h(float x, float y, float w, float h, float rad, Col c0, float a0, Col c1, float a1)
{
	int ix0 = (int)std::floor(x), iy0 = (int)std::floor(y), ix1 = (int)std::ceil(x + w), iy1 = (int)std::ceil(y + h);
	for (int px = std::max(ix0, 0); px < std::min(ix1, CW); px++) {
		float t = w > 1 ? (px + 0.5f - x) / w : 0; t = std::clamp(t, 0.f, 1.f);
		Col c = mix(c0, c1, t); float a = a0 + (a1 - a0) * t;
		for (int py = std::max(iy0, 0); py < std::min(iy1, CH); py++) blend(px, py, c, rr_cov(px + 0.5f, py + 0.5f, x, y, w, h, rad) * a);
	}
}
void rrect(float x, float y, float w, float h, float rad, Col c, float a) { rrect_v(x, y, w, h, rad, c, a, c, a); }
void rrect_line(float x, float y, float w, float h, float rad, float th, Col c, float a)
{
	int ix0 = (int)std::floor(x), iy0 = (int)std::floor(y), ix1 = (int)std::ceil(x + w), iy1 = (int)std::ceil(y + h);
	for (int py = std::max(iy0, 0); py < std::min(iy1, CH); py++) for (int px = std::max(ix0, 0); px < std::min(ix1, CW); px++) {
		float o = rr_cov(px + 0.5f, py + 0.5f, x, y, w, h, rad);
		float i = rr_cov(px + 0.5f, py + 0.5f, x + th, y + th, w - 2 * th, h - 2 * th, rad > th ? rad - th : 0);
		blend(px, py, c, (o - i) * a);
	}
}
void disc(float cx, float cy, float r, Col c, float a) { rrect(cx - r, cy - r, 2 * r, 2 * r, r, c, a); }
void ring(float cx, float cy, float r, float th, Col c, float a)	// circle outline
{
	for (int y = (int)(cy - r) - 1; y <= (int)(cy + r) + 1; y++) for (int x = (int)(cx - r) - 1; x <= (int)(cx + r) + 1; x++) {
		float d = std::sqrt((x + 0.5f - cx) * (x + 0.5f - cx) + (y + 0.5f - cy) * (y + 0.5f - cy));
		float cov = std::clamp(th / 2 + 0.5f - std::fabs(d - r), 0.f, 1.f);
		if (cov > 0) blend(x, y, c, cov * a);
	}
}
void tri(float cx, float cy, float r, int dir, Col c, float a)	// triangle pointing left (-1) / right (+1)
{
	for (int y = (int)(cy - r) - 1; y <= (int)(cy + r) + 1; y++) for (int x = (int)(cx - r) - 1; x <= (int)(cx + r) + 1; x++) {
		float py = y + 0.5f - cy, px = (x + 0.5f - cx) * dir;
		float w = (r - px) * 0.5f;
		if (px < -r * 0.8f - 0.5f || px > r + 0.5f) continue;
		float cov = std::min(std::min(w - std::fabs(py) + 0.5f, px + r * 0.8f + 0.5f), 1.f);
		if (cov > 0) blend(x, y, c, cov * a);
	}
}
void hline(float x0, float x1, float y, Col c, float a) { for (int x = (int)x0; x < (int)x1; x++) blend(x, (int)y, c, a); }
void line(float x0, float y0, float x1, float y1, float th, Col c, float a)	// anti-aliased thick line
{
	float minx = std::min(x0, x1) - th, maxx = std::max(x0, x1) + th, miny = std::min(y0, y1) - th, maxy = std::max(y0, y1) + th;
	float dx = x1 - x0, dy = y1 - y0, len2 = dx * dx + dy * dy;
	if (len2 <= 0) return;
	for (int y = std::max((int)miny, 0); y <= std::min((int)maxy, CH - 1); y++) for (int x = std::max((int)minx, 0); x <= std::min((int)maxx, CW - 1); x++) {
		float px = x + 0.5f - x0, py = y + 0.5f - y0;
		float t = std::clamp((px * dx + py * dy) / len2, 0.f, 1.f);
		float ex = px - t * dx, ey = py - t * dy;
		float cov = std::clamp(th / 2 + 0.5f - std::sqrt(ex * ex + ey * ey), 0.f, 1.f);
		if (cov > 0) blend(x, y, c, cov * a);
	}
}

// ---------------------------------------------------------------- text
enum { F_TITLE, F_BODY, F_BOLD, F_N };
stbtt_fontinfo font[F_N]; bool fonts_ok;
struct Glyph { u8 *bm; int w, h, xo, yo; float adv; bool done; };
struct GSet { int f, px; float scale; int asc; Glyph g[256 + 16]; };
std::vector<GSet *> gsets;
const int extra_cp[16] = { 0x2013, 0x2014, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2026, 0x2190, 0x2191, 0x2192, 0x2193, 0x25b2, 0x25b6, 0x25bc, 0x25c0 };
int gidx(int cp) { if (cp < 256) return cp; for (int i = 0; i < 16; i++) if (extra_cp[i] == cp) return 256 + i; return '?'; }
void fonts_init()
{
	if (fonts_ok) return;
	const unsigned char *d[F_N] = { font_title, font_body, font_bold };
	for (int i = 0; i < F_N; i++) stbtt_InitFont(&font[i], d[i], stbtt_GetFontOffsetForIndex(d[i], 0));
	fonts_ok = true;
}
GSet *gset(int f, int px)
{
	for (GSet *s : gsets) if (s->f == f && s->px == px) return s;
	if (gsets.size() >= 48) {	// window resized many times: drop the oldest
		GSet *o = gsets.front();
		for (Glyph& g : o->g) if (g.bm) stbtt_FreeBitmap(g.bm, nullptr);
		delete o; gsets.erase(gsets.begin());
	}
	GSet *s = new GSet{}; s->f = f; s->px = px;
	s->scale = stbtt_ScaleForPixelHeight(&font[f], (float)px);
	int asc, desc, gap; stbtt_GetFontVMetrics(&font[f], &asc, &desc, &gap); s->asc = (int)(asc * s->scale + 0.5f);
	gsets.push_back(s); return s;
}
Glyph *glyph(GSet *s, int cp)
{
	int i = gidx(cp); Glyph *g = &s->g[i];
	if (!g->done) {
		int code = i < 256 ? i : extra_cp[i - 256], adv, lsb;
		stbtt_GetCodepointHMetrics(&font[s->f], code, &adv, &lsb); g->adv = adv * s->scale;
		g->bm = stbtt_GetCodepointBitmap(&font[s->f], s->scale, s->scale, code, &g->w, &g->h, &g->xo, &g->yo);
		g->done = true;
	}
	return g;
}
int utf8(const char **p)
{
	const unsigned char *s = (const unsigned char *)*p; int c = *s;
	if (c < 0x80) { *p += 1; return c; }
	if ((c & 0xe0) == 0xc0 && s[1]) { *p += 2; return ((c & 31) << 6) | (s[1] & 63); }
	if ((c & 0xf0) == 0xe0 && s[1] && s[2]) { *p += 3; return ((c & 15) << 12) | ((s[1] & 63) << 6) | (s[2] & 63); }
	*p += 1; return '?';
}
float text_w(int f, int px, const char *s, float track)
{
	GSet *g = gset(f, px); float w = 0; int n = 0;
	while (*s) { w += glyph(g, utf8(&s))->adv + track; n++; }
	return n ? w - track : 0;
}
// y = top of the line box; align 0 left, 1 centre, 2 right; returns the width
float text(int f, int px, float x, float y, const char *s, Col c, float a, int align, float track)
{
	GSet *g = gset(f, px); float w = text_w(f, px, s, track);
	if (align == 1) x -= w / 2; else if (align == 2) x -= w;
	float pen = x; int base = (int)(y + g->asc);
	while (*s) {
		Glyph *gl = glyph(g, utf8(&s));
		int ox = (int)std::floor(pen + 0.5f) + gl->xo, oy = base + gl->yo;
		for (int j = 0; j < gl->h; j++) for (int i = 0; i < gl->w; i++) {
			u8 v = gl->bm[j * gl->w + i]; if (v) blend(ox + i, oy + j, c, a * v / 255.0f);
		}
		pen += gl->adv + track;
	}
	return w;
}
void text_glow(int f, int px, float x, float y, const char *s, Col c, Col glow, float ga, int align, float track, int rad)
{
	for (int dy = -rad; dy <= rad; dy += 2) for (int dx = -rad; dx <= rad; dx += 2) {
		float d = std::sqrt((float)(dx * dx + dy * dy)); if (d > rad || (!dx && !dy)) continue;
		text(f, px, x + dx, y + dy, s, glow, ga * (1 - d / (rad + 1)), align, track);
	}
	text(f, px, x, y, s, c, 1, align, track);
	if (f == F_TITLE) text(f, px, x + px / 36.0f, y, s, c, 1, align, track);
}
// shorten a value with ".." until it fits
std::string fit(int f, int px, std::string s, float maxw)
{
	while (s.size() > 4 && text_w(f, px, s.c_str(), 0) > maxw) { s.resize(s.size() - 3); s += ".."; }
	return s;
}

// ---------------------------------------------------------------- language
bool english() { return host->english(); }
#define T(es, en) (english() ? (en) : (es))

// ---------------------------------------------------------------- state
VnbaMenuScreen screen = VnbaMenuScreen::Pause;
int page = -1, sel, launchSel;
bool subSettings;	// launcher -> settings pages
std::string toastMsg; double toastUntil;
float selBox[4];	// selected item in canvas coordinates: pulsed by the host every frame
std::string lastSig;

enum { P_GAME, P_VIDEO, P_AUDIO, P_CHEATS, P_SYSTEM, P_N };
enum { K_ACTION, K_CHOICE, K_TOGGLE, K_SLIDER, K_INFO };
struct Row { int id, kind, arg; };

int firstPage() { return screen == VnbaMenuScreen::Pause ? P_GAME : P_VIDEO; }
bool pageShown(int p) { return p >= firstPage() && (p != P_CHEATS || screen == VnbaMenuScreen::Pause); }	// no game loaded in the launcher
int stepPage(int p, int d) { do p = (p + d + P_N) % P_N; while (!pageShown(p)); return p; }

int rows(int p, Row *r)
{
	int n = 0;
	auto add = [&](int id, int kind, int arg = 0) { if (host->hasRow((VnbaRow)id)) r[n++] = { id, kind, arg }; };
	switch (p) {
	case P_GAME:
		add(VR_CONTINUE, K_ACTION); add(VR_RESET, K_ACTION); add(VR_SAVE, K_ACTION); add(VR_LOAD, K_ACTION);
		add(VR_SLOT, K_CHOICE); add(VR_QUIT, K_ACTION); break;
	case P_VIDEO:
		add(VR_RES, K_CHOICE); add(VR_WIDE, K_TOGGLE); add(VR_FXAA, K_TOGGLE); add(VR_SORT, K_TOGGLE); add(VR_API, K_CHOICE);
		add(VR_VSYNC, K_TOGGLE); add(VR_FULL, K_TOGGLE); add(VR_FPS, K_TOGGLE); break;
	case P_AUDIO:
		add(VR_VOL, K_SLIDER); add(VR_LATENCY, K_CHOICE); break;
	case P_CHEATS:
		for (int i = 0; i < host->cheatCount() && n < 9; i++) add(VR_CHEAT, K_TOGGLE, i);
		if (n == 0) r[n++] = { VR_NOCHEATS, K_INFO, 0 };
		break;
	case P_SYSTEM:
		add(VR_REGION, K_CHOICE); add(VR_GAMELANG, K_CHOICE); add(VR_FREEPLAY, K_TOGGLE);
		add(VR_LANG, K_CHOICE); add(VR_SHOWL, K_TOGGLE); add(VR_ADVANCED, K_ACTION); break;
	}
	if (n == 0) r[n++] = { VR_NOCHEATS, K_INFO, 0 };
	return n;
}

const char *pageName(int p)
{
	switch (p) {
	case P_GAME: return T("PARTIDA", "GAME");
	case P_VIDEO: return T("VÍDEO", "VIDEO");
	case P_AUDIO: return "AUDIO";
	case P_CHEATS: return T("TRUCOS", "CHEATS");
	default: return T("SISTEMA", "SYSTEM");
	}
}
std::string rowLabel(const Row& r)
{
	switch (r.id) {
	case VR_CONTINUE: return T("Continuar", "Resume");
	case VR_RESET: return T("Reiniciar la partida", "Reset the game");
	case VR_SAVE: return T("Guardar estado", "Save state");
	case VR_LOAD: return T("Cargar estado", "Load state");
	case VR_SLOT: return T("Ranura de estado", "State slot");
	case VR_QUIT: return T("Salir al escritorio", "Quit to desktop");
	case VR_RES: return T("Resolución interna", "Internal resolution");
	case VR_WIDE: return T("Panorámico 16:9", "Widescreen 16:9");
	case VR_FXAA: return T("Antialiasing (FXAA)", "Antialiasing (FXAA)");
	case VR_SORT: return T("Transparencias precisas", "Accurate transparency");
	case VR_API: return T("Gráficos", "Graphics API");
	case VR_VSYNC: return T("Sincronización vertical", "Vertical sync");
	case VR_FULL: return T("Pantalla completa", "Fullscreen");
	case VR_FPS: return T("Mostrar FPS", "Show FPS");
	case VR_VOL: return T("Volumen", "Volume");
	case VR_LATENCY: return T("Latencia del audio", "Audio latency");
	case VR_CHEAT: return host->cheatName(r.arg);
	case VR_NOCHEATS: return T("No hay trucos para este juego", "No cheats for this game");
	case VR_REGION: return T("Región", "Region");
	case VR_LANG: return "Idioma del menú / Menu language";
	case VR_GAMELANG: return T("Idioma del juego", "Game language");
	case VR_FREEPLAY: return T("Partida gratis (free play)", "Free play");
	case VR_SHOWL: return T("Mostrar el lanzador al iniciar", "Show the launcher at start");
	case VR_ADVANCED: return T("Ajustes avanzados (mandos, online...)", "Advanced settings (controls, online...)");
	}
	return "";
}
const char *rowHelp(const Row& r)
{
	bool pause = screen == VnbaMenuScreen::Pause;
	switch (r.id) {
	case VR_CONTINUE: return T("Vuelve a la partida.", "Back to the game.");
	case VR_RESET: return T("Vuelve a empezar desde el arranque, como el botón de reset de la máquina.", "Starts again from boot, like the cabinet's reset button.");
	case VR_SAVE: return T("Guarda la partida tal como está en la ranura elegida.", "Saves the game exactly as it is in the selected slot.");
	case VR_LOAD: return T("Recupera la partida guardada en la ranura elegida.", "Restores the game saved in the selected slot.");
	case VR_SLOT: return T("Hay 10 ranuras para estados guardados.", "There are 10 slots for saved states.");
	case VR_QUIT: return T("Guarda los ajustes y cierra el programa.", "Saves the settings and closes the program.");
	case VR_RES: return T("Multiplica los 640x480 de la placa. Steam Deck y Legion Go S usan justo la altura de su pantalla.", "Multiplies the board's 640x480. Steam Deck and Legion Go S use exactly their screen height.");
	case VR_WIDE: return pause ? T("Dibuja lo que queda fuera del 4:3 y estira los fondos 2D. Cambiarlo reinicia la partida.", "Draws what lies outside 4:3 and stretches the 2D backdrops. Changing it resets the game.")
	                          : T("Dibuja lo que queda fuera del 4:3 y estira los fondos 2D a todo lo ancho.", "Draws what lies outside 4:3 and stretches the 2D backdrops to the full width.");
	case VR_FXAA: return T("Suaviza los bordes al mostrar la imagen. Con DirectX 11 y OpenGL.", "Smooths edges when the picture is shown. With DirectX 11 and OpenGL.");
	case VR_SORT: return T("Ordena las transparencias píxel a píxel como la placa real (agua, humo, explosiones).", "Sorts transparency per pixel like the real board (water, smoke, explosions).");
	case VR_API: return T("Cambia el motor gráfico. Si uno da problemas en tu PC, prueba otro.", "Changes the graphics backend. If one misbehaves on your PC, try another.");
	case VR_VSYNC: return T("Evita el desgarro de la imagen.", "Avoids screen tearing.");
	case VR_FULL: return T("También con F11 o Alt+Intro.", "Also with F11 or Alt+Enter.");
	case VR_FPS: return T("Muestra los fotogramas por segundo en una esquina.", "Shows the frames per second in a corner.");
	case VR_VOL: return T("Volumen general del juego.", "Overall game volume.");
	case VR_LATENCY: return T("Más bajo = sonido más inmediato; súbelo si se oyen cortes.", "Lower = more immediate sound; raise it if the sound crackles.");
	case VR_CHEAT: return T("Se aplica al momento. Los trucos se desactivan al jugar online.", "Applies immediately. Cheats are disabled when playing online.");
	case VR_NOCHEATS: return "";
	case VR_REGION: return pause ? T("Zona de la placa (ajustes del juego). Cambiarlo reinicia la partida.", "The board's area (game settings). Changing it resets the game.")
	                            : T("Zona de la placa (ajustes del juego).", "The board's area (game settings).");
	case VR_LANG: return T("Idioma de los menús de este programa.", "Language of this program's menus.");
	case VR_GAMELANG: return pause ? T("Textos del juego: japonés, inglés, español, portugués o italiano. Cambiarlo reinicia la partida.", "Game texts: Japanese, English, Spanish, Portuguese or Italian. Changing it resets the game.")
	                              : T("Textos del juego: japonés, inglés, español, portugués o italiano.", "Game texts: Japanese, English, Spanish, Portuguese or Italian.");
	case VR_FREEPLAY: return pause ? T("Jugar sin meter monedas. Cambiarlo reinicia la partida.", "Play without inserting coins. Changing it resets the game.")
	                              : T("Jugar sin meter monedas.", "Play without inserting coins.");
	case VR_SHOWL: return T("Si no, el juego arranca directamente (Tab o el botón de menú abren este menú).", "Otherwise the game starts directly (Tab or the menu button open this menu).");
	case VR_ADVANCED: return T("Asignar botones, juego online (GGPO) y el resto de opciones de Flycast.", "Button mapping, online play (GGPO) and Flycast's other options.");
	}
	return "";
}

void toast(const std::string& msg) { if (!msg.empty()) { toastMsg = msg; toastUntil = host->time() + 2.5; } }
void change(const Row& r, int d) { toast(host->change((VnbaRow)r.id, r.arg, d)); }
void activate(const Row& r)
{
	if (r.kind == K_ACTION) toast(host->action((VnbaRow)r.id));
	else change(r, 0);
}

void key(int k)
{
	if (k == VNK_NONE) return;
	if (screen == VnbaMenuScreen::Launcher && !subSettings) {	// Start / Settings / Quit
		if (k == VNK_UP) launchSel = (launchSel + 2) % 3;
		else if (k == VNK_DOWN) launchSel = (launchSel + 1) % 3;
		else if (k == VNK_OK) {
			if (launchSel == 0) { subSettings = false; page = -1; host->startGame(); }
			else if (launchSel == 1) { subSettings = true; page = P_VIDEO; sel = 0; }
			else host->quit();
		}
		else if (k == VNK_BACK) launchSel = 2;
		return;
	}
	Row r[12]; int n = rows(page, r);
	sel = std::clamp(sel, 0, n - 1);
	switch (k) {
	case VNK_UP: sel = (sel + n - 1) % n; break;
	case VNK_DOWN: sel = (sel + 1) % n; break;
	case VNK_PREV: case VNK_NEXT:
		page = stepPage(page, k == VNK_NEXT ? 1 : -1); sel = 0;
		break;
	case VNK_LEFT: case VNK_RIGHT:
		if (r[sel].kind == K_ACTION || r[sel].kind == K_INFO) key(k == VNK_LEFT ? VNK_PREV : VNK_NEXT);
		else change(r[sel], k == VNK_LEFT ? -1 : 1);
		break;
	case VNK_OK:
		if (r[sel].kind != K_INFO) activate(r[sel]);
		break;
	case VNK_BACK:
		if (screen == VnbaMenuScreen::Launcher) { subSettings = false; launchSel = 1; }
		else host->resume();
		break;
	}
}

// ---------------------------------------------------------------- drawing
// filled polygon, anti-aliased by 4x4 supersampling (small shapes only)
void poly(const float *pts, int n, Col c, float a)
{
	float minx = 1e9f, maxx = -1e9f, miny = 1e9f, maxy = -1e9f;
	for (int i = 0; i < n; i++) { minx = std::min(minx, pts[2 * i]); maxx = std::max(maxx, pts[2 * i]); miny = std::min(miny, pts[2 * i + 1]); maxy = std::max(maxy, pts[2 * i + 1]); }
	auto inside = [&](float x, float y) {
		bool in = false;
		for (int i = 0, j = n - 1; i < n; j = i++) {
			float xi = pts[2 * i], yi = pts[2 * i + 1], xj = pts[2 * j], yj = pts[2 * j + 1];
			if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) in = !in;
		}
		return in;
	};
	for (int y = std::max((int)miny - 1, 0); y <= std::min((int)maxy + 1, CH - 1); y++)
		for (int x = std::max((int)minx - 1, 0); x <= std::min((int)maxx + 1, CW - 1); x++) {
			int k = 0;
			for (int sy = 0; sy < 4; sy++) for (int sx = 0; sx < 4; sx++) k += inside(x + (sx + 0.5f) / 4, y + (sy + 0.5f) / 4);
			if (k) blend(x, y, c, a * k / 16.f);
		}
}
// a leaping dolphin (side view, facing right), body length 2r, centred on cx, cy
void dolphin(float cx, float cy, float r, float a)
{
	static const float shape[] = {	// unit coordinates, nose at +x
		1.00f, 0.06f, 0.90f, -0.04f, 0.78f, -0.14f, 0.58f, -0.22f, 0.32f, -0.27f, 0.20f, -0.30f, 0.06f, -0.52f,
		0.00f, -0.50f, 0.02f, -0.30f, -0.22f, -0.24f, -0.46f, -0.15f, -0.66f, -0.06f, -0.80f, -0.24f, -0.98f, -0.34f,
		-0.88f, -0.08f, -0.86f, 0.02f, -1.00f, 0.22f, -0.80f, 0.16f, -0.66f, 0.06f, -0.40f, 0.12f, -0.10f, 0.17f,
		0.06f, 0.20f, -0.06f, 0.40f, 0.04f, 0.40f, 0.22f, 0.20f, 0.50f, 0.16f, 0.72f, 0.12f, 0.88f, 0.10f,
	};
	const int n = (int)(sizeof(shape) / sizeof(shape[0]) / 2);
	const float tilt = -0.32f, ct = std::cos(tilt), st = std::sin(tilt);	// leaping upwards
	float p[2 * n], sh[2 * n];
	for (int i = 0; i < n; i++) {
		float x = shape[2 * i] * r, y = shape[2 * i + 1] * r * 1.1f;
		p[2 * i] = cx + x * ct - y * st; p[2 * i + 1] = cy + x * st + y * ct;
		sh[2 * i] = p[2 * i] + 5 * S; sh[2 * i + 1] = p[2 * i + 1] + 7 * S;
	}
	poly(sh, n, kBlack, a * 0.35f);
	poly(p, n, Col{ 70, 150, 210 }, a);
	// lighter belly: the same outline squeezed towards the lower edge
	for (int i = 0; i < n; i++) {
		float x = shape[2 * i] * r * 0.86f, y = (std::max(shape[2 * i + 1], 0.f) * 0.9f + 0.05f) * r * 1.1f;
		sh[2 * i] = cx + x * ct - y * st; sh[2 * i + 1] = cy + x * st + y * ct;
	}
	poly(sh, n, Col{ 190, 228, 245 }, a * 0.85f);
	float ex = 0.70f * r, ey = -0.06f * r;	// eye
	disc(cx + ex * ct - ey * st, cy + ex * st + ey * ct, std::max(2.f, r * 0.035f), kDeep, a);
}
void bubble(float cx, float cy, float r, float a)
{
	ring(cx, cy, r, std::max(1.f, r * 0.18f), kHolo, a * 0.55f);
	disc(cx - r * 0.35f, cy - r * 0.35f, r * 0.22f, Col{ 255, 255, 255 }, a * 0.6f);
}
void backdrop(double t)	// launcher: under the sea, light rays from the surface, bubbles, sunken city, sand
{
	for (int y = 0; y < CH; y++) {
		float k = (float)y / CH; Col c = mix(Col{ 8, 70, 120 }, kDeep, std::pow(k, 0.8f));
		u32 px = (u32)c.r | (u32)c.g << 8 | (u32)c.b << 16 | 0xff000000u;
		for (int x = 0; x < CW; x++) C[y * CW + x] = px;
	}
	// surface shimmer
	for (int x = 0; x < CW; x++) {
		float w = 6 * S + 4 * S * std::sin(x * 0.02f / S + (float)t);
		for (int y = 0; y < (int)w; y++) blend(x, y, Col{ 160, 230, 255 }, 0.18f * (1 - y / w));
	}
	// light rays slanting down from the surface
	for (int s = 0; s < 6; s++) {
		float sx = CW * (0.08f + 0.17f * s) + std::sin((float)t * 0.3f + s * 1.7f) * CW * 0.03f;
		float top = CW * (0.012f + 0.006f * (s % 3)), slope = 0.28f;
		for (int y = 0; y < (int)(CH * 0.85f); y++) {
			float u = (float)y / CH, half = top + CW * 0.05f * u, xc = sx + y * slope;
			for (int x = (int)(xc - half); x < (int)(xc + half); x++) {
				float e = 1 - std::fabs(x - xc) / half;
				blend(x, y, Col{ 170, 235, 255 }, 0.07f * e * e * (1 - u));
			}
		}
	}
	// sunken city: dark tower silhouettes on the right
	float base = CH * 0.86f;
	static const float towers[][3] = { { 0.56f, 0.05f, 0.30f }, { 0.62f, 0.045f, 0.42f }, { 0.68f, 0.06f, 0.55f }, { 0.75f, 0.05f, 0.38f },
		{ 0.81f, 0.07f, 0.62f }, { 0.89f, 0.05f, 0.46f }, { 0.95f, 0.06f, 0.34f } };
	for (const auto& tw : towers) {
		float x = CW * tw[0], w = CW * tw[1], h = CH * tw[2];
		rrect_v(x, base - h, w, h, 0, Col{ 6, 40, 70 }, 0.55f, Col{ 2, 14, 30 }, 0.85f);
		for (float wy = base - h + 14 * S; wy < base - 10 * S; wy += 22 * S)	// windows
			for (float wx = x + 8 * S; wx < x + w - 10 * S; wx += 16 * S)
				rrect(wx, wy, 6 * S, 10 * S, 1 * S, Col{ 90, 180, 220 }, 0.10f);
	}
	// sea bed: sand dunes
	for (int x = 0; x < CW; x++) {
		float h = CH * 0.10f + CH * 0.025f * std::sin(x * 0.006f / S) + CH * 0.012f * std::sin(x * 0.019f / S + 1);
		for (int y = (int)(CH - h); y < CH; y++) blend(x, y, mix(kSand, Col{ 70, 60, 40 }, (y - (CH - h)) / h), 0.55f);
	}
	// rising bubbles (deterministic: the canvas is redrawn only when something changes)
	for (int i = 0; i < 26; i++) {
		float bx = CW * (0.03f + std::fmod(0.5f + i * 0.7548777f, 1.f) * 0.94f), by = CH * (0.08f + std::fmod(0.5f + i * 0.5698403f, 1.f) * 0.72f);
		bubble(bx, by, (4 + (i * 7) % 9) * S, 0.8f);
	}
	for (int x = 0; x < CW; x++) for (int k = 0; k < 3; k++) blend(x, (int)(CH * 0.86f) - k, kHolo, 0.10f - k * 0.03f);
}
void panel(float x, float y, float w, float h)
{
	rrect(x + 6 * S, y + 10 * S, w, h, 18 * S, kBlack, 0.35f);
	rrect_v(x, y, w, h, 16 * S, kPanelTop, 238 / 255.0f, kPanelBot, 246 / 255.0f);
	rrect_line(x, y, w, h, 16 * S, 1.5f * S, kHolo, 0.28f);
	rrect_h(x + 24 * S, y, w - 48 * S, 2 * S, 1 * S, kOrange, 0.0f, kGold, 0.9f);
}
void chip(float x, float y, const char *keyName, const char *label, float *adv)
{
	int px = (int)(24 * S); bool arrows = !strcmp(keyName, "<>");
	float kw = arrows ? 56 * S : text_w(F_BOLD, px, keyName, 0) + 18 * S;
	rrect(x, y, kw, 32 * S, 8 * S, kFrame, 1); rrect_line(x, y, kw, 32 * S, 8 * S, 1.2f * S, kHolo, 0.7f);
	if (arrows) { tri(x + 18 * S, y + 16 * S, 7 * S, -1, kHolo, 1); tri(x + kw - 18 * S, y + 16 * S, 7 * S, 1, kHolo, 1); }
	else text(F_BOLD, px, x + kw / 2, y + 3 * S, keyName, kHolo, 1, 1, 0);
	float lw = text(F_BODY, px, x + kw + 10 * S, y + 3 * S, label, kText, 0.9f, 0, 0);
	*adv = kw + 10 * S + lw + 30 * S;
}
void footer(bool launcher)
{
	float y = CH - 54 * S;
	rrect_v(0, y - 8 * S, (float)CW, 62 * S, 0, kBlack, 0.0f, kBlack, 0.55f);
	bool pad = host->padConnected(); float x = 40 * S, a;
	chip(x, y, pad ? "A" : T("Intro", "Enter"), T("Aceptar", "Accept"), &a); x += a;
	chip(x, y, pad ? "B" : "Esc", T("Volver", "Back"), &a); x += a;
	if (!launcher) { chip(x, y, pad ? "X / Y" : "Q / E", T("Pestaña", "Tab"), &a); x += a;
	                 chip(x, y, "<>", T("Cambiar", "Change"), &a); x += a; }
	text(F_BODY, (int)(22 * S), CW - 40 * S, y + 4 * S, T("Apóyame: buymeacoffee.com/pocket_lucho", "Support me: buymeacoffee.com/pocket_lucho"), kDim, 0.9f, 2, 0);
}
void drawSwitch(float x, float y, bool on)	// x = right edge
{
	float w = 74 * S, h = 34 * S; x -= w;
	if (on) rrect_h(x, y, w, h, h / 2, kOrange, 1, kGold, 1);
	else { rrect(x, y, w, h, h / 2, kFrame, 1); rrect_line(x, y, w, h, h / 2, 1.5f * S, kDim, 0.6f); }
	disc(on ? x + w - h / 2 : x + h / 2, y + h / 2, h / 2 - 4 * S, on ? Col{ 255, 250, 235 } : kDim, 1);
}
void drawSlider(float x, float y, int v, int vmax, bool selected, const char *suffix)
{
	float w = 300 * S, h = 12 * S; x -= w + 74 * S;
	rrect(x, y + 11 * S, w, h, h / 2, kFrame, 1);
	float f = (float)v / vmax;
	rrect_h(x, y + 11 * S, w * f, h, h / 2, kOrange, 1, kGold, 1);
	disc(x + w * f, y + 17 * S, 13 * S, selected ? kGold : kText, 1);
	char b[16]; snprintf(b, sizeof b, "%d%s", v, suffix);
	text(F_BOLD, (int)(30 * S), x + w + 74 * S, y - 2 * S, b, selected ? kGold : kText, 1, 2, 0);
}
std::string thousands(size_t n)
{
	std::string s = std::to_string(n);
	for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, english() ? "," : ".");
	return s;
}
std::string version()
{
	static const char *m[12] = { "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec" };
	const char *d = __DATE__;	// "Nov 28 2026"
	int mo = 1; for (int i = 0; i < 12; i++) if (!strncmp(d, m[i], 3)) mo = i + 1;
	char b[16]; snprintf(b, sizeof b, "%.4s.%02d.%02d", d + 7, mo, atoi(d + 4));
	return b;
}
void drawLauncher(double t)
{
	backdrop(t);
	float x = 80 * S;
	text(F_BOLD, (int)(24 * S), x, 64 * S, T("SAMMY ATOMISWAVE  ·  RECOMPILACIÓN ESTÁTICA", "SAMMY ATOMISWAVE  ·  STATIC RECOMPILATION"), kHolo, 0.95f, 0, 3 * S);
	text_glow(F_TITLE, (int)(76 * S), x - 4 * S, 96 * S, "DOLPHIN", kGold, kOrange, 0.14f, 0, 4 * S, (int)(8 * S));
	float nw = text_w(F_TITLE, (int)(76 * S), "BLUE", 4 * S);
	text_glow(F_TITLE, (int)(76 * S), x - 4 * S, 176 * S, "BLUE", kGold, kOrange, 0.14f, 0, 4 * S, (int)(8 * S));
	dolphin(x + nw + 120 * S, 176 * S + 34 * S, 80 * S, 1);
	rrect_h(x, 272 * S, 520 * S, 4 * S, 2 * S, kOrange, 1, kGold, 0.0f);
	const char *items[3] = { T("Iniciar partida", "Start game"), T("Ajustes", "Settings"), T("Salir", "Quit") };
	for (int i = 0; i < 3; i++) {
		float y = (318 + i * 74) * S;
		bool s = i == launchSel;
		if (s) {
			float pulse = 0.75f + 0.25f * std::sin((float)t * 4);
			rrect_h(x - 24 * S, y - 6 * S, 470 * S, 62 * S, 12 * S, kOrange, 0.32f * pulse, kOrange, 0.0f);
			selBox[0] = x - 18 * S; selBox[1] = y - 6 * S; selBox[2] = 440 * S; selBox[3] = 62 * S;
			rrect(x - 24 * S, y - 6 * S, 6 * S, 62 * S, 3 * S, kGold, 1);
			tri(x + 400 * S, y + 26 * S, 12 * S, 1, kGold, pulse);
		}
		text(F_BOLD, (int)(44 * S), x, y, items[i], s ? kGold : kText, s ? 1 : 0.85f, 0, 0);
	}
	// status card
	float pw = 440 * S, ph = 300 * S, px = CW - pw - 60 * S, py = 300 * S;
	if (CW < 1000 * S) { pw = 340 * S; px = CW - pw - 40 * S; }
	panel(px, py, pw, ph);
	text(F_TITLE, (int)(22 * S), px + 26 * S, py + 22 * S, T("ESTADO", "STATUS"), kHolo, 1, 0, 3 * S);
	int fs = (int)(26 * S); float ly = py + 66 * S;
	const VnbaMenuStatus st = host->status();
	const bool havePad = !st.gamepad.empty();
	struct { const char *k; std::string v; bool ok; } L[5] = {
		{ "ROM", st.rom.empty() ? T("no encontrada", "not found") : st.rom, !st.rom.empty() },
		{ T("Código", "Code"), st.blocks ? thousands(st.blocks) + T(" bloques", " blocks") : T("sin compilar", "not built"), st.blocks > 0 },
		{ T("Gráficos", "Graphics"), st.graphics, true },
		{ T("Mando", "Gamepad"), havePad ? st.gamepad : T("no conectado", "not connected"), havePad },
		{ T("Versión", "Version"), version(), true },
	};
	for (int i = 0; i < 5; i++, ly += 44 * S) {
		disc(px + 34 * S, ly + 16 * S, 5 * S, L[i].ok ? kGold : kOrange, L[i].ok ? 1 : 0.6f);
		text(F_BODY, fs, px + 50 * S, ly, L[i].k, kDim, 1, 0, 0);
		text(F_BOLD, fs, px + pw - 24 * S, ly, fit(F_BOLD, fs, L[i].v, pw - 190 * S).c_str(), kText, 1, 2, 0);
	}
	text(F_BODY, (int)(22 * S), px + pw / 2, py + ph + 18 * S, T("Hecho por Pocket_lucho con Claude", "Made by Pocket_lucho with Claude"), kDim, 1, 1, 0);
	footer(true);
}
void drawPages(double t)
{
	bool pause = screen == VnbaMenuScreen::Pause;
	if (!pause) backdrop(t);
	float pw = CW - 120 * S; if (pw > 1080 * S) pw = 1080 * S;
	float ph = 600 * S, px = (CW - pw) / 2, py = 40 * S;
	panel(px, py, pw, ph);
	text_glow(F_TITLE, (int)(40 * S), px + 36 * S, py + 26 * S, pause ? T("PAUSA", "PAUSED") : T("AJUSTES", "SETTINGS"), kGold, kOrange, 0.10f, 0, 3 * S, (int)(5 * S));
	text(F_BOLD, (int)(22 * S), px + pw - 36 * S, py + 38 * S, "DOLPHIN BLUE", kHolo, 0.8f, 2, 3 * S);
	// tabs
	float tx = px + 36 * S, ty = py + 92 * S;
	for (int p = firstPage(); p < P_N; p++) {
		if (!pageShown(p)) continue;
		const char *nm = pageName(p); float w = text_w(F_BOLD, (int)(26 * S), nm, 2 * S) + 36 * S;
		if (p == page) { rrect_v(tx, ty, w, 44 * S, 10 * S, Col{ 40, 66, 110 }, 0.55f, kFrame, 0.55f); rrect_h(tx + 10 * S, ty + 41 * S, w - 20 * S, 3 * S, 1.5f * S, kOrange, 1, kGold, 1); }
		text(F_BOLD, (int)(26 * S), tx + 18 * S, ty + 8 * S, nm, p == page ? kGold : kDim, 1, 0, 2 * S);
		tx += w + 10 * S;
	}
	hline(px + 36 * S, px + pw - 36 * S, ty + 46 * S, kHolo, 0.25f);
	// rows
	Row r[12]; int n = rows(page, r); sel = std::clamp(sel, 0, n - 1);
	float rh = n > 7 ? 46 * S : 54 * S;
	float ry = ty + 62 * S, rx0 = px + 36 * S, rx1 = px + pw - 36 * S;
	int fsz = (int)((n > 7 ? 28 : 31) * S);
	for (int i = 0; i < n; i++, ry += rh) {
		bool s = i == sel && r[i].kind != K_INFO;
		if (s) { rrect_h(rx0, ry, rx1 - rx0, rh - 6 * S, 10 * S, kHolo, 0.16f, kHolo, 0.04f); rrect(rx0, ry + 8 * S, 5 * S, rh - 22 * S, 2.5f * S, kGold, 1);
		         selBox[0] = rx0 + 6 * S; selBox[1] = ry; selBox[2] = rx1 - rx0 - 6 * S; selBox[3] = rh - 6 * S; }
		Col lc = r[i].kind == K_INFO ? kDim : s ? kGold : kText;
		float vy = ry + (rh - 6 * S) / 2;	// vertical centre of the row
		std::string label = rowLabel(r[i]);
		text(F_BOLD, fsz, rx0 + 22 * S, vy - fsz * 0.56f, fit(F_BOLD, fsz, label, (rx1 - rx0) * 0.55f).c_str(), lc, 1, 0, 0);
		if (r[i].kind == K_CHOICE) {
			std::string v = host->value((VnbaRow)r[i].id);
			float w = text(F_BOLD, (int)(fsz * 0.95f), rx1 - 52 * S, vy - fsz * 0.54f, v.c_str(), s ? kGold : kText, 1, 2, 0);
			tri(rx1 - 24 * S, vy, 10 * S, 1, s ? kOrange : kDim, 1);
			tri(rx1 - 76 * S - w, vy, 10 * S, -1, s ? kOrange : kDim, 1);
		}
		else if (r[i].kind == K_TOGGLE) drawSwitch(rx1 - 16 * S, vy - 17 * S, host->toggled((VnbaRow)r[i].id, r[i].arg));
		else if (r[i].kind == K_SLIDER) drawSlider(rx1 - 16 * S, vy - 17 * S, host->slider((VnbaRow)r[i].id), 100, s, "%");
		else if (r[i].kind == K_ACTION && s) tri(rx1 - 30 * S, vy, 10 * S, 1, kGold, 0.75f + 0.25f * std::sin((float)t * 4));
	}
	// help for the selected row
	hline(rx0, rx1, py + ph - 62 * S, kHolo, 0.18f);
	text(F_BODY, (int)(25 * S), rx0 + 4 * S, py + ph - 50 * S, fit(F_BODY, (int)(25 * S), rowHelp(r[sel]), rx1 - rx0).c_str(), kDim, 1, 0, 0);
	footer(false);
}

std::string signature(int w, int h)
{
	std::string sig = std::to_string(w) + "x" + std::to_string(h) + "|" + std::to_string((int)screen) + "|" + std::to_string(page)
			+ "|" + std::to_string(sel) + "|" + std::to_string(launchSel) + "|" + std::to_string(subSettings) + "|" + (english() ? "en" : "es")
			+ "|" + std::to_string(host->padConnected()) + "|" + (host->time() < toastUntil ? toastMsg : "");
	if (screen == VnbaMenuScreen::Launcher && !subSettings) {
		VnbaMenuStatus st = host->status();
		sig += st.rom + std::to_string(st.blocks) + st.graphics + st.gamepad;
	}
	else {
		Row r[12]; int n = rows(page, r);
		for (int i = 0; i < n; i++) {
			sig += "|" + std::to_string(r[i].id);
			if (r[i].kind == K_CHOICE) sig += host->value((VnbaRow)r[i].id);
			if (r[i].kind == K_TOGGLE) sig += host->toggled((VnbaRow)r[i].id, r[i].arg) ? "1" : "0";
			if (r[i].kind == K_SLIDER) sig += std::to_string(host->slider((VnbaRow)r[i].id));
		}
	}
	return sig;
}

void enter(VnbaMenuScreen scr)
{
	if (scr != screen || page < 0) {
		screen = scr;
		page = firstPage(); sel = 0; launchSel = 0;
		if (scr == VnbaMenuScreen::Launcher) subSettings = false;
		lastSig.clear();
	}
	if (page < firstPage()) page = firstPage();
}

} // namespace

void vnba_menu_set_host(VnbaMenuHost *h) { if (h != host) { host = h; lastSig.clear(); } }

void vnba_menu_reset()
{
	page = -1;
	subSettings = false;
	lastSig.clear();
}

void vnba_menu_key(VnbaMenuScreen scr, VnbaKey k)
{
	fonts_init();
	enter(scr);
	key(k);
}

bool vnba_menu_render(VnbaMenuScreen scr, int width, int height)
{
	fonts_init();
	enter(scr);
	if (width < 16 || height < 16) return false;
	CH = std::min(height, 1080); CW = (int)((double)width * CH / height);
	S = CH / 720.0f;
	const std::string sig = signature(CW, CH);
	if (sig == lastSig)
		return false;
	lastSig = sig;
	canvas.assign((size_t)CW * CH, 0);
	C = canvas.data();
	if (screen == VnbaMenuScreen::Launcher && !subSettings) drawLauncher(0);
	else drawPages(0);
	if (!toastMsg.empty() && host->time() < toastUntil) {
		int fs = (int)(28 * S); float w = text_w(F_BOLD, fs, toastMsg.c_str(), 0) + 48 * S;
		rrect((CW - w) / 2, CH - 130 * S, w, 50 * S, 12 * S, kFrame, 0.95f);
		rrect_line((CW - w) / 2, CH - 130 * S, w, 50 * S, 12 * S, 1.5f * S, kOrange, 0.9f);
		text(F_BOLD, fs, CW / 2.f, CH - 122 * S, toastMsg.c_str(), kGold, 1, 1, 0);
	}
	// premultiplied alpha -> straight alpha
	for (u32& p : canvas) {
		u32 a = p >> 24;
		if (a == 0 || a == 255) continue;
		u32 r = std::min(255u, (p & 255) * 255 / a), g = std::min(255u, ((p >> 8) & 255) * 255 / a), b = std::min(255u, ((p >> 16) & 255) * 255 / a);
		p = r | g << 8 | b << 16 | a << 24;
	}
	return true;
}

const uint32_t *vnba_menu_pixels(int *w, int *h)
{
	*w = CW; *h = CH;
	return canvas.data();
}

void vnba_menu_selection(float box[4])
{
	memcpy(box, selBox, sizeof(selBox));
}
