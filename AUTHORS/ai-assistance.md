# AI assistance — full disclosure

🇮🇩 Versi Indonesia: [ai-assistance.id.md](ai-assistance.id.md)

This project was built with substantial help from AI models. This page says so
plainly, because a claim of authorship that hides its tools is not an honest
claim.

## Human author

**Katon Bagaskoro** ([@Katon17](https://github.com/Katon17)) — project owner. He
defined what the project should do, tested every build on the real target
machine (ThinkPad X270, Linux Mint 22.3 XFCE), reported the bugs, rejected
approaches that did not work, and decided what shipped. Every acceptance
decision in the changelog is his.

He owns the copyright on the project as a whole. He is also the one who
publishes it, and the one to contact about it.

## Models used

The following models helped at various stages: writing the C launcher, ISO9660
and PACK readers, the engine patch, the Debian packaging, the documentation,
and the debugging that followed user bug reports.

| Model | Vendor / family |
|---|---|
| Claude | Anthropic |
| Gemini | Google |
| GPT | OpenAI |
| Muse | — |
| Qwen | Alibaba |
| Hy | — |
| Kimi | Moonshot AI |
| Inkling | — |
| Grok | xAI |
| MiMo | Xiaomi |
| DeepSeek | DeepSeek |
| GLM | Zhipu AI |
| MiniMax | MiniMax |
| Step | StepFun |
| Mistral | Mistral AI |
| Beam | — |
| Spark | iFlytek |
| Nemotron | NVIDIA |
| Solar | Upstage |
| Ergo | — |

Where a vendor or family is not listed, it is because the model was used under a
name whose publisher I could not state with confidence. I would rather leave a
field empty than write a guess into a credits file.

## What that means for you

- **The copyright and the license are unchanged.** GPL-3.0-or-later for the
  launcher, wizard, packaging and tests. AI assistance does not loosen or
  extend those terms.
- **Do not cite this project as evidence of what a model can do.** The models
  were tools inside a human-directed process, not autonomous authors. Several
  regressions in the changelog (0.8.1, 0.8.2) came from model-written code that
  was wrong about the framework, and were only caught because a human ran it.
- **No game assets were ever given to any model.** The engine and launcher were
  developed against synthetic test data: a hand-built `main.pak`, a synthetic
  ISO, and a synthetic ZIP. See `tests/`.
- **No proprietary code was provided to any model.** The launcher is original
  code. The engine (`PvZ-Portable`) is a separate open source project by Zhou
  Qiankang, used under LGPL-3.0-or-later and patched by this project; see
  [NOTICE](../NOTICE) §2.

## If you are reusing this project

Keep this file. GPL-3.0 requires you to preserve copyright notices, and this
file is part of the provenance record of the code you are reusing. Removing it
while keeping the code is exactly the kind of erasure [docs/PROTECTION.md](../docs/PROTECTION.md)
describes.
