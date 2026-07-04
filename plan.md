# Radio Simulation Project Plan

I actually think this is an excellent project because it naturally breaks into small pieces that you can verify one at a time. The biggest mistake people make when writing radio software is trying to build the transmitter and receiver together. Instead, build a "virtual universe" where all signals exist, and then connect transmitters and receivers to it.

I would structure the project like this.

# Phase 1 – Build the Virtual Air

Forget AM, tuning, and receivers for now.

Create one object whose only purpose is to represent "everything in the air."

```
VirtualAir
│
├── sample_rate = 192000
├── time
└── spectrum_buffer
```

Every station will write into this one buffer.

Think of it like this:

```
          Station A
             │
             ▼

          Station B
             │
             ▼

          Station C
             │
             ▼

      +----------------+
      |  Virtual Air   |
      |                |
      |  One waveform  |
      +----------------+
```

Nothing receives yet.

### Goal

Plot the waveform.

Verify it changes over time.

---

# Phase 2 – One AM Station

Now make one station.

```
Station

Carrier = 20 kHz

Input

Music.wav
```

AM modulation is simply

```
carrier = cos(2πft)

output = (1 + audio) * carrier
```

Feed that into Virtual Air.

### Test

Compute an FFT of the Virtual Air buffer.

You should see one spike at 20 kHz.

```
Amplitude

|
|          /\
|         /  \
|________/____\____________

       20kHz
```

If you see that peak, Phase 2 works.

---

# Phase 3 – Receiver

Now make a receiver.

```
Receiver

Frequency

20 kHz
```

The receiver should

* multiply by the same carrier
* low-pass filter
* output audio

```
Air

↓

Multiply

↓

Low Pass

↓

Recovered Audio
```

### Test

Play the recovered audio.

If it sounds like the original song, you've built a radio.

Nothing else matters yet.

---

# Phase 4 – Add a Second Station

Now add

```
20 kHz

Music
```

and

```
50 kHz

Voice
```

Virtual Air becomes

```
Music

+
Voice

=

One waveform
```

### Test

Receiver tuned to 20 kHz

Only music.

Receiver tuned to 50 kHz

Only voice.

If that works, you've now created a real multi-station radio simulation.

---

# Phase 5 – Make the Tuning Knob Continuous

Instead of

```
20 kHz
```

allow

```
20.000

20.001

20.002

...

50.000
```

Now you'll hear

* the station
* partial overlap
* whistles
* adjacent channel interference

Exactly like an old AM radio.

---

# Phase 6 – Bandwidth

Now make the receiver filter adjustable.

Wide

```
===========
```

Narrow

```
====
```

Wide receives more interference.

Narrow removes nearby stations.

This suddenly feels like a real radio.

---

# Phase 7 – Noise

Now create another object

```
Noise Generator
```

It continuously generates

```
White noise

Pink noise

Impulse noise

Static
```

Add it to Virtual Air.

```
Stations

+

Noise

=

Virtual Air
```

Now weak stations become difficult to hear.

---

# Phase 8 – Multiple Receivers

Now make several receivers.

```
Receiver A

20 kHz

Receiver B

40 kHz

Receiver C

75 kHz
```

They all listen to the same Virtual Air.

No copying.

No separate worlds.

One universe.

---

# Phase 9 – RC Data Instead of Audio

Instead of audio,

generate control values.

```
Throttle

Steering

Buttons

Servo

Camera
```

Encode them into packets

```
Throttle = 0.63

Steering = -0.15

Button = 1
```

Transmit those as a digital data stream over one AM channel. The receiver demodulates the channel, recovers the bits, checks a checksum, and updates the RC vehicle's controls.

---

# Phase 10 – Lots of Stations

Eventually your universe might look like

```
20 kHz   Music

35 kHz   RC Car 1

50 kHz   Music

75 kHz   RC Plane

90 kHz   Voice Chat

120 kHz  Weather

150 kHz  Telemetry
```

All simultaneously occupying one shared spectrum.

---

# Phase 11 – Spectrum Display

This is where the project becomes really satisfying.

Display an FFT of the Virtual Air signal in real time.

```
Amplitude

^

|        /\

|       /  \

|   /\

|  /  \          /\

|_/____\________/__\________ Frequency

20k   35k      75k
```

As stations transmit, peaks appear and disappear. When you tune a receiver, you can visually see which signal you're selecting.

---

## Suggested Software Architecture

Keep each part responsible for one job:

```
Audio Sources
    │
    ▼
AM Modulators
    │
    ▼
Virtual Air Mixer
    │
    ▼
Noise Generator
    │
    ▼
Shared RF Buffer
    │
    ├──────────────┐
    ▼              ▼
Receiver A     Receiver B
    │              │
    ▼              ▼
Demodulator    Demodulator
    │              │
    ▼              ▼
Audio         RC Decoder
```

This mirrors how a real radio environment works: there is one shared "air," many transmitters contribute energy to it, and every receiver independently tunes and demodulates the signal it wants.

## Verification Checklist

Build confidence by proving each stage before moving on:

| Phase | Expected Result                                                                                             |
| ----- | ----------------------------------------------------------------------------------------------------------- |
| 1     | Virtual Air buffer exists and updates over time.                                                            |
| 2     | FFT shows one carrier peak at the chosen frequency.                                                         |
| 3     | Receiver reproduces the original audio from that carrier.                                                   |
| 4     | Two stations can coexist; tuning selects the correct one.                                                   |
| 5     | Tuning between stations produces realistic fading and interference.                                         |
| 6     | Changing filter bandwidth affects adjacent-channel rejection.                                               |
| 7     | Added noise lowers reception quality in a realistic way.                                                    |
| 8     | Multiple receivers can independently tune different stations.                                               |
| 9     | Digital RC packets are correctly decoded and verified with checksums.                                       |
| 10    | Many simultaneous stations share the same virtual spectrum without interfering beyond normal radio effects. |

One recommendation that will make future expansion much easier is to process **complex I/Q samples** internally from the beginning, even if your first modulation is simple AM. It adds only a little complexity up front, but later allows you to add FM, single-sideband, digital modulation, fading, Doppler effects, and more realistic tuning without redesigning the entire system. It's the same mathematical foundation used by software-defined radios, so your fictional radio world can grow naturally into a very capable simulation.
