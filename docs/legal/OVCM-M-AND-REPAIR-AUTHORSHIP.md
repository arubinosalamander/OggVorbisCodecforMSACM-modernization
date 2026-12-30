# OVCM-M and OVCM-Repair: development credit and rights boundaries

Tags: SEC, MNG | Owner: `docs/legal/OVCM-M-AND-REPAIR-AUTHORSHIP.md` | Updated: 2026-12-30

## Purpose and status

This record separates project-level development credit from legal authorship, copyright ownership, and permission to distribute derivative works. It is an attribution and provenance record, **not a legal opinion, copyright assignment, license grant, or proof that every source file has the same origin**.

The project uses the following development-credit convention:

- **AI-assisted implementation:** ChatGPT (OpenAI).
- **Project developer and maintainer:** NARO.

This wording acknowledges the AI-assisted development workflow and the project developer's role. It does not describe ChatGPT as a legal person, human author, copyright owner, joint copyright holder, or license grantor. It does not by itself establish that NARO owns every copyright in the repository. Copyright ownership must be determined from the actual source provenance, applicable law, and any relevant agreements.

## Work and provenance boundaries

### Original OVCM / vorbis.acm

The original Ogg Vorbis ACM codec implementation is credited to **H. Mutsuki, Copyright (C) 2001**, as recorded in the original Japanese `legacy/readme.txt` and summarized in [ORIGINAL-VORBIS-ACM-ATTRIBUTION.md](ORIGINAL-VORBIS-ACM-ATTRIBUTION.md).

The original declaration describes freeware distribution and reproduction on the condition that the contents are not modified. It does not grant a named OSI license for the original ACM implementation. This condition is separate from the Xiphophorus/libVorbis license. The original notice must not be replaced with the OVCM-M development credit.

### OVCM-M modernization

OVCM-M is a modernization and compatibility implementation based on the legacy OVCM format and RC3-era codec behavior. Development work has been performed with ChatGPT as an AI implementation assistant under the project direction and maintenance of NARO.

The OVCM-M codebase is mixed-provenance, not one indivisible authorship unit:

- New adapter, integration, tooling, test, and modernization code may have been generated or materially drafted with ChatGPT and directed, selected, reviewed, integrated, or modified by NARO.
- Code retained or adapted from the original ACM source remains subject to its original provenance and any applicable permission requirements.
- Bundled libogg/libvorbis source and other third-party components retain their own copyright and license terms.
- Profile tables, header bundles, fixtures, and other data copied or mechanically extracted from historical sources retain their source provenance; a new file location or generated representation does not make the underlying material newly authored.
- Format facts, compatibility observations, and independently implemented behavior must not automatically be described as copied source code. Whether a particular implementation is a derivative work is a file- and fact-specific legal question.

Accordingly, the project-level development credit for OVCM-M is **ChatGPT (AI-assisted implementation) / NARO (project developer and maintainer)**. This credit is not a declaration that all OVCM-M code is exclusively owned by NARO, nor that all original-code permissions have been obtained.

### OVCM-Repair

OVCM-Repair is a separately developed, currently unshipped repair utility. Its own parser, container-recovery, validation, command-line, and test implementation has been developed with ChatGPT as an AI implementation assistant under NARO's project direction and maintenance.

Its development credit is **ChatGPT (AI-assisted implementation) / NARO (project developer and maintainer)**.

Repair's independent implementation does not automatically make every input datum or embedded table independent. Any original-source-derived profile table, header material, fixture, copied code, or other reused expression must retain its own provenance and applicable terms. Merely reading, parsing, or repairing an OVCM file does not by itself establish that Repair contains copied OVCM source code; the specific material used must be assessed.

Repair remains outside the distributable product packages unless separately qualified and approved. This attribution record does not authorize its publication or distribution.

## Rights and licensing policy

1. Keep H. Mutsuki's original OVCM attribution and original distribution declaration separate from OVCM-M's development credit.
2. Keep Xiphophorus, libogg, libvorbis, FFmpeg, Microsoft BaseClasses, and all other third-party notices with the components and packages to which they apply.
3. Do not treat the root `LICENSE` as a blanket license for every repository file. The root text is the Xiphophorus notice; see [LICENSE-SCOPE.md](LICENSE-SCOPE.md).
4. Do not add a new copyright line naming ChatGPT or OpenAI as copyright owner. ChatGPT is recorded as the AI implementation assistant, not as the legal rights holder.
5. Do not state that NARO owns all OVCM-M or Repair material until source lineage and any applicable agreements have been reviewed. NARO's project-developer credit is approved; the precise legal ownership of AI-assisted output and any derivative portions remains subject to applicable law and review.
6. Do not broaden, replace, or reinterpret the original OVCM distribution conditions through this document.
7. Before distributing modified material derived from the original ACM implementation, obtain explicit permission from the relevant rights holder or a documented legal determination that the distribution is authorized. The existing original attribution notice alone is not permission to distribute modified derivatives.
8. Maintain a source-level provenance review for files that are copied, adapted, generated from original tables, or imported from third parties. Resolve uncertain cases before changing package license claims.

## Technical change classification versus legal modification

Engineering records must describe **what a change does** separately from **what legal effect it may have**. The technical label is useful for reproducibility and review; it is not a legal safe harbor and does not decide whether a change is a modification or derivative work.

Use the following technical categories when recording work against the original OVCM behavior:

1. **Specification-restoring bug fix:** corrects an implementation defect so the behavior matches the documented or historically observed intended behavior.
2. **Compatibility correction:** changes handling so an implementation accepts or emits the original format/layout expected by compatible software.
3. **Port or environment adaptation:** changes platform, API, build, or runtime integration while aiming to preserve codec and file behavior.
4. **Feature addition:** adds a capability not established as part of the original behavior.
5. **Behavior/specification change:** intentionally changes observable output, accepted input, timing, state, or other externally visible behavior.

A clear bug fix may still be legally treated as a modification when it changes or adapts protected source expression. Conversely, independently implementing a format rule or correcting behavior from facts and specifications does not automatically mean original source code was copied. The legal assessment depends on the actual files, expression used, source lineage, applicable terms, and governing law—not on the engineering label alone.

For each material change involving original OVCM-derived material, record:

- affected files and the baseline behavior/defect;
- the original specification, source, binary, or oracle evidence for the intended behavior;
- whether original code, tables, header bytes, fixtures, or other expression was copied, adapted, mechanically extracted, or independently implemented;
- the technical category above and the product disposition (adopted / not applicable / deferred / rejected);
- the applicable notice, permission status, and whether distribution is blocked pending review.

When seeking clarification or permission from H. Mutsuki, describe the concrete intended scope rather than asking only whether "modification" is allowed. Distinguish specification-restoring bug fixes, compatibility corrections, platform ports, feature additions, and redistribution of modified source/binaries. Do not assume that permission for one category covers the others unless the rights holder expressly confirms that scope.

## Suggested development-credit wording

The following wording may be used in project documentation or a non-legal credits section:

> OVCM-M modernization and OVCM-Repair development: AI-assisted implementation with ChatGPT; project developer and maintainer: NARO.

For package notices, keep the above as a **development credit** and place actual copyright and license notices in separate entries. Do not format this credit as a copyright ownership statement.

## Open legal questions

- The original ACM author's unmodified-content distribution condition and the permission basis for distributing modified ACM-derived implementation remain unresolved in the existing attribution record.
- The exact file-by-file boundary between original ACM-derived code, new OVCM-M implementation, generated profile data, and third-party code has not been fully audited in this document.
- The legal status and ownership of AI-assisted source output, including the degree of human creative contribution by NARO, require jurisdiction-specific assessment if a definitive ownership statement or exclusive license is needed.
- Any future Repair distribution requires its own source/data provenance and package-license review.

Until these questions are resolved, retain the development credit above but do not present it as a conclusive legal allocation of copyright.
