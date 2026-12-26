#pragma once
#include "CoreMinimal.h"

// Every clip of Content/Audio in the order of Scripts/ImportLicensedAudio.py. The names are the names of the files, and a test
// compares both lists. Where one sound has several takes they follow each other: UIslandSound::Any(Clips::hammer_0,3).
#define TIDE_LOOPS(X) \
    X(sea_beach) X(sea_far) X(sea_quay) X(wind_high) X(wind_storm) X(rain) X(rain_hard) X(night) X(cicadas) X(birds) X(leaves) X(murmur) X(crowd) \
    X(children) X(sizzle) X(fountain) X(fire) X(cloth) X(motor) X(ferry)
#define TIDE_SHOTS(X) \
    X(ui_press_0) X(ui_press_1) X(ui_press_2) X(ui_tab) X(ui_tick) X(ui_switch) X(ui_open) X(ui_close) X(ui_deny) X(ui_count) X(pencil) \
    X(buzz) X(shutter) X(coins_in_0) X(coins_in_1) X(coins_in_2) X(coins_out) X(till) X(receipt) X(bell_desk) X(bell_ready) X(chime) X(clap_few) \
    X(clap_many) X(cheer_0) X(cheer_1) X(ooh_0) X(ooh_1) X(kids_wow) X(kids_laugh) X(step_road_0) X(step_road_1) X(step_road_2) \
    X(step_grass_0) X(step_grass_1) X(step_grass_2) X(step_wood_0) X(step_wood_1) X(step_wood_2) X(step_sand_0) X(step_sand_1) X(step_sand_2) \
    X(soil_0) X(soil_1) X(pour) X(rustle_0) X(rustle_1) X(snap) X(chop) X(stone) X(hammer_0) X(hammer_1) X(hammer_2) X(drill_0) X(drill_1) X(saw) \
    X(crash) X(rattle_0) X(rattle_1) X(shutter_up) X(shutter_down) X(rigging) X(thunder_0) X(thunder_1) X(thunder_2) X(hiss) X(plate_0) X(plate_1) \
    X(dishes) X(cup_0) X(cup_1) X(cutlery) X(froth) X(ice) X(blender) X(sewing) X(vending) X(clink) X(squeak) X(ball) X(pop_table) X(pop_cork) \
    X(pop_balloon) X(car_0) X(car_1) X(car_2) X(car_horn) X(bike_bell) X(horn_two) X(horn_long) X(dog_0) X(dog_1) X(cat_0) X(cat_1) X(hens) X(hen) \
    X(rooster) X(cow) X(gull_0) X(gull_1) X(gull_2) X(bird_0) X(bird_1) X(bird_2) X(bird_3) X(rise_0) X(rise_1) X(lift) X(burst_0) \
    X(burst_1) X(burst_2) X(burst_3) X(salute_0) X(salute_1) X(sparks) X(crackle) X(bangers) X(whip_0) X(whip_1) X(swish) X(plop_0) X(plop_1) \
    X(splash_0) X(splash_1) X(reel) X(creak_0) X(creak_1) X(crack) X(tape_0) X(tape_1) X(box_0) X(box_1) X(box_2) X(box_heavy) X(keys) \
    X(jet_in) X(jet_out) X(prop) X(rocket) X(siren) X(ambulance) X(fog_horn) X(stadium) X(splash_big) X(log_drum)
namespace Tide::Sound::Clips
{
#define TIDE_CLIP(Name) Name,
enum EClip : int {TIDE_LOOPS(TIDE_CLIP) Loops,LastLoop=Loops-1,TIDE_SHOTS(TIDE_CLIP) Count};
#undef TIDE_CLIP
extern const TCHAR* const Names[Count];
}
