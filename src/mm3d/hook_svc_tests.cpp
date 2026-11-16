// SPDX-License-Identifier: GPL-2.0-or-later
// Every game hook replaces an instruction with an SVC whose number selects the
// handler in ARM_Dynarmic CallSVC. Handlers are checked in order, so two hooks
// sharing a number silently run the wrong code (stick controls once took the
// bottled-fairy revival heal, leaving Link at zero hearts). Keep this table in
// step with CallSVC in src/core/arm/dynarmic/arm_dynarmic.cpp.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>
#include "mm3d/actor_draw_distance.h"
#include "mm3d/bomber_approach.h"
#include "mm3d/bottle_healing.h"
#include "mm3d/camera_live.h"
#include "mm3d/classic_double_time.h"
#include "mm3d/classic_save_hooks.h"
#include "mm3d/death_penalties.h"
#include "mm3d/dialogue_scale.h"
#include "mm3d/difficulty.h"
#include "mm3d/dungeon_map.h"
#include "mm3d/fast_time.h"
#include "mm3d/form_camera.h"
#include "mm3d/inventory_navigation.h"
#include "mm3d/item_preview.h"
#include "mm3d/menu_backdrop.h"
#include "mm3d/menu_memory.h"
#include "mm3d/menu_page_switch.h"
#include "mm3d/menu_sound.h"
#include "mm3d/minimap_shortcut.h"
#include "mm3d/music.h"
#include "mm3d/native_inventory.h"
#include "mm3d/native_item_present.h"
#include "mm3d/native_minimap.h"
#include "mm3d/native_notebook.h"
#include "mm3d/native_startup.h"
#include "mm3d/notebook_rows.h"
#include "mm3d/options_menu.h"
#include "mm3d/owl_intro.h"
#include "mm3d/owl_sword.h"
#include "mm3d/pause_capture.h"
#include "mm3d/photo_capture.h"
#include "mm3d/prices.h"
#include "mm3d/prop_draw_distance.h"
#include "mm3d/schedule_rows.h"
#include "mm3d/screen_shrink.h"
#include "mm3d/single_screen_text.h"
#include "mm3d/song_effect.h"
#include "mm3d/song_list.h"
#include "mm3d/stick_controls.h"
#include "mm3d/tatl_reminders.h"
#include "mm3d/vegetation_draw_distance.h"
#include "mm3d/visibility_depth.h"

namespace {
struct Range {
    const char* name;
    std::uint32_t first, count;
};
} // namespace

int main() {
    using namespace MM3D;
    const std::vector<Range> ranges{
        {"VisibilityDepth", VisibilityDepth::FirstSVC, 2},
        {"ScreenShrink::Guard", ScreenShrink::GuardSVC, 1},
        {"ScreenShrink", ScreenShrink::SVC, 1},
        {"ClassicSaving", ClassicSaving::FirstSVC, std::uint32_t(ClassicSaving::Sites.size())},
        {"StickControls::Pad", StickControls::PadSVC, 1},
        {"StickControls::Map", StickControls::MapSVC, 1},
        {"MinimapShortcut", MinimapShortcut::SVC, 1},
        {"BottleHealing", BottleHealing::FirstSVC, 3},
        {"DeathPenalties", DeathPenalties::FirstSVC, 2},
        {"DeathPenalties::SceneSound", DeathPenalties::SceneSoundSVC, 1},
        {"FastTime", FastTime::FirstSVC, std::uint32_t(FastTime::Hooks.size())},
        {"Difficulty::Spawn", Difficulty::SpawnSVC, 1},
        {"VegetationDrawDistance", VegetationDrawDistance::FirstSVC,
         std::uint32_t(VegetationDrawDistance::Hooks.size())},
        {"PropDrawDistance", PropDrawDistance::FirstSVC, std::uint32_t(PropDrawDistance::Hooks.size())},
        {"ActorDrawDistance", ActorDrawDistance::SVC, 1},
        {"Difficulty::Defense", Difficulty::DefenseSVC, 1},
        {"Difficulty", Difficulty::SVC, 1},
        {"NativeStartup", NativeStartup::FirstSVC, 2},
        {"ItemPreview", ItemPreview::FirstSVC, std::uint32_t(ItemPreview::PCs.size())},
        {"ScheduleRows", ScheduleRows::FirstSVC, 2},
        {"NotebookRows::Sync", NotebookRows::SyncSVC, 1},
        {"NotebookRows", NotebookRows::FirstSVC, 2},
        {"NativeNotebook::MapInput", NativeNotebook::MapInputSVC, 1},
        {"NativeNotebook (0xffffd3)", 0xffffd3, 1},
        {"NativeNotebook", NativeNotebook::SVC, 1},
        {"SongList::Nav", SongList::NavSVC, 1},
        {"BomberApproach", BomberApproach::FirstSVC, 2},
        {"OwlIntro", OwlIntro::FirstSVC, 2},
        {"OwlSword", OwlSword::FirstSVC, 2},
        {"OwlSword::Trigger", OwlSword::TriggerSVC, 1},
        {"TatlReminders", TatlReminders::SVC, 1},
        {"Music", Music::SVC, 1},
        {"MenuSound", MenuSound::SVC, 1},
        {"ClassicDoubleTime", ClassicDoubleTime::FirstSVC, std::uint32_t(ClassicDoubleTime::Sites.size())},
        {"Prices", Prices::FirstSVC, std::uint32_t(Prices::Sites.size())},
        {"SingleScreenText", SingleScreenText::SVC, 1},
        {"MenuBackdrop", MenuBackdrop::FirstSVC, std::uint32_t(MenuBackdrop::PCs.size())},
        {"MenuMemory", MenuMemory::FirstSVC, std::uint32_t(MenuMemory::PCs.size())},
        {"MenuPageSwitch", MenuPageSwitch::FirstSVC, std::uint32_t(MenuPageSwitch::PCs.size())},
        {"InventoryNavigation", InventoryNavigation::FirstSVC, 3},
        {"NativeItemPresent::Intro", NativeItemPresent::IntroSVC, 1},
        {"PhotoCapture", PhotoCapture::FirstSVC, 4},
        {"PauseCapture", PauseCapture::FirstSVC, 3},
        {"NativeInventory", NativeInventory::FirstSVC, 4},
        {"DialogueScale::Before", DialogueScale::BeforeSVC, 1},
        {"DialogueScale::After", DialogueScale::AfterSVC, 1},
        {"DungeonMap", DungeonMap::FirstSVC, std::uint32_t(DungeonMap::PCs.size())},
        {"OptionsMenu::Draw", OptionsMenu::DrawSVC, 1},
        {"OptionsMenu::Select", OptionsMenu::SelectSVC, 1},
        {"NativeMinimap::Before", NativeMinimap::BeforeSVC, 1},
        {"NativeMinimap::After", NativeMinimap::AfterSVC, 1},
        {"SongEffect", SongEffect::FirstSVC, std::uint32_t(SongEffect::Loads.size())},
        {"FormCamera::Entry", FormCamera::EntrySVC, 1},
        {"FormCamera::Radius", FormCamera::RadiusSVC, 1},
        {"FormCamera::Lock", FormCamera::LockSVC, 1},
        {"FormCamera", FormCamera::SVC, 1},
        {"CameraLive::ChangeMode", CameraLive::ChangeModeSVC, 1},
        {"CameraLive::Projection", CameraLive::ProjectionSVC, 1},
    };
    int failures = 0;
    for (std::size_t i = 0; i < ranges.size(); ++i) {
        const auto& a = ranges[i];
        if (a.count == 0 || a.first + a.count - 1 > 0xffffff) {
            std::printf("FAIL %s: invalid SVC range %06X+%u\n", a.name, a.first, a.count);
            ++failures;
        }
        for (std::size_t j = i + 1; j < ranges.size(); ++j) {
            const auto& b = ranges[j];
            const auto lo = std::max(a.first, b.first);
            const auto hi = std::min(a.first + a.count, b.first + b.count);
            if (lo < hi) {
                std::printf("FAIL %s (%06X..%06X) and %s (%06X..%06X) share SVC %06X\n",
                            a.name, a.first, a.first + a.count - 1, b.name, b.first,
                            b.first + b.count - 1, lo);
                ++failures;
            }
        }
    }
    if (failures)
        return 1;
    std::printf("%zu hook SVC ranges, no overlaps\n", ranges.size());
    return 0;
}
