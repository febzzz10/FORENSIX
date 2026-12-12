<!-- ppt-master-schema: spec-lock/v1 -->
# Execution Lock

## canvas
- viewBox: 0 0 1280 720
- format: PPT 16:9

## communication
- primary_language: en-US
- audience: Computer science faculty, viva examiners, and technical peers evaluating a 16-bit systems engineering and digital forensics project.
- objective: Explain FORENSIX v1.0's hybrid Turbo C++ 3.00 and .8086 MASM 6.11 architecture, file carving mechanics, 16-bit optimizations, and 6-member ownership so evaluators trust its verified 20/20 tests and 2.08x-9.74x speedups.
- core_message: FORENSIX v1.0 demonstrates that authentic, read-only digital forensics and file carving can run cleanly in a 37.7 KB 16-bit DOS executable by uniting Turbo C++ 3.00 modules with pure .8086 MASM 6.11 kernels.
- consumption_mode: balanced

## mode
- mode: custom
- mode_references: instructional
- mode_behavior: Decompose FORENSIX v1.0 step-by-step across the confirmed 11-slide defense arc — from motivation and modular architecture through build pipeline, byte-level carving mechanics, 16-bit optimization proof, live CLI workflow, engineering challenges, future scope, and 6-member ownership — keeping every slide scannable with max 4-5 concise bullets and verified quantitative evidence.

## visual_style
- visual_style: custom
- visual_style_references: dark-tech
- visual_style_behavior: Deep charcoal-navy canvas (#0B111B) with elevated dark-slate panels (#131C2B), sharp geometric framing, thin 1px divider borders (#1E2D42), corner terminal bracket accents, localized luminous cyan (#00D4FF) and amber (#F59E0B) highlights for active data paths and hero metrics, and monospace (Consolas) tags for offsets, registers, and CLI tokens.

## colors
- background: #0B111B
- secondary_bg: #131C2B
- primary: #00D4FF
- accent: #F59E0B
- secondary_accent: #14B8A6
- body_text: #E6EDF3
- secondary_text: #94A3B8
- divider: #1E2D42
- image_rendering: custom
- image_rendering_references: digital-dashboard, blueprint
- image_rendering_behavior: Sleek dark cybersecurity technical illustration combining digital-dashboard UI precision with crisp blueprint schematic linework on a deep charcoal-navy #0B111B field, with glowing cyan #00D4FF primary lines, warm amber #F59E0B active-path highlights, subtle dark-slate #131C2B module blocks, faint blueprint gridlines, and minimal short high-contrast labels.

## typography
- font_family: Segoe UI, sans-serif
- title_family: Segoe UI, sans-serif
- body_family: Segoe UI, sans-serif
- code_family: Consolas, monospace
- hero: 56
- title: 40
- subtitle: 26
- lead: 24
- body: 22
- annotation: 16
- footnote: 14

## icons
- library: tabler-outline
- stroke_width: 2
- inventory: tabler-outline/shield-lock, tabler-outline/cpu, tabler-outline/terminal-2, tabler-outline/file-search, tabler-outline/binary, tabler-outline/database, tabler-outline/alert-triangle, tabler-outline/rocket, tabler-outline/users, tabler-outline/check, tabler-outline/code, tabler-outline/bolt, tabler-outline/lock, tabler-outline/layers-linked

## images
- p01: images/p01_cover.jpg | source=ai | crop=adaptive
- p04: images/p04_architecture.jpg | source=ai | crop=no-crop
- p05: images/p05_build_pipeline.jpg | source=ai | crop=no-crop
- p06: images/p06_carving_flow.jpg | source=ai | crop=no-crop

## page_visualizations
- P07: chart/horizontal_bar_chart

## page_rhythm
- P01: anchor
- P02: dense
- P03: dense
- P04: breathing
- P05: breathing
- P06: breathing
- P07: dense
- P08: dense
- P09: dense
- P10: breathing
- P11: anchor

## pptx_structure
- mode: flat

## forbidden
- `mask`, `<style>`, `class`, external CSS, `<foreignObject>`, `textPath`, `@font-face`, `<animate*>`, `<set>`, `<script>` / event attributes, `<iframe>`
- HTML named entities in text; write typography as raw Unicode and escape XML reserved characters
- max 4–5 per slide, no walls of text (user)
