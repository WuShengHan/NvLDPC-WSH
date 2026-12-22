# NvLDPC-WSH — Design Guidelines and FAQ

Technical reference for integrating and verifying the NvLDPC-WSH LDPC ECC IP.
Business terms, licensing scope and consulting options are in [README.md](README.md).

**Contents**
1. [Code parameters](#1-code-parameters)
2. [Data layout, CRC/meta and padding](#2-data-layout-crcmeta-and-padding)
3. [Top-level interface](#3-top-level-interface)
4. [Configuration and timing constraints](#4-configuration-and-timing-constraints)
5. [Encoder flow](#5-encoder-flow)
6. [Decoder flow and LLR mapping](#6-decoder-flow-and-llr-mapping)
7. [Reproducing the simulation](#7-reproducing-the-simulation)
8. [Verification methodology](#8-verification-methodology)
9. [Design trade-offs](#9-design-trade-offs)
10. [Known limitations](#10-known-limitations)
11. [Q&A](#11-qa)

---

## 1. Code parameters

All published modes use a 2 KiB user payload with up to 16 B of CRC + metadata
protected inside the codeword.

| Mode | Payload | CRC+meta | Parity | Codeword N (bits) | Info K (bits) | Rate | Target | In this repo |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | 2 KiB | ≤16 B | 272 B | 18688 | 16512 | 0.884 | QLC | Yes |
| 1 | 2 KiB | ≤16 B | 208 B | 18176 | 16512 | 0.909 | TLC | Yes |
| 2 | 2 KiB | ≤16 B | 304 B | 18944 | 16512 | 0.872 | — | On request |
| 3 | 2 KiB | ≤16 B | 240 B | 18432 | 16512 | 0.896 | — | On request |
| N | 4 KiB | … | … | … | … | … | — | On request |
| X | 1 KiB | … | … | … | … | … | — | On request |

Adjust these figures if your page geometry or metadata budget differs.

## 2. Data layout, CRC/meta and padding

- CRC and metadata occupy at most 16 B and are **protected by the ECC** — they
  are part of the information bits, not appended after parity.
- If your metadata exceeds 16 B, contact WuShengHan@outlook.com; the layout can
  be re-targeted.
- If the payload does not fill the information field, **pad with zero bits**.
  Strip the padding after decoding, before handing data to the host path.
- **Always add an independent CRC check after the decoder.** An LDPC decoder can
  converge to a wrong codeword (mis-correction). The ECC reports convergence,
  not correctness. See [Q5](#q5-what-is-burst-error-simulation-and-why-does-it-matter).

## 3. Top-level interface

Single clock domain. Signal names below are those used by the C++ co-simulation
harness; **confirm widths and directions against the module header of
`ldpc_wsh.v`** for your release.

### Control

| Signal | Dir | Role |
| --- | --- | --- |
| `clk` | in | Clock |
| `rst_n` | in | Active-low reset |
| `clear` | in | Pulse to start a codeword; configuration must be stable at this point |
| `out_done` | out | Codeword complete |
| `out_ecc` | out | Error count reported by the decoder |
| `num_var` | out | Codeword length for the selected mode |

### Configuration (static during a codeword)

| Signal | Role |
| --- | --- |
| `which_code` | Mode select (0 / 1 in this release) |
| `enc0_h1s2` | Operation: 0 = encode, 1 = hard-input decode, 2 = soft-input decode |
| `max_iter` | Iteration cap (36 in the published demo) |
| `llr_sb` | 32-bit LLR lookup table, 8 entries × 4 bits — see [§6](#6-decoder-flow-and-llr-mapping) |
| `magic_dec` | 64-bit tuning constant |

### Encoder data plane

| Signal | Dir | Role |
| --- | --- | --- |
| `enc_vdin` | in | Input valid |
| `enc_din` | in | 64-bit input data |
| `enc_vdout` | out | Output valid |
| `enc_dout` | out | 64-bit output data |
| `is_parity` | out | Current output word is parity |

### Decoder data plane

| Signal | Dir | Role |
| --- | --- | --- |
| `hb_addr` | out | Hard-bit read address |
| `hb_in` | in | 64-bit hard-bit plane |
| `sb_addr` | out | Soft-bit read address |
| `sb_in` | in | Soft-bit plane |
| `info_cs` / `info_ar` / `info_aw` / `info_we` | out | Information-buffer chip select / read addr / write addr / write enable |
| `info_q` / `info_d` | in / out | Information-buffer read data / write data |
| `sign4d_cs` / `sign4d_ar` / `sign4d_aw` / `sign4d_we` | out | Sign-buffer control |
| `sign4d_q` / `sign4d_d` | in / out | Sign-buffer read data / write data |

The information and sign buffers are external memories driven by the IP's
address/control ports. Two-port sram could be converted to one-port sram with double width. Please check module `rw2p1p` in head side of ldpc_wsh.v. Size them from `num_var` for the selected mode.

## 4. Configuration and timing constraints

**All paths are true paths except the static configuration signals.**

`max_iter`, `llr_sb`, `magic_dec`, `enc0_h1s2`, `which_code` must remain unchanged
from the moment `clear` is asserted until the codeword completes. Declare them
as false paths (or multicycle/static) in your SDC:

```tcl
# Static configuration: stable across a codeword, not timing-critical
set_false_path -from [get_ports {max_iter[*] llr_sb[*] magic_dec[*] enc0_h1s2[*] which_code[*]}]
```

Drive them from a configuration register block that is only updated while the
engine is idle. Changing them mid-codeword produces undefined behavior.

## 5. Encoder flow

1. After reset, set `enc0_h1s2 = 0`, `which_code = <mode>`, pulse `clear`.
2. Stream information words on `enc_din` with `enc_vdin = 1`, 64 bits per cycle.
3. Continue clocking with `enc_din = 0` after the information words are consumed.
4. When `is_parity = 1` and `enc_vdout = 1`, `enc_dout` carries a parity word.

Decoder pins are inert while `enc0_h1s2 = 0`; encoder pins are inert while
`enc0_h1s2 != 0`. You do not need to gate them externally.

## 6. Decoder flow and LLR mapping

1. Set `enc0_h1s2 = 2` (soft input) or `1` (hard input), program `llr_sb`,
   `max_iter`, `magic_dec`, `which_code`.
2. Pulse `clear`.
3. Supply the hard-bit plane on `hb_in` and the soft-bit plane on `sb_in`,
   following `hb_addr` / `sb_addr`.
4. Serve the information and sign buffer ports.
5. Wait for `out_done`; read `out_ecc` for the reported error count.

### LLR lookup

Each symbol forms a 3-bit index from one hard bit and two soft-plane bits:

```
index[2] = hb_in[ii]        // hard decision
index[1] = sb_in[ii + 64]   // soft plane, high
index[0] = sb_in[ii]        // soft plane, low
LLR      = llr_sb[index*4 +: 4]   // 4-bit signed, two's complement
```

Legal magnitudes are 1, 2, 3 (`0x1/0x2/0x3` and `0xF/0xE/0xD` for negatives).
The sign must follow the hard bit.

**Worked example — the published default `llr_sb = 0xEFEF2121`:**

| index | hb | sb_hi | sb_lo | nibble | LLR |
| --- | --- | --- | --- | --- | --- |
| 0 | 0 | 0 | 0 | 0x1 | +1 |
| 1 | 0 | 0 | 1 | 0x2 | +2 |
| 2 | 0 | 1 | 0 | 0x1 | +1 |
| 3 | 0 | 1 | 1 | 0x2 | +2 |
| 4 | 1 | 0 | 0 | 0xF | −1 |
| 5 | 1 | 0 | 1 | 0xE | −2 |
| 6 | 1 | 1 | 0 | 0xF | −1 |
| 7 | 1 | 1 | 1 | 0xE | −2 |

In this particular default the magnitude depends only on `sb_lo`; the third
magnitude level (±3) is available but unused. Program different nibbles to
exploit it, or move to the 3-bit soft configuration for finer resolution.

Because the decoder works on this small LLR alphabet, the integration effort
reduces to **characterizing your channel**: derive the soft-bit thresholds from
your read-retry / RBER profile (`ratio_strong_error`, `ratio_strong_correct` in
the harness). That characterization is the real work, and it is channel-specific.

## 7. Reproducing the simulation

### Browser (no installation)

** https://colab.research.google.com/github/WuShengHan/NvLDPC-WSH/blob/main/NvLDPC-WSH.ipynb **

The notebook builds the environment, runs the AVX2 reference model, optionally
co-simulates the Verilated RTL, and plots the results.

### Local build

Requirements: x86-64 Linux with AVX2, `g++` (C++11 or later), `pthread`,
Verilator for RTL co-simulation.

```bash
# Reference model only (fast path, algorithm quality)
g++ -DNO_VERILATOR main_wsh.cpp -L. -lwsh -Wl,-rpath=. -o Vldpc_wsh -lpthread

# RTL co-simulation (bit-true and cycle-accurate against the model)
verilator --cc --trace --exe --top-module ldpc_wsh \
  ldpc_wsh.v main_wsh.cpp --Mdir cobj_dir \
  -CFLAGS "-std=gnu++11 -L. -lwsh -Wl,-rpath=. -lpthread" \
  -LDFLAGS "-L. -lwsh -Wl,-rpath=. -lpthread" \
  --Wno-lint --Wno-UNOPTFLAT --Wno-MODDUP --Wno-BLKANDNBLK
cp libwsh.so ./cobj_dir && make -C cobj_dir -f Vldpc_wsh.mk
cp ./cobj_dir/Vldpc_wsh .
./Vldpc_wsh <mode>
```

Notes:
- Verilator elaboration of this design takes several minutes. Use the
  `-DNO_VERILATOR` path for algorithm sweeps.
- Newer Verilator majors may reject constructs accepted by v4.228; pin the
  version if you hit elaboration errors, and please report the version and log.
- `libwsh.so` expects the harness to define `magic_dec` and `max_iter`. It is a
  reference model, not a standalone library.

### Determinism

The stimulus generator is seeded (`idum` in the harness). To reproduce a
specific data point, record: mode, seed, `sn_start` / `sn_step` / `snr_runs`,
`max_iter`, `llr_sb`, `magic_dec`, and whether `HARD_INPUT` was defined.
With those values fixed, runs are reproducible.

### Outputs

- `report<N>_<K>_QC64_DEG4.txt` — per-SNR statistics: error bits, block errors,
  total blocks, BLER, correctable/uncorrectable error histograms
- `ldpc_wsh.vcd` — waveform, when `DUMP_VCD` is enabled

## 8. Verification methodology

Claims in this project are tied to a stated test volume. Please hold any
comparison to the same standard.

**Test volume and confidence.** At 2 KiB per codeword, 1 TB of decoded data is
5.37 × 10⁸ codewords. With zero observed failures, the rule-of-three 95 %
upper bound on FER is 3/N ≈ 5.6 × 10⁻⁹. State your volume alongside any
number you publish or compare.

**Channel model.** Specify BPSK/AWGN vs. hard-input, the LLR thresholds, and
whether the noise model matches the target NAND read behavior. Comparing a
soft-input decoder against a hard-input competitor at the same SNR is not
apples-to-apples.

**Burst stress.** See [Q5](#q5-what-is-burst-error-simulation-and-why-does-it-matter).

**Reproducibility.** Every published figure should be regenerable from a
recorded seed and configuration. If you cannot reproduce one, that is a bug
report, not an inconvenience — please file it.

## 9. Design trade-offs

The IP is evaluated on five axes: correction capability, throughput/latency,
area, flexibility (parity budget) and power. The published configuration
optimizes cost at 2 KiB with two parity options. Moving along any axis is a
configuration or re-targeting exercise:

| Goal | Lever | Availability |
| --- | --- | --- |
| Stronger correction | Optimized 64-bit `magic_dec` | on request for optimal |
| Stronger correction | 4 KiB codeword | On request |
| Stronger correction | 3-bit soft resolution | On request |
| Stronger correction | Larger parity (modes 2 / 3) | On request |
| Stronger correction | Parity-matrix relaxation | On request |
| Higher throughput / lower latency | `pre_done` early handshake (reduces I/O cycles) | Not in the published RTL; on request |
| Higher throughput / lower latency | Fewer iterations via stronger correction | Configuration |
| Higher throughput / lower latency | 128 / 256 / 512-bit data plane | On request |
| Lower power | Shorter codeword (1 KiB) | On request |
| Lower power | Narrower data plane (32-bit), lower clock | On request |
| More parity budget | Larger parity, if spare size allows | On request; each size verified over ≥1 TB |

### 9.1 Published implementation baseline (OpenROAD / ASAP7)

| Metric | Result |
| --- | --- |
| Cell area (logic only) | 30,137.9 um^2 (0.0301 mm^2), 34.65% sequential |
| Gate count | ~344.5k NAND2-equivalent |
| Flip-flops | 27,550 (async set/reset), 0 latches |
| Synthesis Fmax | ~721 MHz (1,387 ps, with static-config constraints) |
| Post-GR Fmax (estimated) | 700 / 699 / 692 MHz at 70 / 80 / 85% utilization |
| Routability limit | 85% utilization, zero GR congestion overflow |

Flow, tool versions and layout views: `Impl/`. Post-GR STA is an estimate,
not signoff; the external information/sign buffers (§3) are NOT included
in the area figures.


## 10. Known limitations

- Modes 2 and 3, 1 KiB and 4 KiB families are **not** in this release.
- `pre_done` is **not** in the published RTL; completion is signalled by `out_done`.
- The published `magic_dec` is a general-purpose default, not tuned to optimal.
- The RTL is flattened; readability and manual modification are limited.
- External CRC is mandatory.
- `libwsh.so` is x86-64 Linux with AVX2; it is not a portable library and
  requires the harness to supply `magic_dec` and `max_iter`.

## 11. Q&A

### Q1. What do I need to do in my own product if I use this IP?
Comply with Apache-2.0 §4: keep the license and notices, mark modified files,
and carry the `NOTICE` contents in a `NOTICE` file, the accompanying source or
documentation, or a display. Beyond that legal minimum, I **ask** that you keep
this line in your product documentation:

> ECC IP is from https://github.com/WuShengHan/NvLDPC-WSH

An attribution waiver is available under a commercial agreement if that is a
problem for your product.

### Q2. What must I check before starting product development?
- Verify the encode/decode flow end to end: assert `clear`, watch `out_done`.
- Add your own CRC check to confirm decoded data independently.
- Pad zero bits to fit the NAND page; strip them before delivering data.
- Apply the false-path constraints in [§4](#4-configuration-and-timing-constraints)
  and keep configuration stable while a codeword is in flight.
- Remember encoder pins are inert when `enc0_h1s2 != 0`, and vice versa.
- Size the external information/sign buffers from `num_var`.

### Q3. How do I run a soft-input simulation?
Set `enc0_h1s2 = 2`, drive `hb_in` and `sb_in`, and program `llr_sb`.
The index formation and a fully decoded example are in
[§6](#6-decoder-flow-and-llr-mapping). The remaining work is characterizing your
soft-bit thresholds against your read-retry profile.

### Q4. Can I get a pure Verilog / SystemVerilog / UVM testbench?
The published harness is Verilator + C++. Porting the stimulus and checking
logic to SV/UVM is straightforward, and a UVM environment can be delivered
under a consulting engagement. Whatever the language, keep the verification
criteria: long-run volume ([§8](#8-verification-methodology)), recorded seeds,
and a reproducible stimulus path so any suspicious result can be re-examined.

### Q5. What is burst-error simulation and why does it matter?
Burst stress flips bits continuously and circularly within a codeword to probe
worst-case behavior. It records the burst start position and pushes burst length
until failure, while logging decoding latency. Two things to watch:
- **Mis-correction (false positive)** becomes more likely under burst stress.
  The decoder can converge to a wrong codeword — this is why an external CRC is
  mandatory in a product.
- **Latency distribution** under burst informs your read-retry and timeout
  strategy. See `results/burst_m0..m3.png`.

### Q6. Which license covers which file?
RTL: Apache-2.0 WITH SHL-2.1. Reference model, harness and notebook: Apache-2.0.
Figures and prose: CC-BY-4.0. Code examples inside documentation follow the
corresponding source license. See the [README](README.md#license).

### Q7. Can I use this in a commercial product without paying?
Yes. The published RTL and model are free for commercial use, modification and
closed-source integration, subject to the notice conditions. Paid work buys
engineering effort (custom specs, tuning, porting, closure) and contractual
terms (warranty, indemnity, attribution waiver) — not permission to use what is
already published.

### Q8. The build fails or the model will not link. What now?
Check that the harness defines `magic_dec` and `max_iter`, that `libwsh.so` is
on the runtime library path, and that your Verilator version matches the note
in [§7](#7-reproducing-the-simulation). If it still fails, file an issue with
the full log and tool versions.
