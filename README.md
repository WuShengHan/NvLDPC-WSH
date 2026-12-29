# NvLDPC-WSH

**LDPC ECC IP for NAND flash controllers — PCIE/SATA SSD, UFS, eMMC, uSD.**

Synthesizable Verilog, encoder + decoder in one block, 64-bit data interface,
2 KiB codeword family with two published parity configurations for TLC and QLC.
Free for academic, evaluation and commercial product use under a permissive
hardware license. No royalty, no NDA required to evaluate.

- **Technical documentation, interfaces, integration and simulation:** [FAQ.md](FAQ.md)
- **Questions, unclear verification content:** · [Discussions](../../discussions) · WuShengHan@outlook.com
- **Custom specifications and consulting:** WuShengHan@outlook.com

---

## Why evaluate this IP

| Concern | What this project provides |
| --- | --- |
| **Procurement risk** | Apache-2.0 WITH SHL-2.1. Commercial use, modification and closed-source integration are permitted. Explicit patent grant from the licensor. No royalty, no per-unit fee, no field-of-use restriction. |
| **Spare-area economics** | Published parity budgets per 2 KiB codeword, directly convertible to NAND page overhead. See the [code parameter table](FAQ.md#1-code-parameters). |
| **Integration effort** | Single-file RTL, one clock, 64-bit data plane, encoder and decoder share the same block. Configuration is static per codeword — see [SDC guidance](FAQ.md#4-configuration-and-timing-constraints). |
| **Software schedule** | Bit-true AVX2 C reference model (`libwsh.so`). Firmware and algorithm teams can start before RTL integration, and compare against RTL cycle-by-cycle. |
| **Evidence, not adjectives** | Long-run FER/BLER characterization, burst-error stress and throughput figures under [`results/`](results/). Implementation figures under [`Impl/`]. Methodology and test volumes are stated in the FAQ. |
| **Exit path** | If the published configuration does not fit your budget, the same architecture can be re-targeted — see [Commercial services](#commercial-services). |

## Results at a glance

![Throughput vs. random bit errors](results/throughput.png)
*Decoding throughput vs. injected random errors, modes 0/1. Normalized to a
600 MHz clock; scales linearly with your achieved Fmax.*
_The 600 MHz normalization is conservative: the published OpenROAD/ASAP7
reference run closes at ~700 MHz post-global-route (see `Impl/`)._

![Burst-error latency map](results/burst_m2.png)
*Burst stress, mode 2: latency vs. burst start position and length.
Full set: `results/burst_m0..m3.png`.*

![Burst-error latency map](Impl/gds_u85r_full.png)
*ASAP7 7 nm reference implementation: ~344.5k NAND2-equivalent gates, 0.0301 mm², ~700 MHz post-GR at 80% utilization.

## Maturity — what is verified

Being explicit here saves both sides time.

| Item | Status |
| --- | --- |
| RTL functional behavior vs. C reference model | Verified by co-simulation (cycle and result comparison) |
| Long-run FER / BLER Random Sim | Published for modes 0 and 1 — see [`results/`](results/) |
| Burst-error stress | Published — `results/burst_m0..m3.png` |
| Synthesis + place & route | Completed on OpenROAD / ASAP7 (7 nm) — published in [`Impl/`](Impl/) |


## Repository contents

| Path | Description |
| --- | --- |
| `ldpc_wsh.v` | Synthesizable RTL (ASIC/FPGA), encoder + decoder, single file (~23 MB, flattened) |
| `libwsh.so` | AVX2 C reference model, bit-true with the RTL (x86-64 Linux) |
| `NvLDPC-WSH.ipynb` | End-to-end demo: build, co-simulate, characterize, plot |
| `main_wsh.cpp` | C++ harness driving the model and the Verilated RTL |
| `results/` | FER/BLER, burst-error and throughput figures |
| `FAQ.md` | Specification, interfaces, integration guide, verification methodology |
| `LICENSE`, `SOLDERPAD-2.1.txt`, `NOTICE` | License texts and attribution notices |

> The RTL is distributed as a flattened single file for tool compatibility.
> Integration support, custom configurations and porting are available
> under a commercial engagement.

## Quick start

Run the full flow in a browser, no installation:

**[https://colab.research.google.com/github/WuShengHan/NvLDPC-WSH/blob/main/NvLDPC-WSH.ipynb](https://colab.research.google.com/github/WuShengHan/NvLDPC-WSH/blob/main/NvLDPC-WSH.ipynb)**

For a local build, tool versions, expected runtime and how to reproduce a
specific data point, see [FAQ §7](FAQ.md#7-reproducing-the-simulation).

## Integration at a glance

- One clock, active-low reset, `clear` starts a codeword, `out_done` marks completion.
- 64-bit hard-bit plane (`hb_in`) and soft-bit plane (`sb_in`); `llr_sb` programs the LLR mapping.
- Encoder and decoder are mutually exclusive via `enc0_h1s2`; unused pins are inert.
- `max_iter`, `llr_sb`, `magic_dec`, `enc0_h1s2`, `which_code` are static during a codeword — declare them as false paths and reap the timing benefit.
- Add your own CRC check downstream. LDPC mis-correction is a real failure mode; the FAQ explains why CRC is mandatory, not optional.

Full signal list, timing rules and a worked LLR example: **[FAQ.md](FAQ.md)**.

## Published vs. available under engagement

| Capability | Published here | Available under engagement |
| --- | --- | --- |
| Codeword length | 2 KiB (modes 0, 1) | 1 KiB, 4 KiB, other geometries |
| Parity configurations | 272 B (QLC), 208 B (TLC) | 304 B, 240 B, custom sizes |
| LLR resolution | 2-bit | 2-bit/3-bit  |
| Data interface width | 64-bit | 128 / 256 / 512-bit |
| Early-completion handshake | `out_done` | `pre_done` (reduces I/O cycles) |
| Tuning constant | Default `magic_dec` | Optimized  |
| RTL form | Flattened single file | Flattened single file |

## Commercial services

The published RTL is free and stays free. Paid work covers engineering effort
and contractual terms beyond the public release.

**1. Integration consulting** — hourly or fixed scope
Interface and handshake review, SDC/false-path review, synthesis and timing
triage, CRC and padding strategy, verification plan review.

**2. Custom IP** — fixed scope with acceptance criteria
Other codeword lengths and parity sizes, 3-bit soft resolution, wider data
planes, `pre_done` handshake, channel-specific `magic_dec` tuning, parity-matrix
relaxation for your RBER profile.

**3. Porting and closure**
Target-node ASIC porting, FPGA device porting, timing closure, area reduction.

**4. Commercial agreement**
Attribution waiver, warranty, indemnity, support SLA, structured RTL source.

**Typical deliverables:** RTL + bit-true C model + testbench + characterization
report (FER/BLER vs. RBER, burst stress, throughput/latency) + integration guide
+ SDC template.

**Typical acceptance criteria** (agreed per project): bit-true match against the
C model over an agreed codeword count; FER target at your specified RBER with a
stated test volume; Fmax on your target library; gate-count budget.

**To start**, email WuShengHan@outlook.com with:
target NAND geometry and page size · TLC/QLC · RBER profile or channel model ·
throughput and latency budget · area budget · target node or FPGA device ·
schedule. NDA first if you prefer.

## Adoption and attribution

Using this IP is free. If it is useful to you, please:

1. Keep the license and `NOTICE` files with the source you redistribute
   (Apache-2.0 §4 — see [License](#license) below).
2. Add this line to your product documentation, datasheet or "about" page:

   > This product includes **NvLDPC-WSH**, an open-source Verilog IP developed by
   > **Wu ShengHan** (https://github.com/WuShengHan/NvLDPC-WSH), licensed under
   > Apache-2.0 WITH SHL-2.1.

3. Tell me where you used it — a short email is genuinely useful, and citing
   the repository helps other controller teams find it.

If attribution in product documentation is a problem for your product, an
attribution waiver is available under a commercial agreement.

## Feedback and issue reporting

I would rather hear about a problem than have you silently work around it.
Please report anything unclear in the IP, the documentation or the verification
content — including cases where you cannot reproduce a published figure.

- **[Issues](../../issues)** — functional bugs, RTL/model mismatch, broken build, documentation errors
- **[Discussions](../../discussions)** — integration questions, channel modeling, configuration advice
- **WuShengHan@outlook.com** — anything confidential, or commercial scope

Independent comparison against other ECC solutions is welcome — please state the channel model and test volume so the comparison is apples-to-apples.

## License

This project is licensed under **Apache-2.0 WITH SHL-2.1**
(Solderpad Hardware License v2.1).

| File | Contents |
| --- | --- |
| [`LICENSE`](LICENSE) | Apache License 2.0, full unmodified text |
| [`SOLDERPAD-2.1.txt`](SOLDERPAD-2.1.txt) | Solderpad Hardware License v2.1 wraparound terms (read together with the Apache License) |
| [`NOTICE`](NOTICE) | Copyright and attribution notices for this project |

Solderpad 2.1 is a permissive, hardware-aware wraparound of Apache-2.0. It
extends the licensed rights to design rights and semiconductor topographies,
and explicitly treats netlists, FPGA bitstreams and mask works as "Object"
form. At your option, you may treat this work as licensed under plain
Apache-2.0 instead.

### License scope

| Component | Files | License |
| --- | --- | --- |
| Verilog RTL | `ldpc_wsh.v` | Apache-2.0 WITH SHL-2.1 |
| Reference model, harness, demo | `libwsh.so`, `*.cpp`, `*.ipynb` | Apache-2.0 |
| Figures & documentation | `results/*.png`, `*.md` | CC-BY-4.0 |

Code examples inside documentation are licensed under the same terms as the
corresponding source files, not CC-BY-4.0.

### What you may do

- Use the RTL for any purpose, including commercial products
- Modify, synthesize and ship netlists, bitstreams or silicon
- Keep your own modifications and your larger design closed and proprietary

### What you must do (Apache-2.0, Section 4)

1. Give recipients a copy of the license.
2. Mark modified files with a prominent notice stating that you changed them.
3. Retain the copyright, patent, trademark and attribution notices in the
   source form you distribute (notices that do not pertain to your derivative
   work may be dropped).
4. Carry the contents of `NOTICE` in at least one of: a `NOTICE` file shipped
   with your work, the source or documentation provided with it, or a display
   where third-party notices normally appear.

No freedom-to-operate warranty is given. Only the licensor's own licensable
patent claims are granted under Section 3; third-party patents are not licensed
here. The design is provided "AS IS", without warranty of any kind.

The license granted above is perpetual and irrevocable. Paid services add
engineering work and contractual terms; they do not restrict access to the
code already published here.

---

**Author:** Wu ShengHan · **Contact:** WuShengHan@outlook.com ·
**Repository:** https://github.com/WuShengHan/NvLDPC-WSH

<sub>GitHub's sidebar shows "Apache-2.0" because it auto-detects the `LICENSE`
file. The complete license of this project is Apache-2.0 WITH SHL-2.1 — see
`SOLDERPAD-2.1.txt` and the SPDX headers in each source file.</sub>