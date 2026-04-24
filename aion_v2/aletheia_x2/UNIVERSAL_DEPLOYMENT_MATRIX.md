# UNIVERSAL DEPLOYMENT MATRIX

The **Aletheia-X²** codebase uses strict `constexpr` metaprogramming and preprocessor directives to morph into the native machine code of the target architecture.

| Feature Component | **Tesla Dojo (x86_64)** | **Raspberry Pi 5 (ARM64)** | **Humanoid (RISC-V)** |
| :--- | :--- | :--- | :--- |
| **Compiler Flag** | `-march=native -mavx512f` | `-march=armv8-a+simd` | `-march=rv64gcv` |
| **Macro Defined** | `__AVX512F__` | `__ARM_NEON` | `__riscv_vector` |
| **Vector Distance** | `_mm512_sub_ps` / `_mm512_fmadd_ps` | `vsubq_f32` / `vmlaq_f32` | `vle32.v` / `vfmacc.vv` |
| **Fabric / DMA** | `cudaMemcpyAsync` (NVLink) | `dma_buf_map` (Shared Mem) | Custom NoC / DMA |
| **Allocator Align** | 64 Bytes (Cache Line) | 64 Bytes | 16 Bytes (Tight) |
| **Ziggurat L3** | Background Thread (Dreamer) | Low Priority Nice | Idle Cycles Only |
| **Security Proof** | GPU Acceleration (CUDA) | Neon Acceleration | NPU Offload |

## Compilation Strategy

### x86_64 (High Performance)
```bash
g++ -std=c++20 -O3 -mavx512f -DPLATFORM_TESLA_DOJO ...
```

### ARM64 (Edge / Pi)
```bash
g++ -std=c++20 -O3 -march=armv8-a+simd -DPLATFORM_RASPBERRY_PI ...
```

### RISC-V (Embedded / Humanoid)
```bash
riscv64-unknown-elf-g++ -std=c++20 -O2 -march=rv64gcv ...
```
