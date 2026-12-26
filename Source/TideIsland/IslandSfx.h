#pragma once
// What AIslandCaptain::Sfx can be asked for. The first ones are as old as the game and still go by their number in many places.
// What each of them sounds like is decided in UIslandSound::Play.
enum ESfx : int
{
    SfxStep,SfxPress,SfxPlant,SfxChop,SfxHarvest,SfxSave,SfxError,SfxWater,SfxCoin,SfxTalk,SfxStart,SfxBoat,SfxReward,SfxNothing,SfxSign,
    SfxWin,SfxFlop,SfxGo,SfxDay,SfxBuzz,SfxShutter,SfxTick,SfxSwitch,CountSfx
};
