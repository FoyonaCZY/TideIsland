# Sound of Tide Island

165 clips cut from 137 real recordings, 58 MB. No music, nothing synthesized, no words that can be understood.

## Where they come from

**FSD50K** gave 135 of the recordings. Eduardo Fonseca, Xavier Favory, Jordi Pons, Frederic Font and Xavier Serra of the Music Technology Group, Universitat Pompeu Fabra, Barcelona, collected and labelled it: *FSD50K: an Open Dataset of Human-Labeled Sound Events*, [arXiv 2010.00475](https://arxiv.org/abs/2010.00475), [Zenodo record 4060432](https://zenodo.org/records/4060432), doi 10.5281/zenodo.4060432.

- The collection as a whole is published under CC BY 4.0. Thank you to its authors.
- Each recording in it keeps the licence its uploader gave it, listed clip by clip in the metadata of the dataset. **Only recordings whose own entry says CC0 1.0 are used here.** Their entries are copied word for word into `Licenses/FSD50K_clips.json`, with size and CRC32 from the directory of the official archives and the SHA-256 of the file that was cut. `Licenses/FSD50K_zenodo_record.html` and `Licenses/FSD50K_README.md` are the record page and the description of the dataset as read on 2026-12-25.
- The people who made the recordings are named one by one in `Provenance.json`. CC0 does not ask for it, we do it anyway.

**OpenGameArt** gave two: *Rain (loopable)* by Ylmir and *Rain + Long Thunder* by WuxiaScrub. Both pages say CC0, copies are in `Licenses/`.

`Provenance.json` ends with every file of this folder: its hashes, the recording, the seconds that were taken from it, filters, fades and gain.

## How they were chosen

Label, title, tags and description of a recording had to agree with its spectrogram. Dropped were recordings with speech, singing or music, also in the background; anything derived from other sounds or made with a synthesizer; recordings that were clipped; and everything whose licence was not CC0 1.0 in plain words.

That work was done with metadata, spectrograms and measurements, not by ear. Somebody should listen to all of it once: the files are plain WAV and named after what they are.

## How they are made

`Scripts/ImportLicensedAudio.py` holds the table of all clips. It checks every recording against size, CRC32 and SHA-256, takes the excerpt, removes rumble with a zero-phase filter, brings one-shots to the same loudness (-18 dB in the loudest tenth of a second, K-weighted), loops to -23 dB, fades the ends and closes loops with an equal-power crossfade. How loud something is in the game is decided in the game.

One-shots are mono and get their place in the picture when they play. Loops are stereo from two stretches of the same recording, except for engines.

To add a clip: add a line to the table, run the importer with `--metadata` and `--directory`, add the name to `Source/TideIsland/IslandSoundBank.h`. The test `TideIsland.Simulation.SoundBank` compares files, names, hashes and licences.
## Every file

Written by `Scripts/ImportLicensedAudio.py`.

| File | Recording | Made by | Published in | Licence |
| --- | --- | --- | --- | --- |
| sea_beach.wav | sea waves beach Poland Sopot | blukotek | FSD50K, clip 276535 | CC0 1.0 |
| sea_far.wav | 20161230 Kijjaz - Pattaya Beach - Far 02 | kijjaz | FSD50K, clip 372020 | CC0 1.0 |
| sea_quay.wav | Water Waves | alegemaate | FSD50K, clip 364694 | CC0 1.0 |
| wind_high.wav | Ambience EXT night beach waves strong wind distant.flac | corkob | FSD50K, clip 392663 | CC0 1.0 |
| wind_storm.wav | Sound Of Strong Wind.mp3 | thearxx08 | FSD50K, clip 344887 | CC0 1.0 |
| rain.wav | Rain (loopable) | Ylmir | OpenGameArt | CC0 1.0 |
| rain_hard.wav | Heavy rain close up | macdaddyno1 | FSD50K, clip 382582 | CC0 1.0 |
| night.wav | Cicadas and Frogs Summer.wav | Bobbsy | FSD50K, clip 344118 | CC0 1.0 |
| cicadas.wav | Japanese Cicada | macdaddyno1 | FSD50K, clip 321590 | CC0 1.0 |
| birds.wav | general birdsong.wav | keweldog | FSD50K, clip 223127 | CC0 1.0 |
| leaves.wav | Rustling leaves | Kinoton | FSD50K, clip 347557 | CC0 1.0 |
| murmur.wav | Large_crowd_far_away_stereo.wav | eguobyte | FSD50K, clip 360702 | CC0 1.0 |
| crowd.wav | restaurant.wav | cognito perceptu | FSD50K, clip 174229 | CC0 1.0 |
| children.wav | children distant.wav | cognito perceptu | FSD50K, clip 84359 | CC0 1.0 |
| sizzle.wav | bacon-frying.flac | wjoojoo | FSD50K, clip 188234 | CC0 1.0 |
| fountain.wav | fountain | martats | FSD50K, clip 156969 | CC0 1.0 |
| fire.wav | Fire.wav | PapercutterJohn | FSD50K, clip 325179 | CC0 1.0 |
| cloth.wav | F4_clothes in the wind.mp3 | Iamgiorgio | FSD50K, clip 371717 | CC0 1.0 |
| motor.wav | Animation Rostrum 001.WAV | cartoonrob | FSD50K, clip 327900 | CC0 1.0 |
| ferry.wav | Lobster Boat Starting and Stopping | bone666138 | FSD50K, clip 398416 | CC0 1.0 |
| ui_press_0.wav | buttons_calculator.wav | CapsLok | FSD50K, clip 181257 | CC0 1.0 |
| ui_press_1.wav | buttons_calculator.wav | CapsLok | FSD50K, clip 181257 | CC0 1.0 |
| ui_press_2.wav | buttons_calculator.wav | CapsLok | FSD50K, clip 181257 | CC0 1.0 |
| ui_tab.wav | buttons_calculator.wav | CapsLok | FSD50K, clip 181257 | CC0 1.0 |
| ui_tick.wav | buttons_calculator.wav | CapsLok | FSD50K, clip 181257 | CC0 1.0 |
| ui_switch.wav | Flat Button Clicks | Phil25 | FSD50K, clip 202909 | CC0 1.0 |
| ui_open.wav | PageRustle | Tomoyo Ichijouji | FSD50K, clip 211246 | CC0 1.0 |
| ui_close.wav | PageRustle | Tomoyo Ichijouji | FSD50K, clip 211246 | CC0 1.0 |
| ui_deny.wav | Desk Thud.wav | JWMalahy | FSD50K, clip 146977 | CC0 1.0 |
| ui_count.wav | Coins Dropping_1-2.aif | lucaslara | FSD50K, clip 154410 | CC0 1.0 |
| pencil.wav | Signature Writing Pencil | yzhamua | FSD50K, clip 134059 | CC0 1.0 |
| buzz.wav | vibrating phone on table.wav | GallerShades | FSD50K, clip 83704 | CC0 1.0 |
| shutter.wav | 350d shutter.wav | xef6 | FSD50K, clip 61059 | CC0 1.0 |
| coins_in_0.wav | coins.wav | monotraum | FSD50K, clip 162192 | CC0 1.0 |
| coins_in_1.wav | coins.wav | monotraum | FSD50K, clip 162192 | CC0 1.0 |
| coins_in_2.wav | coins.wav | monotraum | FSD50K, clip 162192 | CC0 1.0 |
| coins_out.wav | Coins on Table B.wav | lmbubec | FSD50K, clip 119441 | CC0 1.0 |
| till.wav | cash drawer and receipt.wav | kalisemorrison | FSD50K, clip 202531 | CC0 1.0 |
| receipt.wav | cash drawer and receipt.wav | kalisemorrison | FSD50K, clip 202531 | CC0 1.0 |
| bell_desk.wav | service bell ring | AlaskaRobotics | FSD50K, clip 221515 | CC0 1.0 |
| bell_ready.wav | Restaurant Bell.mp3 | Diego25 | FSD50K, clip 394625 | CC0 1.0 |
| chime.wav | Windchimes 1.wav | esperri | FSD50K, clip 118978 | CC0 1.0 |
| clap_few.wav | Small Crowd Applause 1 | snakebarney | FSD50K, clip 138113 | CC0 1.0 |
| clap_many.wav | 200 people applause 2.mp3 | jaava73 | FSD50K, clip 40719 | CC0 1.0 |
| cheer_0.wav | Crowd.Yay.Applause.25ppl.Short.wav | jessepash | FSD50K, clip 139972 | CC0 1.0 |
| cheer_1.wav | short cheering burst.aif | payattention | FSD50K, clip 82800 | CC0 1.0 |
| ooh_0.wav | Crowd Oooh.wav | Adam_N | FSD50K, clip 324890 | CC0 1.0 |
| ooh_1.wav | Crowd Oooh.wav | Adam_N | FSD50K, clip 324890 | CC0 1.0 |
| kids_wow.wav | kids_WOAH.wav | DesignDean | FSD50K, clip 397317 | CC0 1.0 |
| kids_laugh.wav | D2_kidslaughing.mp3 | Iamgiorgio | FSD50K, clip 371342 | CC0 1.0 |
| step_road_0.wav | Footsteps on concrete | callumgrgbrrgbrvb | FSD50K, clip 431902 | CC0 1.0 |
| step_road_1.wav | Footsteps on concrete | callumgrgbrrgbrvb | FSD50K, clip 431902 | CC0 1.0 |
| step_road_2.wav | Footsteps on concrete | callumgrgbrrgbrvb | FSD50K, clip 431902 | CC0 1.0 |
| step_grass_0.wav | Pasos Tierra.wav | Camilo_Vargas13 | FSD50K, clip 429802 | CC0 1.0 |
| step_grass_1.wav | Pasos Tierra.wav | Camilo_Vargas13 | FSD50K, clip 429802 | CC0 1.0 |
| step_grass_2.wav | Pasos Tierra.wav | Camilo_Vargas13 | FSD50K, clip 429802 | CC0 1.0 |
| step_wood_0.wav | WoodType_1_Footstep_Sneakers.wav | monte32 | FSD50K, clip 405114 | CC0 1.0 |
| step_wood_1.wav | WoodType_1_Footstep_Sneakers.wav | monte32 | FSD50K, clip 405114 | CC0 1.0 |
| step_wood_2.wav | WoodType_1_Footstep_Sneakers.wav | monte32 | FSD50K, clip 405114 | CC0 1.0 |
| step_sand_0.wav | Gravel/Sand Walking 2 | Cornwallis89 | FSD50K, clip 244591 | CC0 1.0 |
| step_sand_1.wav | Gravel/Sand Walking 2 | Cornwallis89 | FSD50K, clip 244591 | CC0 1.0 |
| step_sand_2.wav | Gravel/Sand Walking 2 | Cornwallis89 | FSD50K, clip 244591 | CC0 1.0 |
| soil_0.wav | Rabbit Thump on Soil | kessir | FSD50K, clip 386007 | CC0 1.0 |
| soil_1.wav | Rabbit Thump on Soil | kessir | FSD50K, clip 386007 | CC0 1.0 |
| pour.wav | water-pour-01.wav | Vehicle | FSD50K, clip 319639 | CC0 1.0 |
| rustle_0.wav | The Rustle of a Bush | Montacue | FSD50K, clip 178615 | CC0 1.0 |
| rustle_1.wav | leafpilehit.wav | j1987 | FSD50K, clip 106130 | CC0 1.0 |
| snap.wav | Snapping Carrot.wav | ABouch | FSD50K, clip 174941 | CC0 1.0 |
| chop.wav | Log Split | Veridiansunrise | FSD50K, clip 177045 | CC0 1.0 |
| stone.wav | Tiny Hammer on Stone.wav | meggiepie | FSD50K, clip 389692 | CC0 1.0 |
| hammer_0.wav | Hammering_Wood.wav | CapsLok | FSD50K, clip 204946 | CC0 1.0 |
| hammer_1.wav | hammering.wav | aerror | FSD50K, clip 328762 | CC0 1.0 |
| hammer_2.wav | Hammering on Wood_1-2.aif | lucaslara | FSD50K, clip 154465 | CC0 1.0 |
| drill_0.wav | impact_drill.flac | wjoojoo | FSD50K, clip 179725 | CC0 1.0 |
| drill_1.wav | impact_drill.flac | wjoojoo | FSD50K, clip 179725 | CC0 1.0 |
| saw.wav | Sawing.wav | lazymonk | FSD50K, clip 413155 | CC0 1.0 |
| crash.wav | Wood_Metal_Chain_Smash_Hall.aif | RutgerMuller | FSD50K, clip 104003 | CC0 1.0 |
| rattle_0.wav | Metallic_Rattle_Heavy_2.wav | mickyman5000 | FSD50K, clip 340574 | CC0 1.0 |
| rattle_1.wav | Light_Metal_Rattle_Long.wav | mickyman5000 | FSD50K, clip 340504 | CC0 1.0 |
| shutter_up.wav | Shutter_Open_Close.wav | LamaMakesMusic | FSD50K, clip 403546 | CC0 1.0 |
| shutter_down.wav | Shutter_Open_Close.wav | LamaMakesMusic | FSD50K, clip 403546 | CC0 1.0 |
| rigging.wav | shipyard4 | timsc | FSD50K, clip 179906 | CC0 1.0 |
| thunder_0.wav | Rain + Long Thunder | WuxiaScrub | OpenGameArt | CC0 1.0 |
| thunder_1.wav | single_thunder_clap.wav | SpeedY | FSD50K, clip 17057 | CC0 1.0 |
| thunder_2.wav | sudden_thunder.aif | Heigh-hoo | FSD50K, clip 21733 | CC0 1.0 |
| hiss.wav | 120110_15 hot plate, cold water (5).wav | toiletrolltube | FSD50K, clip 181490 | CC0 1.0 |
| plate_0.wav | put_down_a_plate.wav | 14FPanskaKremenakova_Marie | FSD50K, clip 418523 | CC0 1.0 |
| plate_1.wav | Placing plate on plates | 13GPanska_Kovanda_Milan | FSD50K, clip 377044 | CC0 1.0 |
| dishes.wav | Dishes.wav | Nomadyag | FSD50K, clip 193060 | CC0 1.0 |
| cup_0.wav | stirring coffee.wav | keweldog | FSD50K, clip 181716 | CC0 1.0 |
| cup_1.wav | stirring coffee.wav | keweldog | FSD50K, clip 181716 | CC0 1.0 |
| cutlery.wav | Cutlery-013.wav | kretopi | FSD50K, clip 406441 | CC0 1.0 |
| froth.wav | milk frothing | tkesslert | FSD50K, clip 218285 | CC0 1.0 |
| ice.wav | soda in ice.wav | makemebad | FSD50K, clip 95741 | CC0 1.0 |
| blender.wav | handblender1.wav | UncleSigmund | FSD50K, clip 31632 | CC0 1.0 |
| sewing.wav | sewing machine.wav | temawas | FSD50K, clip 133048 | CC0 1.0 |
| vending.wav | JM_MISC_Coin 01 - Falling from Machine.wav | Julien Matthey | FSD50K, clip 112813 | CC0 1.0 |
| clink.wav | Champagne glasses | idabrandao | FSD50K, clip 382982 | CC0 1.0 |
| squeak.wav | Rubber duck toy squeaking.wav | panmaterac | FSD50K, clip 201285 | CC0 1.0 |
| ball.wav | 5.wav | adcbicycle | FSD50K, clip 13957 | CC0 1.0 |
| pop_table.wav | Tischbombe_2.wav | Thomas Bruderer | FSD50K, clip 343091 | CC0 1.0 |
| pop_cork.wav | Cork pop.wav | mfearnley | FSD50K, clip 434143 | CC0 1.0 |
| pop_balloon.wav | Balloon-Burst-05-edit.wav | Gniffelbaf | FSD50K, clip 82117 | CC0 1.0 |
| car_0.wav | Car by slow Acura DonFX.wav | Donmann | FSD50K, clip 237339 | CC0 1.0 |
| car_1.wav | Car by Med Smart Car DonFX.wav | Donmann | FSD50K, clip 233465 | CC0 1.0 |
| car_2.wav | nissan-leaf | Eelke | FSD50K, clip 170421 | CC0 1.0 |
| car_horn.wav | Car_horn_short.wav | Adam_N | FSD50K, clip 164625 | CC0 1.0 |
| bike_bell.wav | Field recording bicycle bell recording with zoom h2n | Garuda1982 | FSD50K, clip 417076 | CC0 1.0 |
| horn_two.wav | Ship hooter twice.wav | mikewest | FSD50K, clip 394221 | CC0 1.0 |
| horn_long.wav | Ship hooter twice.wav | mikewest | FSD50K, clip 394221 | CC0 1.0 |
| dog_0.wav | bark02.wav | KFerentchak | FSD50K, clip 235913 | CC0 1.0 |
| dog_1.wav | one bark of a poodle dog | fabiopx | FSD50K, clip 170015 | CC0 1.0 |
| cat_0.wav | cat meow | tuberatanka | FSD50K, clip 110011 | CC0 1.0 |
| cat_1.wav | Cat_meow_once.wav | daboy291 | FSD50K, clip 138044 | CC0 1.0 |
| hens.wav | Chickens & Hens | musicradiocreative | FSD50K, clip 197103 | CC0 1.0 |
| hen.wav | Chicken - Buck 4 - 96kHz.wav | JarredGibb | FSD50K, clip 233095 | CC0 1.0 |
| rooster.wav | Rooster - Crow 2 - 96kHz.wav | JarredGibb | FSD50K, clip 233160 | CC0 1.0 |
| cow.wav | Cow - Moo 3 - 96kHz.wav | JarredGibb | FSD50K, clip 233128 | CC0 1.0 |
| gull_0.wav | Seagulls_Circling.wav | ahill86 | FSD50K, clip 207131 | CC0 1.0 |
| gull_1.wav | Seagulls_Circling.wav | ahill86 | FSD50K, clip 207131 | CC0 1.0 |
| gull_2.wav | 110728_01 (10) seagull.wav | toiletrolltube | FSD50K, clip 174896 | CC0 1.0 |
| bird_0.wav | Birdsong at Equity Road, Leicester 29.04.11.wav | LeicesterSoundmap | FSD50K, clip 148155 | CC0 1.0 |
| bird_1.wav | Birdsong at Equity Road, Leicester 29.04.11.wav | LeicesterSoundmap | FSD50K, clip 148155 | CC0 1.0 |
| bird_2.wav | Birdsong single isolated.wav | Adam_N | FSD50K, clip 164483 | CC0 1.0 |
| bird_3.wav | Birdsong 01 (Carmarthen).aif | TicAshfield | FSD50K, clip 245704 | CC0 1.0 |
| rise_0.wav | BottleRocket15.wav | kingsrow | FSD50K, clip 349818 | CC0 1.0 |
| rise_1.wav | whistlingrocket_3.wav | j1987 | FSD50K, clip 140725 | CC0 1.0 |
| lift.wav | Sammy's Best - Single Shot 5 | sloppyjoe24 | FSD50K, clip 325668 | CC0 1.0 |
| burst_0.wav | fireworks impact3.wav | schafferdavid | FSD50K, clip 198338 | CC0 1.0 |
| burst_1.wav | fireworks impact18.wav | schafferdavid | FSD50K, clip 198349 | CC0 1.0 |
| burst_2.wav | fireworks impact17.wav | schafferdavid | FSD50K, clip 198335 | CC0 1.0 |
| burst_3.wav | NYE Boom.wav | LOVEBURD | FSD50K, clip 376658 | CC0 1.0 |
| salute_0.wav | fireworks impact8.wav | schafferdavid | FSD50K, clip 198343 | CC0 1.0 |
| salute_1.wav | fireworks impact11.wav | schafferdavid | FSD50K, clip 198327 | CC0 1.0 |
| sparks.wav | fireworks impact6.wav | schafferdavid | FSD50K, clip 198345 | CC0 1.0 |
| crackle.wav | Firework Cluster | j1987 | FSD50K, clip 140717 | CC0 1.0 |
| bangers.wav | rope firecracker | j1987 | FSD50K, clip 140710 | CC0 1.0 |
| whip_0.wav | swish whip.wav | blukotek | FSD50K, clip 254871 | CC0 1.0 |
| whip_1.wav | swish whip.wav | blukotek | FSD50K, clip 254871 | CC0 1.0 |
| swish.wav | swish Bamboo pole w insect net 11.wav | ra_gun | FSD50K, clip 75543 | CC0 1.0 |
| plop_0.wav | Water splash 4.wav | Adam_N | FSD50K, clip 164591 | CC0 1.0 |
| plop_1.wav | Water splash 2.wav | Adam_N | FSD50K, clip 164593 | CC0 1.0 |
| splash_0.wav | Water splash 6.wav | Adam_N | FSD50K, clip 164595 | CC0 1.0 |
| splash_1.wav | Medium Splash 1.aif | timgormly | FSD50K, clip 148317 | CC0 1.0 |
| reel.wav | Freewheel clicks.wav | donkpow | FSD50K, clip 156996 | CC0 1.0 |
| creak_0.wav | CHAIR,_WOODEN_SQUEAKS2.wav | rightpurdy | FSD50K, clip 159645 | CC0 1.0 |
| creak_1.wav | CHAIR,_WOODEN_SQUEAKS2.wav | rightpurdy | FSD50K, clip 159645 | CC0 1.0 |
| crack.wav | Stick Snap 1.wav | worthahep88 | FSD50K, clip 319231 | CC0 1.0 |
| tape_0.wav | Packing tape; quick_1-2.aif | domrodrig | FSD50K, clip 119094 | CC0 1.0 |
| tape_1.wav | duct tape tear rip | AlaskaRobotics | FSD50K, clip 245198 | CC0 1.0 |
| box_0.wav | CardboardBoxes_04.wav | JoeNovice | FSD50K, clip 215472 | CC0 1.0 |
| box_1.wav | CardboardBoxes_04.wav | JoeNovice | FSD50K, clip 215472 | CC0 1.0 |
| box_2.wav | CardboardBoxes_04.wav | JoeNovice | FSD50K, clip 215472 | CC0 1.0 |
| box_heavy.wav | box crash.mp3 | animationIsaac | FSD50K, clip 149899 | CC0 1.0 |
| keys.wav | Keys jangling then dropped.wav | lolamadeus | FSD50K, clip 157916 | CC0 1.0 |
| jet_in.wav | Jet Plane 6 (cleanest recording) | cliftonmcarlson | FSD50K, clip 251962 | CC0 1.0 |
| jet_out.wav | Airplane Flyby | oscaraudiogeek | FSD50K, clip 431206 | CC0 1.0 |
| prop.wav | A small propeller plane.wav | straget | FSD50K, clip 403316 | CC0 1.0 |
| rocket.wav | ps_fast_flighby_01.wav | laribum | FSD50K, clip 215447 | CC0 1.0 |
| siren.wav | MISC_Police_Siren_Wailer_Static_001.wav | conleec | FSD50K, clip 159753 | CC0 1.0 |
| ambulance.wav | Ambulance Siren | LanDub | FSD50K, clip 184623 | CC0 1.0 |
| fog_horn.wav | foghorn.wav | tec studios | FSD50K, clip 99630 | CC0 1.0 |
| stadium.wav | crowd_cheering_and_clapping.wav | djnicke | FSD50K, clip 410868 | CC0 1.0 |
| splash_big.wav | water splash | audiosmedia | FSD50K, clip 243519 | CC0 1.0 |
| log_drum.wav | Log Drum (slitdrum3_mp_3.wav) | Samulis | FSD50K, clip 375696 | CC0 1.0 |
