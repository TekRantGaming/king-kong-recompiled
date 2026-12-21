// Task 332 (owner, 20 Oct, DECISIONS row B): the rules of the startup movies the launcher plays (startup_movies.h),
// without a window. After the first-time setup (Finish setup or Skip all) they ALWAYS play once, with a pop-up first
// when kk_skip_intros is on (its choice counts from the next start); later the launcher opened from the desktop plays
// them unless kk_skip_intros is on. The game's three logo movies (the ones intros.cpp skips at the game's own boot),
// from the player's game files, then the owner's TRG Studios movie last (shipped in launcher/video). The save notice
// loop always follows them (loading_loop_logic.h).
#pragma once

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace kk::startup_movies {

// Whether the movies play: always right after the setup, else unless the player skips them.
inline bool Play(bool after_setup, bool skip_intros) { return after_setup || !skip_intros; }

// The pop-up before them ("The startup movies play this first time..."): after the setup with skip on.
inline bool AskFirst(bool after_setup, bool skip_intros) { return after_setup && skip_intros; }

// A launcher that opens plays them itself when it was opened from the desktop (`open_on` empty: not one the game
// started on its way back, nor one restarted for a shader rebuild), with the game files there and no first-time setup
// waiting (that one plays them when it is done).
inline bool AtLauncherStart(const std::string& open_on, bool files_ok, bool setup_pending, bool skip_intros) {
  return open_on.empty() && files_ok && !setup_pending && Play(false, skip_intros);
}

// In order: the game's logos (from the game files: <game>/Video), then the TRG Studios movie (<program>/launcher/video).
inline std::vector<std::filesystem::path> Files(const std::filesystem::path& game_dir,
                                                const std::filesystem::path& program_dir) {
  return {game_dir / "Video" / "Ubisoft.wmv", game_dir / "Video" / "Universal.wmv", game_dir / "Video" / "Wingnut.wmv",
          program_dir / "launcher" / "video" / "trg-startup.mp4"};
}

// Where the picture is, in seconds since the movie's first frame: the sound's position while it plays (so the picture
// keeps with it), else the launcher's own frame clock carried on from there (a movie without sound, or after it).
inline double Clock(double own, double sound, bool sound_playing) { return sound_playing ? sound : own; }

// The sound's position for Clock(), between the audio device's reads. The device takes the sound from the stream one
// block at a time, so "the sound taken so far" (all that SDL can tell) stands still and then jumps by a block: about
// 10 ms on Windows, 1024 frames (21 ms) with PipeWire and PulseAudio, more with a larger device buffer. A picture
// that follows the jumps is shown unevenly: with 21 ms blocks only a quarter to a third of a 30 frames a second
// movie's frames are on a 60 Hz screen for their 2 refreshes (the rest for 1 or 3), and with 43 ms blocks one frame
// in five is never shown (Linux: choppy startup movies; kk/tests/menu_scene_tests.cpp has the numbers). The device
// plays what it took evenly, so the position is taken from a steady clock instead, set against the low points of
// "taken" (just before each read, where the device has played all it took). It never passes what was taken, so
// sound that stops holds the picture as before.
class SoundClock {
 public:
  // The sound starts again from 0 (a new movie).
  void Reset() { *this = SoundClock(); }

  // `now`: seconds on a steady clock; `taken`: seconds of this movie's sound the device has taken so far.
  // Returns the sound's position in seconds; it never goes back.
  double At(double now, double taken) {
    const double ahead = taken - now;
    if (taken <= 0.0) {
      // Before the device's first read there is nothing to smooth: only the last look is kept, the nearest thing to
      // the moment the sound starts.
      count_ = next_ = 0;
      offset_ = ahead;
      started_ = true;
    }
    samples_[next_] = {now, ahead};
    next_ = (next_ + 1) % kSamples;
    if (count_ < kSamples) ++count_;
    double low = ahead;
    for (int i = 0; i < count_; ++i)
      if (now - samples_[i].at <= kWindow && samples_[i].ahead < low) low = samples_[i].ahead;
    if (!started_) {
      started_ = true;
      offset_ = low;
    } else {
      const double step = std::max(0.0, now - last_) * kDrift;
      // Up (the clocks drift apart, or the first looks missed the low points): slowly, it is never seen. Down (the
      // sound fell behind): a quarter of the way each look, and `taken` below holds the picture meanwhile.
      offset_ = low > offset_ ? std::min(low, offset_ + step)
                              : std::max(low, offset_ - std::max(step, (offset_ - low) * 0.25));
    }
    last_ = now;
    position_ = std::max(position_, std::clamp(now + offset_, 0.0, std::max(taken, 0.0)));
    return position_;
  }

 private:
  static constexpr int kSamples = 64;
  static constexpr double kWindow = 1.0;  // seconds of looks the low point is taken from (10 and more device reads)
  static constexpr double kDrift = 0.05;  // the position runs at most 5% fast or slow to follow the low points
  struct Sample {
    double at = 0, ahead = 0;
  };
  Sample samples_[kSamples];
  int count_ = 0, next_ = 0;
  bool started_ = false;
  double offset_ = 0, last_ = 0, position_ = 0;
};

}  // namespace kk::startup_movies
