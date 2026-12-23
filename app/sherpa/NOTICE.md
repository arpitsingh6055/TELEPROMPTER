# Speech recognition inside the program

- **Library:** [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) 2.0.4, Apache License 2.0, with [ONNX Runtime](https://github.com/microsoft/onnxruntime), MIT License. `c-api.h` is its header, unchanged.
- **Model:** [Kroko ASR](https://huggingface.co/Banafo/Kroko-ASR), English streaming community model of August 2025, by Banafo, [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/), unchanged, in the form published by the sherpa-onnx project.

`package/ear.ps1` fetches both when the program is built and checks them against fixed hashes. They run on the PC of the user. No sound and no text leaves it.
