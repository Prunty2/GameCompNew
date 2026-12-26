#include "Soundscape.h"

#include "Voyage.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

#include <algorithm>
#include <atomic>
#include <cmath>

// Only the atomic controls cross threads. The wave owns a reference to its mixer
// so a final callback can safely finish after EndPlay, without touching the actor.
struct FSoundscape::FMixer {
  static constexpr int Rate = 48000;
  static constexpr float Radians = 6.2831853f / Rate;
  std::atomic<float> Motor{-1}; // Negative when the engine is off, zero at idle.
  std::atomic<float> Depth{0};
  std::atomic<float> Drag{0}; // Positive for a run, negative when winding in.
  std::atomic<bool> Silent{false};
  std::atomic<Fshing::Cue> Event{Fshing::Cue::None};
  enum class EFootfall { None, Timber, Steel };
  std::atomic<EFootfall> Footfall{EFootfall::None};

  // Short damped impacts share a fixed voice pool. Delay is in samples.
  struct FImpact {
    int Delay = 0;
    float Phase = 0, Pitch = 0, Sweep = 0;
    float Gain = 0, Decay = 0, Grit = 0, Attack = 1;
  };
  std::array<FImpact, 16> Impacts{};
  unsigned Seed = 3271;
  float Master = 0, Engine = 0, Speed = 0, Submerged = 0;
  float Crank = 0, Swell = 0, Ripple = 0;
  float Foam = 0, Wash = 0, Rumble = 0, Body = 0, Drift = 0;
  int ToBubble = 0, ToClick = 0;

  float Noise() {
    Seed = Seed * 1664525u + 1013904223u;
    return static_cast<float>(Seed >> 8) / 8388608.f - 1.f;
  }

  void Hit(int DelayMs, float Hz, float LengthMs, float Level, float Grit, float SweepHz = 0) {
    const float Samples = LengthMs * (Rate / 1000);
    // Recycle the quietest tail first, preserving delayed strikes in a winch cue.
    FImpact* Voice = &Impacts[0];
    for (FImpact& H : Impacts) {
      if (H.Gain < Voice->Gain) Voice = &H;
    }
    *Voice = {
      DelayMs * (Rate / 1000), 0, Radians * Hz * (1 + .045f * Noise()),
      Radians * SweepHz / Samples, Level, std::exp(-5.f / Samples), Grit, 1
    };
  }

  void Splash(float Level) {
    Hit(0, 96, 368, Level * .74f, 1.25f, -52);
    Hit(22, 165, 570, Level * .46f, 2.4f, -120);
    for (int i = 0; i < 9; ++i) {
      Hit(12 + i * (12 + i * 3), 540 + 355 * Noise(), 83 + 42 * Noise(), Level * .25f, .56f, 204);
    }
  }

  void Cue(Fshing::Cue Sound) {
    using Fshing::Cue;
    switch (Sound) {
      case Cue::None: break;
      case Cue::Dock:
        Hit(0, 91, 370, .22f, .45f, -39);
        Hit(95, 361, 135, .10f, .8f);
        break;
      case Cue::Cast:
        Hit(0, 1760, 54, .12f, .7f);
        Splash(.13f);
        break;
      case Cue::Bite:
        Hit(0, 258, 125, .24f, .65f, -175);
        Hit(38, 1490, 97, .13f, .6f);
        break;
      case Cue::Run:
        Hit(0, 480, 112, .114f, 1.34f, 110);
        Hit(14, 1739, 66, .073f, .83f);
        break;
      case Cue::Calm:
        Hit(0, 385, 140, .14f, .34f);
        Hit(53, 151, 150, .12f, .38f);
        break;
      case Cue::Land:
        Splash(.2f);
        Hit(233, 126, 270, .24f, .46f, -40);
        Hit(381, 186, 162, .10f, .68f);
        break;
      case Cue::Escape:
        Hit(0, 1980, 46, .13f, 1.95f, -540);
        Hit(75, 269, 305, .085f, 1.28f, -140);
        break;
      case Cue::Sale: // Small metal pieces skitter across the counter.
        for (int i = 0; i < 6; ++i) Hit(i * 32, 2880 + Noise() * 880, 95, .065f, .57f);
        Hit(204, 177, 163, .11f, .66f);
        break;
      case Cue::Upgrade:
        Hit(0, 641, 184, .14f, .85f);
        Hit(121, 1760, 114, .09f, .44f);
        Hit(123, 289, 220, .16f, .56f);
        break;
      case Cue::Winch:
      case Cue::Complete:
        for (int i = 0; i < 9; ++i) Hit(i * (79 - 3 * i), 755, 80, .088f, 1.2f);
        Hit(500, 98, 460, .22f, .61f);
        if (Sound == Cue::Complete) {
          Hit(596, 310, 360, .16f, .6f);
          Hit(598, 1023, 530, .053f, .18f);
        }
        break;
      case Cue::Denied:
        Hit(0, 145, 105, .16f, .86f);
        Hit(86, 145, 105, .13f, .86f);
        break;
    }
  }

  float ImpactSample(float Texture) {
    float Sample = 0;
    for (FImpact& H : Impacts) {
      if (H.Gain < .0001f) continue;
      if (H.Delay > 0) {
        --H.Delay;
        continue;
      }
      H.Phase += H.Pitch;
      H.Pitch += H.Sweep;
      H.Attack = std::max(0.f, H.Attack - .04f);
      Sample += (1 - H.Attack) * H.Gain * (std::sin(H.Phase) + H.Grit * Texture);
      H.Gain *= H.Decay;
    }
    return Sample;
  }

  void Render(int16* PCM, int Count) {
    const bool bMute = Silent.load();
    const float Throttle = Motor.load();
    const float Dive = Depth.load();
    const float Reel = Drag.load();
    const auto Sound = Event.exchange(Fshing::Cue::None);
    const auto Step = Footfall.exchange(EFootfall::None);
    if (bMute && Master == 0) {
      std::fill_n(PCM, Count, 0);
      return;
    }
    if (!bMute) {
      Cue(Sound);
      if (Step != EFootfall::None) {
        const bool bSteel = Step == EFootfall::Steel;
        Hit(0, bSteel ? 219 : 117, 196, .131f, .54f, -54);
        Hit(36, bSteel ? 1264 : 317, bSteel ? 192 : 89, .052f, 1.1f);
      }
    }
    for (int i = 0; i < Count; ++i) {
      Master = bMute ? std::max(0.f, Master - .0015f) : std::min(1.f, Master + .00027f);
      Engine += .00022f * ((Throttle >= 0 ? 1.f : 0.f) - Engine);
      Speed += .00019f * (std::max(0.f, Throttle) - Speed);
      Submerged += .00018f * (Dive - Submerged);

      // Separate the hiss of spray from the slow movement of the water. Diving
      // leaves only the low wash, with occasional short rising bubble sounds.
      const float White = Noise();
      Foam += .49f * (White - Foam);
      Wash += .125f * (Foam - Wash);
      Rumble += .032f * (Wash - Rumble);
      Body += .038f * (Rumble - Body);
      Drift += .0038f * (Body - Drift);
      Swell += Radians * .237f;
      Ripple += Radians * .611f;
      if (Swell >= 6.2831853f) Swell -= 6.2831853f;
      if (Ripple >= 6.2831853f) Ripple -= 6.2831853f;
      const float Lap = .61f + .28f * std::sin(Swell) + .19f * std::sin(Ripple);
      const float Surface = (1 - Submerged) * Lap * Lap * (1 + 1.3f * Speed);
      float Mix = (Body - Drift) * (.15f + .19f * Submerged)
        + Surface * (.25f * (Rumble - Body) + .077f * (Wash - Rumble) + (.008f + .042f * Speed) * (Foam - Wash));
      if (--ToBubble <= 0) {
        ToBubble = static_cast<int>(Rate * (.124f + .112f * Noise()) / (.33f + Lap + Speed));
        const float Size = .5f + .5f * Noise();
        Hit(0, 815 - 639 * Size, 38 + 76 * Size, (.031f * Lap + .016f * Submerged) * (.6f + Size),
          .4f, 98 + 145 * Submerged);
      }

      // Uneven firing pulses and prop wash track the hull through idle, reverse
      // and boost. Keep phase continuous as the engine winds down at the pier.
      Crank += Radians * (28 + 53 * Speed + Rumble * 5 + .65f * std::sin(Ripple));
      if (Crank >= 6.2831853f) Crank -= 6.2831853f;
      const float Pulse = std::sin(Crank);
      const float Exhaust = std::sin(2 * Crank + .5f * Pulse) + .36f * std::sin(4 * Crank);
      Mix += Engine * (.017f + .055f * Speed) * (Exhaust + .4f * Pulse + .75f * Wash);
      if (Reel == 0) {
        ToClick = 0;
      } else if (--ToClick <= 0) {
        ToClick = static_cast<int>(Rate / (Reel < 0 ? 9.f : 17.f + 23.f * Reel));
        Hit(0, Reel < 0 ? 656 : 1252, 42, Reel < 0 ? .061f : .065f + .05f * Reel, 1.1f);
      }
      Mix += ImpactSample(Foam);
      PCM[i] = static_cast<int16>(32767.f * Master * std::clamp(Mix, -.98f, .98f));
    }
    if (bMute && Master == 0) Impacts = {};
  }
};

FSoundscape::FSoundscape() = default;

void FSoundscape::Update(UWorld* World, const Fshing::Voyage& V, float DeltaSeconds, bool bSilent) {
  using Fshing::Mode;
  if (!IsValid(World) || !World->bAllowAudioPlayback || !World->GetAudioDeviceRaw()) {
    Stop();
    LastCue = V.cueId;
    return;
  }
  if (Output && (!IsValid(Output.Get()) || Output->GetWorld() != World || !Output->IsPlaying())) Stop();

  if (bSilent) {
    if (Mixer) {
      Mixer->Silent = true;
      Mixer->Event = Fshing::Cue::None;
      Mixer->Footfall = FMixer::EFootfall::None;
    }
    LastCue = V.cueId;
    LastProgress = V.progress;
    bWalking = false;
    ReelTime = 0;
    return;
  }

  const bool bStart = !Output;
  if (bStart) {
    auto* Wave = NewObject<USoundWaveProcedural>();
    Wave->SetSampleRate(FMixer::Rate);
    Wave->NumChannels = 1;
    Wave->Duration = INDEFINITELY_LOOPING_DURATION;
    Wave->bLooping = true;
    Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
    Output.Reset(UGameplayStatics::CreateSound2D(World, Wave, 1, 1, 0, nullptr, false, false));
    if (!Output) return;
    Mixer = MakeShared<FMixer, ESPMode::ThreadSafe>();
    // Supply exactly one requested block per callback. A paused device cannot
    // accumulate data and the game thread never has to feed an audio FIFO.
    Wave->OnSoundWaveProceduralUnderflow.BindLambda([State = Mixer](USoundWaveProcedural* Source, int32 Count) {
      int16 PCM[DEFAULT_PROCEDURAL_SOUNDWAVE_BUFFER_SIZE];
      while (Count > 0) {
        const int32 Samples = std::min(Count, DEFAULT_PROCEDURAL_SOUNDWAVE_BUFFER_SIZE);
        State->Render(PCM, Samples);
        Source->QueueAudio(reinterpret_cast<const uint8*>(PCM), Samples * sizeof(int16));
        Count -= Samples;
      }
    });
    Output->bIsUISound = false;
  }

  const bool bFight = V.mode == Mode::Fight;
  Mixer->Motor = V.mode == Mode::Sail
    ? static_cast<float>(std::min(1.0, V.groundSpeed() / 23.0 + .27 * std::abs(V.throttle)) + (V.boosting ? .16 : 0)) : -1.f;
  Mixer->Depth = V.mode == Mode::Dive || bFight
    ? .78f + .22f * static_cast<float>(std::clamp(V.hook.y / 5.5, 0.0, 1.0)) : 0.f;
  ReelTime = bFight && V.progress > LastProgress ? .065f : std::max(0.f, ReelTime - DeltaSeconds);
  const float Ratchet = V.running ? .1f + static_cast<float>(V.tension) : (ReelTime > 0 ? -1.f : 0.f);
  Mixer->Drag = bFight ? Ratchet : 0.f;
  Mixer->Silent = false;
  if (V.cueId != LastCue) Mixer->Event = V.cue;

  const bool bWalkingNow = V.mode == Mode::Walk && V.moving;
  if (bWalkingNow) {
    constexpr double StepMetres = 1.8;
    Stride = bWalking ? Stride + std::hypot(V.walker.x - LastX, V.walker.y - LastY) : StepMetres;
    if (Stride >= StepMetres) {
      Stride = std::fmod(Stride, StepMetres);
      Mixer->Footfall = V.port == 2 ? FMixer::EFootfall::Steel : FMixer::EFootfall::Timber;
    }
  }
  LastX = V.walker.x;
  LastY = V.walker.y;
  LastProgress = V.progress;
  LastCue = V.cueId;
  bWalking = bWalkingNow;
  if (bStart) Output->Play();
}

void FSoundscape::Stop() {
  if (IsValid(Output.Get())) {
    Output->Stop();
    Output->DestroyComponent();
  }
  Output.Reset();
  Mixer.Reset();
  bWalking = false;
  ReelTime = 0;
}
