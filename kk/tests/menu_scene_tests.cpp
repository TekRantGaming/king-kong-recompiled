// Task 330: the live main menu scene's rules (menu_scene_logic.h).
#include <cstdio>
#include <cstdlib>

#include "menu_scene_logic.h"
#include "loading_loop_logic.h"
#include "startup_movies_logic.h"

using namespace kk::menu_scene;

namespace {
// A startup movie's presentation without a window or an audio device: the device takes the sound `block` frames
// (48 kHz) at a time, the launcher paints `paint_hz` times a second and shows the newest frame of a `fps` movie
// whose time has come, by SoundClock (`smooth`) or by the raw "sound taken" (the player before SoundClock).
// `stall`: the device takes nothing between seconds 5 and 5.5.
struct Shown {
  int frames = 0;   // frames shown (after the first second)
  int dropped = 0;  // frames never shown
  int even = 0;     // frames on screen for exactly paint_hz / fps paints
  bool passed_taken = false, went_back = false;
  double stall_moved = 0;  // how far the picture moved over the last 0.4 s of the stall
};
Shown Present(int block, double fps, double paint_hz, bool smooth, bool stall = false) {
  const double period = block / 48000.0, paint = 1.0 / paint_hz;
  const int want = int(paint_hz / fps + 0.5);
  kk::startup_movies::SoundClock clock;
  Shown r;
  double next_read = period * 0.37, taken = 0, last = 0, stall_from = -1;
  int shown = -1, paints = 0;
  for (int i = 0; i < int(12 * paint_hz); ++i) {
    const double t = 100.0 + paint * 0.61 + i * paint;  // a steady clock does not start at 0
    while (100.0 + next_read <= t) {
      if (!stall || next_read < 5.0 || next_read >= 5.5) taken += period;
      next_read += period;
    }
    const double at = smooth ? clock.At(t, taken) : taken;
    if (at > taken + 1e-9) r.passed_taken = true;
    if (at < last - 1e-9) r.went_back = true;
    last = at;
    if (stall && t >= 105.1 && stall_from < 0) stall_from = at;
    if (stall && t < 105.5) r.stall_moved = at - (stall_from < 0 ? at : stall_from);
    const int due = int(at * fps + 1e-9);
    if (t < 101.0) {
      shown = due;
      paints = 1;
    } else if (due != shown) {
      ++r.frames;
      r.dropped += due - shown - 1;
      if (paints == want) ++r.even;
      shown = due;
      paints = 1;
    } else {
      ++paints;
    }
  }
  return r;
}
}  // namespace

static int failures = 0;
#define CHECK(x)                                                   \
  do {                                                             \
    if (!(x)) {                                                    \
      std::printf("FAILED line %d: %s\n", __LINE__, #x);           \
      ++failures;                                                  \
    }                                                              \
  } while (0)

int main() {
  // The decision (no setting, owner 20 Oct): live unless the scene cannot or should not run; the first reason wins.
  StartFacts f;
  CHECK(Decide(f) == Reason::kLive);
  { StartFacts g = f; g.files_ok = false; CHECK(Decide(g) == Reason::kNoFiles); }
  // Task 349c (owner, 21 Oct): another renderer runs the scene too (its shaders are not prepared by the launcher).
  { StartFacts g = f; g.native_renderer = false; CHECK(Decide(g) == Reason::kLive); }
  { StartFacts g = f; g.native_renderer = false; g.shaders_prepared = false; CHECK(Decide(g) == Reason::kLive); }
  { StartFacts g = f; g.shaders_prepared = false; CHECK(Decide(g) == Reason::kShadersNotPrepared); }
  { StartFacts g = f; g.shader_job = true; CHECK(Decide(g) == Reason::kShaderJob); }
  { StartFacts g = f; g.setup = true; CHECK(Decide(g) == Reason::kSetup); }
  { StartFacts g = f; g.off_this_session = true; CHECK(Decide(g) == Reason::kOffThisSession); }
  { StartFacts g = f; g.failed_this_version = true; CHECK(Decide(g) == Reason::kFailedBefore); }
  { StartFacts g = f; g.files_ok = false; g.shaders_prepared = false; CHECK(Decide(g) == Reason::kNoFiles); }
  // A fresh install, an update or a Rebuild: the scene starts later in the same launcher; only giving up does not.
  CHECK(MayStartLater(Reason::kNoFiles) && MayStartLater(Reason::kShadersNotPrepared) &&
        MayStartLater(Reason::kShaderJob) && MayStartLater(Reason::kSetup) && MayStartLater(Reason::kOffThisSession));
  CHECK(!MayStartLater(Reason::kLive) && !MayStartLater(Reason::kFailedBefore));
  for (int r = 0; r <= int(Reason::kFailedBefore); ++r) CHECK(ReasonText(Reason(r))[0] != '?');

  // The failure marker (task 349c): one failed start is counted, not given up on; 3 in a row give up for the
  // version; the second attempt of the same start does not count again; another version's is nothing.
  {
    const char* v = "2.0.0-beta.12";
    auto is = [](MarkerRead r, int n, bool gave_up) { return r.failed_starts == n && r.gave_up == gave_up; };
    CHECK(is(ReadMarker("starting 2.0.0-beta.12\n", v), 1, false));  // Beta 13 style, no count
    CHECK(is(ReadMarker("starting 2.0.0-beta.12 0\r\n", v), 1, false));
    CHECK(is(ReadMarker("starting 2.0.0-beta.12 1", v), 2, false));
    CHECK(is(ReadMarker("starting 2.0.0-beta.12 2", v), 3, true));
    CHECK(is(ReadMarker("starting 2.0.0-beta.12 0", v, true), 0, false));
    CHECK(is(ReadMarker("starting 2.0.0-beta.12 2", v, true), 2, false));
    CHECK(is(ReadMarker("failed 2.0.0-beta.12\r\n", v), 0, true));
    CHECK(is(ReadMarker("starting 2.0.0-beta.11 2\n", v), 0, false));
    CHECK(is(ReadMarker("failed 2.0.0-beta.11", v), 0, false));
    CHECK(is(ReadMarker("starting 2.0.0-beta.12 x", v), 0, false));
    CHECK(is(ReadMarker("", v), 0, false) && is(ReadMarker("garbage", v), 0, false));
    CHECK(StartingMarker(v, 2) == "starting 2.0.0-beta.12 2");
    CHECK(is(ReadMarker(StartingMarker(v, 0), v), 1, false));
  }

  // Start on the title: from the 10th read, 3 reads down in every 20.
  CHECK(!PressStartOnTitle(0) && !PressStartOnTitle(9));
  CHECK(PressStartOnTitle(10) && PressStartOnTitle(12) && !PressStartOnTitle(13) && !PressStartOnTitle(29));
  CHECK(PressStartOnTitle(30));

  // The tracker: the title presses Start until the start menu is asked for, then nothing; ready after the
  // start menu has been up for kReadyReads reads; leaving the start menu is not ready.
  Tracker t;
  int presses = 0;
  for (int i = 0; i < 40; ++i) {
    t.Step({kTitleLevel, false, 0});
    presses += t.start_pressed;
  }
  CHECK(presses == 6);  // reads 10-12 and 30-32
  t.Step({kTitleLevel, true, kStartMenuLevel});
  CHECK(!t.start_pressed);
  for (int i = 0; i < 50; ++i) {
    t.Step({kTitleLevel, true, kStartMenuLevel});
    CHECK(!t.start_pressed);
  }
  for (int i = 0; i < kReadyReads - 1; ++i) t.Step({kStartMenuLevel, false, 0});
  CHECK(!t.Ready());
  t.Step({kStartMenuLevel, false, 0});
  CHECK(t.Ready());
  t.Step({kStartMenuLevel, true, 100});  // something else loading: the stills again
  CHECK(!t.Ready());
  t.Step({1, false, 0});  // the universe level (boot): no presses, not ready
  CHECK(!t.start_pressed && !t.Ready());

  // The scene's frame rate: the player's cap up to 60, unlimited as 60, 10 while throttled.
  CHECK(SceneFrameCap(30, false) == 30 && SceneFrameCap(60, false) == 60 && SceneFrameCap(144, false) == 60);
  CHECK(SceneFrameCap(0, false) == 60 && SceneFrameCap(-1, false) == 60);
  CHECK(SceneFrameCap(30, true) == 10 && SceneFrameCap(0, true) == 10);

  // The mix: 0.6 s each way, frame times clamped.
  float m = 0;
  for (int i = 0; i < 36; ++i) m = StepMix(m, true, 1.0f / 60);
  CHECK(m > 0.99f);
  m = StepMix(m, false, 5.0f);  // a long frame moves at most 0.1 s worth
  CHECK(m > 0.8f);
  for (int i = 0; i < 40; ++i) m = StepMix(m, false, 1.0f / 60);
  CHECK(m == 0.0f);

  // Task 331: the loading loops. Which one: the notice from the desktop, Returning back from the game, none for a
  // launcher restarted for a shader rebuild.
  {
    using namespace kk::loading_loop;
    CHECK(KindForStart("") == Kind::kNotice);
    CHECK(KindForStart("play") == Kind::kReturning && KindForStart("chapters") == Kind::kReturning);
    CHECK(KindForStart("extras") == Kind::kReturning && KindForStart("benchmark") == Kind::kReturning);
    CHECK(KindForStart("rebuild") == Kind::kNone);
    // At least 3 s; then the scene (when one was started) or, without one, at once. Task 349c: a scene not up 30 s
    // after its start: a second attempt; the pictures only when that one is not up in 30 s either.
    CHECK(Step(2.9f, false, false, 0, false) == SceneStep::kWait && Step(3.0f, false, false, 0, false) == SceneStep::kEnd);
    CHECK(Step(2.9f, true, true, 5, false) == SceneStep::kWait && Step(3.1f, true, true, 5, false) == SceneStep::kEnd);
    CHECK(Step(20.0f, true, false, 20, false) == SceneStep::kWait && Step(29.0f, true, false, 29.9f, true) == SceneStep::kWait);
    CHECK(Step(28.0f, true, false, 30, false) == SceneStep::kRetry && Step(28.0f, true, false, 30, true) == SceneStep::kPictures);
    CHECK(Step(1.0f, true, false, 90, false) == SceneStep::kWait);  // after the startup movies: 3 s of the loop first
    CHECK(Step(40.0f, true, true, 40, true) == SceneStep::kEnd);
    CHECK(Cover(-1.0f) == 1.0f && Cover(0.0f) == 1.0f && Cover(0.25f) > 0.4f && Cover(0.25f) < 0.6f && Cover(0.5f) == 0.0f);
    // The tips go round: 0 first, the one after the last, back to 0 after the last one; junk starts again.
    CHECK(NextTip("", 12) == 0 && NextTip("0", 12) == 1 && NextTip("11", 12) == 0 && NextTip("5", 12) == 6);
    CHECK(NextTip("x", 12) == 0 && NextTip("-3", 12) == 0 && NextTip("40", 12) == 5 && NextTip("3", 0) == 0);
  }

  // Task 332: the startup movies. After the setup they always play (a pop-up first with skip on); later only from
  // the desktop, with the game files and no setup screen first, and not with kk_skip_intros on.
  {
    using namespace kk::startup_movies;
    CHECK(Play(true, true) && Play(true, false) && Play(false, false) && !Play(false, true));
    CHECK(AskFirst(true, true) && !AskFirst(true, false) && !AskFirst(false, true) && !AskFirst(false, false));
    CHECK(AtLauncherStart("", true, false, false));
    CHECK(!AtLauncherStart("", true, false, true));    // skip intros on
    CHECK(!AtLauncherStart("play", true, false, false) && !AtLauncherStart("rebuild", true, false, false));
    CHECK(!AtLauncherStart("", false, false, false));  // no game files yet
    CHECK(!AtLauncherStart("", true, true, false));    // a setup or update screen comes first
    const auto files = Files("G", "P");
    CHECK(files.size() == 4);
    CHECK(files[0].filename() == "Ubisoft.wmv" && files[1].filename() == "Universal.wmv" &&
          files[2].filename() == "Wingnut.wmv" && files[3].filename() == "trg-startup.mp4");
    CHECK(files[0].parent_path().filename() == "Video" && files[3].parent_path().filename() == "video");
    CHECK(Clock(1.0, 2.0, true) == 2.0 && Clock(1.0, 2.0, false) == 1.0);
  }

  // The picture follows the sound evenly whatever the audio device's block size (SoundClock). The raw "sound taken"
  // is kept here as the measure of what it replaces: Linux's 1024-frame blocks showed most frames of a 30 frames a
  // second movie for 1 or 3 refreshes of a 60 Hz screen, and larger blocks skipped frames.
  {
    using kk::startup_movies::SoundClock;
    std::printf("startup movie frames on screen for their 2 paints (30 fps movie, 60 paints a second), and dropped:\n");
    for (int block : {480, 1024, 2048, 4096}) {
      const Shown before = Present(block, 30, 60, false), now = Present(block, 30, 60, true);
      std::printf("  %4d-frame device blocks: before %3d%% even, %2d%% dropped; now %3d%% even, %d%% dropped\n", block,
                  100 * before.even / before.frames, 100 * before.dropped / (before.frames + before.dropped),
                  100 * now.even / now.frames, 100 * now.dropped / (now.frames + now.dropped));
      CHECK(now.dropped == 0);
      CHECK(now.even * 100 >= now.frames * 95);
      CHECK(!now.passed_taken && !now.went_back);
      CHECK(now.even >= before.even);
    }
    // What it replaces, so the test fails if the model stops showing the fault.
    CHECK(Present(1024, 30, 60, false).even * 100 < Present(1024, 30, 60, false).frames * 60);
    CHECK(Present(2048, 30, 60, false).dropped > 0);
    // A 29.97 frames a second logo movie, a 90 Hz screen, and a launcher painted 30 times a second by the scene.
    CHECK(Present(1024, 30000.0 / 1001, 60, true).dropped == 0);
    const Shown oled = Present(1024, 30, 90, true);
    CHECK(oled.dropped == 0 && oled.even * 100 >= oled.frames * 95);
    CHECK(Present(1024, 30, 30, true).dropped * 50 <= Present(1024, 30, 30, true).frames);
    CHECK(Present(1024, 30, 30, false).dropped > 4 * Present(1024, 30, 30, true).dropped);
    // Sound that stops (the device takes nothing for half a second) holds the picture, which then goes on evenly.
    const Shown stalled = Present(1024, 30, 60, true, true);
    CHECK(!stalled.passed_taken && !stalled.went_back && stalled.stall_moved < 0.001);
    CHECK(stalled.dropped == 0);
    // Nothing moves before the device's first read, and the position starts from 0 there.
    SoundClock clock;
    CHECK(clock.At(50.0, 0.0) == 0.0 && clock.At(50.5, 0.0) == 0.0);
    const double first = clock.At(50.516, 0.0213);
    CHECK(first > 0.0 && first <= 0.0213);
    clock.Reset();
    CHECK(clock.At(60.0, 0.0) == 0.0);
  }

  if (failures) return 1;
  std::printf("menu scene tests passed\n");
  return 0;
}
