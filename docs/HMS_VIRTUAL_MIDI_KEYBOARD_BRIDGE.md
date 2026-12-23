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
The repository contains endpoint enumeration/open/send transport and a platform contract test. The standalone capture app, automatic loopMIDI port creation, routing/settings panel, worker queue from the pitch tracker, and real DAW compatibility tests remain to be integrated. This code is not yet a user-ready virtual MIDI keyboard application.
