// "Dolphin Blue Recompiled" product layer for the standalone (SDL) build.
// - starts the game directly (no emulator menu) from roms/dolphin.zip next to the executable
// - explains clearly which user files are missing
// - window title / branding
#ifdef USE_SDL
#include <SDL.h>
#endif
#include "vnba_product.h"
#include "types.h"
#include "stdclass.h"
#include "oslib/oslib.h"
#include "hw/sh4/aot/aot_boot.h"
#include "hw/sh4/aot/aot_dll_api.h"
#include "cfg/cfg.h"
#include "cfg/option.h"
#include "archive/archive.h"
#include <memory>
#include <nowide/cstdio.hpp>
#include <string>
#include <vector>
#ifdef USE_SDL
#include <SDL.h>
#endif

namespace {

bool fileExists(const std::string& path)
{
	FILE *f = nowide::fopen(path.c_str(), "rb");
	if (f == nullptr)
		return false;
	fclose(f);
	return true;
}

void showError(const std::string& msg)
{
	ERROR_LOG(BOOT, "%s", msg.c_str());
#ifdef USE_SDL
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, VNBA_PRODUCT_NAME, msg.c_str(), nullptr);
#else
	fprintf(stderr, "%s\n", msg.c_str());
#endif
}

// Merged romsets include the BIOS files next to the game's
bool romHasBios(const std::string& path)
{
	std::unique_ptr<Archive> zip(OpenArchive(path));
	if (!zip)
		return false;
	std::unique_ptr<ArchiveFile> f(zip->OpenFile("bios0.ic23"));
	if (!f)
		f.reset(zip->OpenFile("bios1.ic23"));
	return f != nullptr;
}

} // namespace

// Like the real PowerVR, sort translucent polygons per pixel (water, smoke and explosion layers
// overlap a lot in Dolphin Blue). Switch once to the per-pixel variant of the selected renderer;
// the user can still change it afterwards in Video > Accurate transparency.
static void defaultToPerPixelSorting()
{
	if (config::loadBool(GAME_CONFIG_SECTION, "PerPixelSortingSet", false))
		return;
	switch ((RenderType)config::RendererType)
	{
	case RenderType::OpenGL: config::RendererType = RenderType::OpenGL_OIT; break;
	case RenderType::Vulkan: config::RendererType = RenderType::Vulkan_OIT; break;
	case RenderType::DirectX11: config::RendererType = RenderType::DirectX11_OIT; break;
	default: break;
	}
	if (config::PerPixelLayers < 64)	// many stacked layers: 32 can drop pixels
		config::PerPixelLayers = 64;
	config::saveBool(GAME_CONFIG_SECTION, "PerPixelSortingSet", true);
	config::Settings::instance().save();
	NOTICE_LOG(BOOT, "Per-pixel transparent sorting enabled by default");
}

// Handhelds: the first time, use the internal resolution that matches the screen height exactly
// (Steam Deck 1280x800, Legion Go S 1920x1200), in full screen. The user can change both in Video.
static void defaultResolutionForHandheld()
{
#ifdef USE_SDL
	if (config::loadBool(GAME_CONFIG_SECTION, "ResolutionSet", false))
		return;
	if (SDL_WasInit(SDL_INIT_VIDEO) == 0 && SDL_InitSubSystem(SDL_INIT_VIDEO) != 0)
		return;
	SDL_DisplayMode mode;
	if (SDL_GetDesktopDisplayMode(0, &mode) != 0)
		return;
	const int h = std::min(mode.w, mode.h);	// the Steam Deck panel reports itself in portrait
	const int w = std::max(mode.w, mode.h);
	if ((w == 1280 && h == 800) || (w == 1920 && h == 1200))
	{
		config::RenderResolution = h;
		config::saveBool("window", "fullscreen", true);
		NOTICE_LOG(BOOT, "Handheld screen %dx%d: internal resolution %d lines", w, h, h);
	}
	config::saveBool(GAME_CONFIG_SECTION, "ResolutionSet", true);
	config::Settings::instance().save();
#endif
}

// Returns false if the game cannot start (the caller should exit).
bool vnba_product_init()
{
	defaultToPerPixelSorting();
	defaultResolutionForHandheld();
	if (settings.content.path.empty())
	{
		const std::vector<std::string> candidates = {
			get_writable_config_path("roms/" GAME_ROM_ZIP),
			get_writable_config_path(GAME_ROM_ZIP),
			get_writable_data_path(GAME_ROM_ZIP),
			"roms/" GAME_ROM_ZIP,
			GAME_ROM_ZIP,
		};
		for (const std::string& c : candidates)
			if (fileExists(c))
			{
				settings.content.path = c;
				break;
			}
		if (settings.content.path.empty())
		{
			showError("No se encuentra el juego / Game not found.\n\n"
				"Copia tu romset de " GAME_SHORT_NAME " (" GAME_ROM_ZIP ") en la carpeta \"roms\" junto a este ejecutable.\n"
				"Copy your " GAME_SHORT_NAME " romset (" GAME_ROM_ZIP ") to the \"roms\" folder next to this executable:\n\n" + get_writable_config_path("roms/" GAME_ROM_ZIP));
			return false;
		}
	}
	// The recompiled game code is not distributed: each user builds dblue_game.dll from their own
	// ROM with the builder (CONSTRUIR_JUEGO.bat / build_game.ps1).
	if (aot_table_count() == 0 && getenv("VNBA_GENERATE") == nullptr && getenv("VNBA_AOT") == nullptr)
	{
		showError("Falta el código del juego (" VNBA_GAME_MODULE ").\n"
			"Game code module (" VNBA_GAME_MODULE ") not found.\n\n"
#ifdef _WIN32
			"Ejecuta CONSTRUIR_JUEGO.bat (una sola vez) para generarlo a partir de tu ROM.\n"
			"Run BUILD_GAME.bat once to build it from your own ROM.");
#else
			"Ejecuta ./build_game.sh (una sola vez) para generarlo a partir de tu ROM.\n"
			"Run ./build_game.sh once to build it from your own ROM.");
#endif
		return false;
	}
	// The Atomiswave BIOS is only needed the first time, to create the boot snapshot. Some romsets
	// (merged sets) already carry it (bios0.ic23 inside dolphin.zip).
	if (!aot_boot_snapshot_available())
	{
		const std::string bios = get_writable_data_path(GAME_BIOS_ZIP);
		if (!fileExists(bios) && !fileExists(get_writable_config_path("roms/" GAME_BIOS_ZIP)) && !romHasBios(settings.content.path))
		{
			showError("Primer arranque: falta la BIOS de Atomiswave (" GAME_BIOS_ZIP "). Sólo se necesita una vez, "
				"para crear la instantánea de arranque.\n"
				"First start: the Atomiswave BIOS (" GAME_BIOS_ZIP ") is missing. It is only needed once, to create the boot snapshot.\n\n" + bios);
			return false;
		}
	}
	NOTICE_LOG(BOOT, "%s: content %s", VNBA_PRODUCT_NAME, settings.content.path.c_str());
	return true;
}
