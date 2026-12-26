# Original vorbis.acm: copyright, attribution, and distribution terms

This project is a modernization of **Ogg Vorbis CODEC for MSACM (vorbis.acm)**, originally created by H. Mutsuki. The six legacy OVCM WAVE tags and the codec behavior implemented by this project originate in that work.

## Original author's declaration

The original Japanese readme.txt identifies the following separate copyright holders:

```text
Ogg Vorbis Audio CODEC
Copyright (C)2001 H.Mutsuki

Xiphophorus libVorbis I 20011231
Copyright (C)2001 Xiphophorus
```

It expressly says that the vorbis.acm implementation belongs to its author, while the libVorbis implementation belongs to Xiphophorus. It also says that source code included in a release remains copyrighted by its respective authors.

**Accordingly, the original Ogg Vorbis ACM codec implementation is credited to H. Mutsuki, Copyright (C) 2001.** This attribution is carried into each OVCM-M distribution. The separate libVorbis component retains its own upstream copyright and license notices.

## Original distribution conditions, as stated in readme.txt

The original README describes vorbis.acm as freeware and permits use, distribution, and reproduction freely **provided that the contents are not modified**. It asks recipients, where possible, to report redistribution afterward. It separately states that because vorbis.acm includes libVorbis, libVorbis's distribution conditions must also be followed, referring readers to the accompanying COPYING.txt.

The original README does **not** name an OSI-approved license or state that the original ACM implementation is BSD, MIT, or LGPL. The LGPL reference in the README concerns libVorbis's distribution conditions/source-distribution history; it must not be mistaken for an express LGPL grant for H. Mutsuki's own ACM implementation.

The original README also provides the software without warranty and disclaims responsibility for direct or indirect damage. Consult the original Japanese readme.txt in this repository for the controlling original wording; the English readme-eng.txt labels itself a mechanical translation that may not faithfully reflect the Japanese original.

## Release implication

This attribution record is not a license grant and does not itself authorize distribution of modified derivatives of the original ACM implementation. The original author's stated condition that distributed/reproduced contents remain unmodified creates an unresolved question for this modernization, which necessarily changes the original implementation. The package validator verifies that the notice is present; it does not establish permission or legal compliance. Before distributing modified ACM-derived binaries, obtain appropriate legal review or explicit permission from the relevant rights holder. Do not treat the libVorbis license as permission to modify or redistribute the separate ACM implementation.

## Scope of this modernization

This repository modernizes the original codec and its six legacy WAVE modes through Media Foundation Transform/CLI, DirectShow, and FFmpeg integrations. This notice preserves the original codec's provenance and H. Mutsuki's copyright attribution; it does not claim that H. Mutsuki authored every modernization file, Windows integration, FFmpeg adapter, or later modification.

The repository's LICENSE and each dependency's accompanying license file apply only to the code/components identified by those notices. They must not be read as replacing or silently broadening the original vorbis.acm author's stated distribution conditions. In particular, the original README's unmodified-contents condition and the separate libVorbis license obligations are retained here as distinct statements.

## Source references

- Original Japanese declaration: readme.txt, sections 「著作権」 and 「配布条件」.
- Mechanical English translation: readme-eng.txt, sections “Copyright” and “Distribution condition”.
- libVorbis license text: src/libvorbis/COPYING.
- libogg license text: src/libogg/COPYING.
