# Stroller Run

A running app for the [UNA Watch](https://unawatch.com) for people who run pushing a stroller.
Pushing a stroller up a hill is hard work, and your pace doesn't show it. Stroller Run shows,
big on the screen, the pace you would run **on your own, on the flat, for the same effort**.
Your actual pace sits below it, so 5:30 in your training plan means 5:30 again, stroller or not.

The idea and the run screen's layout are inspired by
[Pramline](https://apps.garmin.com/en-US/apps/b797fe44-977b-4d36-bb6f-c1af3734d255), a Garmin
Connect IQ app by ThijsGer. No code from Pramline is used: the screen was drawn from scratch to
match its look, and the maths comes from the published sources under *How the solo pace is worked out*.

It is built on the UNA SDK's Running example. Everything that app does still works: recording
the run to a FIT file, laps, intervals, structured workouts, pace and heart-rate alerts, and the
run summary.

## The run screen

The first face of every run:

```
     ╭────┬───●───╮     the effort gauge: how much harder you're working than
       +40% effort      your pace shows (orange), or easier (green); the tick is 0
          3:58          the pace you would run on your own, on the flat
          solo
       5:35 actual      the pace you are actually running
     0.28 km  1:36      distance and time
     150 bpm  +6%       heart rate, and the grade: orange uphill, green downhill
```

The effort is the stroller and the hill together: +7 % on the flat with a stroller, +40 % up a
6 % climb.

The other faces (pace and distance, lap, averages, time and battery) follow, as in the Running
app. With the stroller switched off, "solo" reads **hill adj.**: your pace adjusted for the hill
only, and the effort is the hill's alone.

## Settings

### On the phone (the store's *Configure app*)

| Field | Default | |
|---|---|---|
| Weights in pounds | on | Off: the weights below are in kilograms |
| Stroller weight | 25 | The empty stroller |
| Child weight | 25 | Every child riding, added together |
| Extra load | 0 | Bags, water, anything else |

These are the app's configuration fields (`Output/app-manifest.json`). The phone writes them to
`app_config.json` beside the app on the watch. The app reads that file when it opens.

### On the watch: Settings › Stroller

| Row | R1 does |
|---|---|
| Stroller (on / off) | Switches the stroller on or off for the next runs |
| Stroller wt, Child, Extra load | Opens a list (0–150, extra 0–100). R1 saves, R2 goes back |
| Surface | Cycles Road, Gravel, Trail |

A weight changed on the watch is written back into the same `app_config.json` the phone edits,
so there is only ever one value. The phone shows it the next time you open *Configure app*.
Only the weight you changed is written: weights you never set keep following the defaults.
The unit is set on the phone only.

Stroller on/off and the surface change from run to run, so they live only on the watch, in
`settings.json`.

Your own body weight comes from your UNA profile. If it isn't set, the app uses 70 kg.

## How the solo pace is worked out

Effort means metabolic power. Running on your own costs about the same energy per kilogram per
metre at any running speed. So a given power has one "solo flat" speed: the power divided by the
flat cost. The app adds up the power your run takes, every second, and turns it back into that
speed:

```
soloSpeed / speed = hill(grade) × (1 + gait)
                  + pushed × g × (Crr + grade) / (eff × C₀ × runner)
```

| Term | What it is | Value |
|---|---|---|
| `hill(grade)` | How a hill changes the cost of running on your own: **Strava's 2017 grade-adjusted pace curve** | Table, ±45 % |
| `gait` | Running with both hands on the bar costs you your arm swing | 5 % |
| `pushed` | Stroller + children + extra load, kg | settings |
| `Crr` | Rolling resistance of jogging-stroller tyres | Road 0.010, Gravel 0.020, Trail 0.035 |
| `grade` | The slope; it lifts the stroller as well as you | sensor |
| `eff` | Effective efficiency of pushing work | 0.55 |
| `C₀` | Cost of running on the flat (Minetti 2002) | 3.6 J/kg/m |
| `runner` | Your body weight, kg | profile |

- **Downhill:** once gravity pulls the stroller harder than the wheels drag, you hold it back.
  Braking costs much less than pushing (a fifth of it here), and nothing is given back.
- **Calibration:** `gait` and `eff` are fitted so the stroller's share of the cost matches the
  treadmill studies of stroller running, as [Parent Pace](https://parentpace.app/how-it-works/)
  fitted them (1 + 0.07 + 3.5 × load ratio × grade). They agree within about 1 % from flat to
  10 % uphill. Studies: Sandbakk et al. 2020 (Frontiers in Physiology), Alcantara &
  Wall-Scheffler 2017 (PLOS ONE), Gregory et al. 2012 (IJSM).
- **Example:** a 70 kg runner pushing 50 lb at 5:33/km. On the flat that is worth 5:13/km
  solo. Up 6 % at 5:35/km, it is worth 3:58/km.
- **Grade:** the watch's own grade sensor when it reports one. Otherwise the app fits a
  least-squares line to the barometric altitude over the last 50 m of distance, so the
  barometer's jitter doesn't swing the reading.
- **Averages:** each second's distance is counted at what it is worth solo. The run's and the
  lap's average solo pace come from those totals, the same way the plain averages do.

The Strava curve is from [specialsauce](https://github.com/aaron-schroeder/specialsauce)
(MIT License, Copyright (c) 2022 Aaron Schroeder).

The code is in `Software/Libs`: `StrollerModel` (the formula), `GradeEstimator` (the slope),
`StrollerConfig` and `StrollerSetup` (the settings). Each has unit tests in `Tests/`.

### Personal calibration (version 2, in progress)

The solo pace will learn from you: your heart rate against your pace on solo runs, and how much
harder your own stroller really is to push on stroller runs. **Only runs recorded in Stroller Run
count.** A UNA app can read only its own files, so runs from the watch's Running app, Garmin or
anywhere else can't be used. Record solo runs in Stroller Run with the stroller switched off
(Settings › Stroller), and stroller runs with it on. The data stays on the watch.

Until there is enough of both, the solo pace uses the model below.

**Phase 1 (now): recording only.** Nothing on the watch face changes. Each saved run adds to two
files in the app's `Calibration/` folder:

- `runs.csv`, one line per run: stroller on/off, weight pushed, surface, your weight, time,
  distance, the run's **effort**, seconds in each heart-rate zone, and mean temperature.
- `stretches.csv`: steady one-minute stretches, each with speed, grade, heart rate and
  temperature. A stretch counts after the first 8 minutes, at a steady pace (within ±6 %),
  running (faster than 17:53 /mi), on grades within ±8 %, with a trusted heart rate for at least
  48 of its 60 seconds. The heart rate is taken 30 s later than the pace, since it lags.

The **effort** is `high` when at least half the run's time with a heart rate is in zone 4 or
above, from the zones set on the watch, and `normal` otherwise. Hard efforts, like a run club, a
race or a tempo run, read higher for the same pace, so the two are calibrated apart. Temperature
comes from the watch's ambient sensor. Above about 28 °C at the wrist, heart rate climbs about
1.4 bpm per °C at the same pace, so phase 2 has to take it into account.

**Planned:** phase 2 fits and shows your numbers, and phase 3 uses them. Personal numbers replace
the model's after **5 solo runs (10 mi)** and **8 stroller runs** per surface. Until then the
model is used.

### Not yet

- **Wind:** the UNA Watch has no weather feed. It would need a phone helper.
- **Heart-rate calibration, phases 2 and 3:** fitting and using what phase 1 records (above).
- **Solo pace in the FIT file and the run summary:** it is on the watch face only for now.
- **Stroller steps:** a setting to count the steps the wrist misses while both hands are on
  the bar. It will be calibrated against a second watch worn on the free arm.

## Layout

```
una-stroller-running/
├── Output/                 the .uapp, and app-manifest.json (the phone's config fields)
├── Resources/              launcher icons
├── Software/
│   ├── Libs/               the service, and the stroller model
│   └── Apps/
│       ├── Stroller-CMake/ builds the .uapp
│       └── TouchGFX-GUI/   the screens: StrollerGUI.touchgfx (Designer) and gui/
├── Tests/                  unit tests, and simulator scripts (sim/)
└── Tools/                  Docker scripts for the build, tests and simulator
```

## Building

Clone this repository beside the [UNA SDK](https://github.com/UNAWatch/una-sdk), in a folder
named `una-sdk`. With Docker Desktop running, from Git Bash:

```sh
Tools/build-uapp.sh [version]          # → Output/Stroller_<version>.uapp
Tools/run-tests.sh                     # unit tests
Tools/run-sim.sh Tests/sim/hill.txt    # simulator, headless → sim-out/hill/*.png
```

- `build-uapp.sh` builds the `una-uapp-build` image from `Tools/docker/Dockerfile.uapp` the first
  time.
- `run-sim.sh` needs the `una-app-sim` image, the same one as the other UNA apps.
- `Tests/sim/hill.txt` runs 40 s on the flat and then up a 6 % hill at 3 m/s. The simulator has
  no grade sensor, so the script lowers the barometric pressure as the runner climbs.
  `Tests/sim/explore.txt` goes through the stroller settings.

Check the configuration fields against the app's own copy of them after changing either:

```sh
python ../una-sdk/Utilities/Scripts/app_packer/validate_app_config.py \
    --check Output/app-manifest.json \
    --check-bounds Software/Libs/Sources/AppConfigFields.cpp
```

### Designer

Open `Software/Apps/TouchGFX-GUI/StrollerGUI.touchgfx` in TouchGFX Designer 4.26.1. After
changing a screen, generate code (F4, or
`C:\TouchGFX\4.26.1\designer\tgfx.exe generate -p StrollerGUI.touchgfx`). Then put back
`config/gcc/app.mk` and `config/msvs/Application.props`, because generation writes paths from
your own machine into them. Never edit `generated/`. A new source file goes in both
`simulator/gcc/Makefile` and `simulator/msvs/Application.vcxproj`.
