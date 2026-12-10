# Design Guidelines and FAQ
NvLDPC-ECC Verilog IP is designed from nand controller product, storage such as SSD, ufs, emmc, microSD. This evaluated by 
- correction power
- throughtput/bandwidth/latency
- cost/die area/gate count
- flexibility/parity support
- power consumption

This repo provide the the most efficient cost in length 2KB + 2 parity modes.
- 2bit LLR calculating: only use {-3,-2,-1,0,1,2,3}
- iowidth is 64 bits
- correction curve is smoothly below Xe-8, with even the optimal magic number makes below Ye-10.
- over 120MHz synthesized and after routed in Xilinx high-end FPGA, so ASIC implement over 600M Hz is quite easy.
- integrated with encoder and decoder

On the other words, stronger correction means: 
- update 64bit optimized magic_dec  ( github is normal, mail me if you need)
- if use longer length (4KB) 
- 3bit LLR calculating
- more suitable parity length (mode 2 and 3) 
- parity matrix relaxation.

Higher throughput/shorter latency means:
- data movement by using level signal:pre_done that reacts in advance than out_done ( github not, mail me if you need) 
- stronger correction use less iteration
- extend iowidth to 128b/256b/512b(if 4kb)
- high digital clock frequency

Lower power consumption means:
- shorter length (1KB)
- lower bandwidth, ex iowidth 32b

More parity supports are always possible when enough due-area budget. Each parity size will be simulated under FER over terabyte

## Spec
| Modes | Length | Notes |
| --- | --- | --- |
| 0 | 2KB+16B+272B | For QLC |
| 1 | 2KB+16B+208B | For TLC |
| 2 | 2KB+16B+304B | Not in this repo |
| 3 | 2KB+16B+240B | Not in this repo |
| N | 4KB+... | Not in this repo |
| X | 1KB+... | Not in this repo |

## How to run
It is convient to run in browser from https://colab.research.google.com/github/WuShengHan/NvLDPC-WSH/blob/main/colab_run.ipynb . Or you may build this by you own env.

### Q1 What is need to be noted on your own product if use this ip ?
cite this repo. Put thee sentence in all your document
" ECC ip is from https://github.com/WuShengHan/NvLDPC-WSH "

### Q2 What is burst error simulation?

### Q3 How to run soft-input simulation?

### Q4 What is need to be checked before start your product development ?
-- Make sure how to run encoding, hard/soft decoding flow. 
-- trigger clear and monitor out_done or pre_done(this will greatly helps). 
-- syn/apr note: all are true path except these signals: max_iter, llr_sb, magic_dec , enc0_h1s2, which_code, are static that must keep unchanged when triggering clear.
-- encoder pins have no action when enc0_h1s2!=0, so decoder pins are the same.

### Q5 I want pure verlog testbench?
Yeah, this task from verilator-cpp to verilog testbench is quite easy by AI. Remember verification criterion is long-time running, over terabyte testing and let re-produce flow possible if you suspect any questions or double check data generation.

### Q6 Why you say this ip is the best?



