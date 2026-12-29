# Implementation 

with ASAP7 (Process 7nm) on OpenROAD platform

Tool: Yosys 0.68, OpenROAD 26Q4-4490-g51b519df38, KLayout 0.30.14(Python module) 
PDK: OpenROAD-flow-scripts asap7 platform

## SUMMARY
|ITEM|RESULTS|
|-|-|
|Cell area |**30,137.9 um^2**(0.03014 mm^2), sequential 10,443.7 um^2(34.65%)|
|gate count|**Est. 344,500 gates** (30,137.9 / NAND2x1 area 0.08748 um^2)|
|Cells|220,136 (FF 27,550 all DFFASRHQNx1 async set/reset type, Comb 192,586, latch 0) |
|SYN peak|**Est. 721 MHz**(min period 1,387ps; reg-to-reg including I/O+ multicycle path constraint)|
|APR max freq.(post-GR STA estimated)|util 80%  **699 MHz**, util 85%  **692 MHz**, util 70%  **700 MHz**|
|Max feasible utilization|**85%** (GR congestion overflow 0); 88% GR congestion 21 round extra iteration aborted without resolving, 90% GP failed directly|
