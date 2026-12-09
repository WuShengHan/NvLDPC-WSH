# NvLDPC-WSH
A production-ready LDPC verilog IP for NVM storage systems. Free for academic, evaluation and product use; If this IP is helpful to you, please drop me an email and cite this repo .

# Spec in this repo
This repo provides verilog ip with two modes to support TLC/QLC NAND controller

# File list
The synthesizable RTL (ASIC/FPGA) will be published at `rtl/ldpc_wsh.v`.

# FAQ
FAQ.md would list questions about how to use ip

# License
This project is licensed under **Apache-2.0 WITH SHL-2.1**
(Solderpad Hardware License v2.1).

| File | Contents |
| --- | --- |
| [`LICENSE`](LICENSE) | Apache License 2.0, full unmodified text |
| [`SOLDERPAD-2.1.txt`](SOLDERPAD-2.1.txt) | Solderpad Hardware License v2.1 wraparound terms (to be read together with the Apache License) |
| [`NOTICE`](NOTICE) | Copyright and attribution notices for this project |

Solderpad 2.1 is a permissive, hardware-aware wraparound of Apache-2.0. It
extends the licensed rights to design rights and semiconductor topographies,
and explicitly treats netlists, FPGA bitstreams and mask works as "Object"
form. At your option, you may treat this work as licensed under plain
Apache-2.0 instead.

## License scope

| Component | Files | License |
| --- | --- | --- |
| Verilog RTL | `rtl/*.v` | Apache-2.0 WITH SHL-2.1 |
| C++ testbench / demo | `*.cpp`, `**.ipynb`, `libwsh.so` | Apache-2.0 |
| Figures & docs | `results/*.png`, `*.md` | CC-BY-4.0 |

Code examples inside documentation are licensed under the same terms as the
corresponding source files, not CC-BY-4.0.

## What you may do

- Use the RTL for any purpose, including commercial products
- Modify, synthesize and ship netlists, bitstreams or silicon
- Keep your own modifications and your larger design closed and proprietary

## What you must do (Apache-2.0, Section 4)

1. Give recipients a copy of the license.
2. Mark modified files with a prominent notice stating that you changed them.
3. Retain the copyright, patent, trademark and attribution notices in the
   source form you distribute (notices that do not pertain to your derivative
   work may be dropped).
4. Carry the contents of `NOTICE` in at least one of: a `NOTICE` file shipped
   with your work, the source or documentation provided with it, or a display
   where third-party notices normally appear.

## Attribution

If you ship a product based on this IP (board, bitstream, netlist or chip),
please keep the following line in your product documentation, datasheet or
"about" page:

> This product includes **NvLDPC-WSH**, an open-source Verilog IP developed by
> **Wu ShengHan** (https://github.com/WuShengHan/NvLDPC-WSH), licensed under
> Apache-2.0 WITH SHL-2.1.

Please do not strip the file headers, the `NOTICE` file or this attribution.
If attribution in product documentation is a problem for your product, see
the commercial option below.

# Commercial services

The RTL published here is free to use under the license above. Paid options
are available when you need more than the published version:

- Optimized configurations, timing closure, and porting to your FPGA/ASIC flow
- Other interface variants and specifications not published in this repository
- Integration support and design review (hourly or fixed-scope consulting)
- A commercial agreement including attribution waiver, warranty and indemnity

Contact: **WuShengHan@outlook.com**

The license granted above is perpetual and irrevocable. Paid services add
engineering work and contractual terms; they do not restrict access to the
code already published here.

---

<sub>GitHub's sidebar shows "Apache-2.0" because it auto-detects the `LICENSE`
file. The complete license of this project is Apache-2.0 WITH SHL-2.1 — see
`SOLDERPAD-2.1.txt` and the SPDX headers in each source file.</sub>

