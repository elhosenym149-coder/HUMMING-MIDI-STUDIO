# HMS VST3 visual design system

## Direction
A compact, instrument-grade dark interface: precise, calm, readable at typical plugin-window sizes, and visually distinct from a generic web dashboard. Controls are grouped by musical intent rather than implementation detail.

## Palette
| Token | Hex | Use |
|---|---|---|
| Canvas | #10141B | Main background |
| Panel | #171E28 | Group surfaces |
| Raised panel | #202A37 | Reserved for future active/hover states |
| Field | #111923 | Parameter menus |
| Text | #F2F5F8 | Primary labels |
| Muted | #91A0B2 | Secondary labels |
| Accent gold | #E8B45B | Maqam identity and primary emphasis |
| Teal | #58C7B5 | Signal/MIDI activity accent |
| Line | #344151 | Dividers and control borders |

## Interface structure
1. Brand header and live-engine identity.
2. Maqam and tonic selection.
3. Interpretation mode and input gate.
4. MIDI expression: pitch-bend range, channel, velocity and note stability.
5. MIDI bypass and compact capability footer.

Discrete VST parameters use VSTGUI option menus so the editor derives choices from the actual parameter step count. Continuous parameters use sliders. Readouts bind to the same parameter tag; duplicate editable text fields are avoided.

## Iconography
- Gold waveform: voice/pitch capture.
- Teal interval grid: maqam/scale identity.
- Gold note: MIDI event output.
- Slate control mark: utility/bypass.
- assets/brand/hms-mark.svg is the scalable product mark.
- assets/brand/hms-icons.svg is the source icon strip for documentation and future host/editor surfaces.

The VSTGUI editor currently uses native controls and text glyphs to avoid runtime image-loading dependencies. SVG source assets are included for product identity; they are not claimed to be rasterized into the current VST3 bundle.

## Design references and implementation constraints
- Steinberg VSTGUI XML controls and control-tag binding: https://steinbergmedia.github.io/vst3_doc/vstgui/html/uidescription_x_m_l.html
- VSTGUI control attributes: https://steinbergmedia.github.io/vst3_doc/vstgui/html/uidescription_attributes.html
- Audio-plugin accessibility guidance emphasizes clear labels and grouping related controls: https://midi.org/wp-content/uploads/2025/03/ADC24-inclusive-design-workshop.pdf
- Audio-plugin component/theme inspiration: https://pluginui.com/

The current XML editor format is supported by the pinned VSTGUI SDK, although the newest VSTGUI documentation notes XML descriptions are deprecated in VSTGUI 4.10. A future migration to a modern editor format should be a separate, tested task.