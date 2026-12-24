# HMS Virtual MIDI Keyboard Bridge

## Purpose
HMS can appear to a DAW as a MIDI keyboard input. This operating-system route is separate from VST3 host event output.

## Windows workflow
1. Install a virtual MIDI endpoint provider such as loopMIDI and create a port named **HMS Virtual MIDI**.
2. HMS enumerates Windows MIDI output endpoints and opens that port through WinMM.
3. In the DAW, choose **HMS Virtual MIDI** as the MIDI input for an instrument/MIDI track.
4. Arm and record the track. The DAW receives Note On/Off, Pitch Bend and Control Change messages.
5. Host Kontakt or another VST instrument on the destination instrument track.

The provider owns endpoint creation. HMS must not claim it created a system MIDI port merely by opening a WinMM output device. If the endpoint is absent or ambiguous, HMS reports the problem rather than silently selecting another device.

## Threading and timing
- The transport is for a worker/bridge thread. Never call WinMM from the VST3 audio callback; these calls may block.
- Stream live events as they are detected. Do not send an entire take as an un-timed burst. Offline takes use the Standard MIDI File writer or a future timestamp-aware playback scheduler.
- On stop/disconnect, send All Notes Off on all 16 channels and reset/close the endpoint.
- The bridge does not arm DAW tracks or control DAW transport. Those remain host/user responsibilities until a host-specific adapter exists.

## Implementation boundary
The VST3 now includes an optional **Virtual MIDI Keyboard** control. When enabled, detected Note On/Off, Pitch Bend and pitch-bend-range RPN messages are copied into a fixed-capacity single-producer/single-consumer queue. A dedicated worker thread opens the named Windows endpoint and sends messages; the audio callback performs no device I/O, locking, allocation or waiting. The feature is off by default and processor state version 4 remains compatible with versions 1–3.

The VST3 can send to the DAW virtual MIDI input independently of the host's own VST3 event-output route. The endpoint must still be created by a provider such as loopMIDI, and real FL Studio, Cubase AI 16 and Ableton Live Lite routing/recording tests remain release blockers. Standalone microphone capture and automatic virtual-port creation are not yet implemented.
