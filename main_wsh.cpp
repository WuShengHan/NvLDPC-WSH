// Copyright 2012-2026 Wu ShengHan
// SPDX-License-Identifier: Apache-2.0
// NvLDPC-WSH demo harness. Source: https://github.com/WuShengHan/NvLDPC-WSH
// See LICENSE and NOTICE. Provided "AS IS", no warranty.
#include <iostream>
#include <fstream>

#define  HARD_INPUT
#include <immintrin.h>
#include <math.h>
#include <ctime>
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <string.h>
#include <pthread.h>
#include <dlfcn.h>

#ifndef NO_VERILATOR
//#define DUMP_VCD
#include "svdpi.h"
//#include "Vtb_top_verilator__Dpi.h"
#include "Vldpc_wsh.h"
#ifdef DUMP_VCD
    #include <verilated_vcd_c.h>
#endif
#include "verilated.h"
#include <iomanip>
#include <exception>
#include <cerrno>

static vluint64_t main_time = 0;
#ifdef DUMP_VCD
VerilatedVcdC* tfp;
#endif
Vldpc_wsh     *top;
#endif

#define RATIO_STRONG_ERROR     0.22  
#define RATIO_STRONG_CORRECT   0.91   

// Function pointer type matching the decoder API (keep the int& exactly).
using type_dec = int  (*)(char *, char *, int &, int &);
using type_enc = void (*)(const char *, unsigned long long *, int);
type_dec decoder = nullptr;
type_enc encoder = nullptr;
void *libwsh     = nullptr;
int  *p_var_N;
int  *p_check_M;
int  *p_max_iter;
unsigned long long *p_magic_dec;

#define var_N     (*p_var_N)
#define check_M   (*p_check_M)

extern char  **llrmap; // 2b or 3b
int *encoded_bit;
unsigned long long * cw_bit ; 
// ----------------
//
// ----------------
int   min_loop     = 1000 ;
int   min_error    = 300  ;
int   test_per_msg = 10000 ;

float sn_start = 5.60;
float sn_end   = 5.85;
float sn_step = 0.20;
int   binary_flip  ;
int   seflp        ;
int   scflp        ;
long  *idum        ;
long  longi        ;
double  var        ;

long  snr_runs     = 7000000;
int    max_hist    = 500; 
int    mode_select ;
int   *cnt_cor    ;
int   *cnt_uncor  ;  
int   *cnt_alias  ;
int  **cnt_plot   ;
// ----------------
//
// ----------------
using std::cout;
using std::endl;
using std::ofstream;
using std::ifstream;

#define IM1 2147483563
#define IM2 2147483399
#define AM (1.0/IM1)
#define IMM1 (IM1-1)
#define IA1 40014
#define IA2 40692
#define IQ1 53668
#define IQ2 52774
#define IR1 12211
#define IR2 3791
#define NTAB 32
#define NDIV (1+IMM1/NTAB)
#define EPS 1.2e-7
#define RNMX (1.0-EPS)
double ran2(long *idum)
{
    int j;
    long k;
    static long idum2=123456789;
    static long iy=0;
    static long iv[NTAB];
    float temp;
    if (*idum <= 0) { 
        if (-(*idum) < 1) *idum=1; 
        else *idum = -(*idum);
        idum2 = (*idum);
        for (j=NTAB+7;j>=0;j--) { 
            k = (*idum)/IQ1;
            *idum = IA1*(*idum-k*IQ1)-k*IR1;
            if (*idum < 0) *idum += IM1;
            if (j < NTAB) iv[j] = *idum;
        }
        iy = iv[0];
    }
    k = (*idum)/IQ1;
    *idum = IA1*(*idum-k*IQ1)-k*IR1;
    if (*idum < 0) *idum += IM1; 
    
    k = idum2/IQ2;
    idum2 = IA2*(idum2-k*IQ2)-k*IR2;
    if (idum2 < 0) idum2 += IM2;
    
    j  = iy/NDIV; 
    iy = iv[j]-idum2; 
    iv[j] = *idum; 
    if (iy < 1) iy += IMM1;
    if ((temp=AM*iy) > RNMX) return RNMX; 
    else return temp;
}


void normal(long *idum, double var, double &n1, double &n2 )
{
    double x1, x2, s, t;
    do{
        x1 = ran2(idum);
        x2 = ran2(idum);
        x1 = 2 * x1 - 1;
        x2 = 2 * x2 - 1;
        s = x1 * x1 + x2 * x2;
    }while( s >= 1.0 );
    t = ( -2 * log(s) )/s;
    t = sqrt(t);
    n1 = var*x1*t;
    n2 = var*x2*t;
}

void write_report(ofstream & outFile, double sn, int errbit_cnt, int block_err, long i, int flag)
{
    int    j;
    long   all;
    double avg_hard_error;
    double block_err_rate;
    double out_BER;
    
    time_t now = time(0);
    tm *ltm = localtime(&now);
    outFile << "now is "   << 1900+ltm->tm_year<<"/"<< 1+ltm->tm_mon <<"/";
    outFile <<ltm->tm_mday <<" "<<ltm->tm_hour <<":"<<ltm->tm_min    <<":"<<ltm->tm_sec<< endl;      
    
    outFile << "NUM_VAR       = " << var_N          << " ;" << endl;
    outFile << "NUM_CHK       = " << check_M        << " ;" << endl;
    outFile << "max_iter      = " << (*p_max_iter)  << " ;" << endl;
    outFile << "SNR           = " << sn             << " ;(dB)" << endl;
    outFile << "Error_Bit     = " << errbit_cnt     << " ;"<< endl;
    outFile << "Error_Block   = " << block_err      << " ;"<< endl;
    outFile << "Total_Block   = " << i              << " ;"<< endl;
    for( j = 0, all = 0; j < max_hist; j ++ ) 
    {
        if( cnt_cor[j] >= all )  
        {
            avg_hard_error = j+1 ;
            all = cnt_cor[j] ;
        }
    }
    outFile << "Average_Error = " << avg_hard_error << " ; // " << binary_flip << "/65535" ;
    outFile << endl ;
    
    block_err_rate = static_cast<double>(block_err)/static_cast<double>(i);
    out_BER        = static_cast<double>(errbit_cnt)/static_cast<double>(i*var_N);
    
    if(block_err > 0)   outFile << "BLER          = "<< (block_err_rate) << " ; " << 10*log10(block_err_rate) << "dB" <<endl;
    else                outFile << "BLER = " << (block_err_rate) << " ;" << endl;
    
    outFile << "  ----  Correctable initial Error Count ----- " << endl;
    for( j = 0; j < max_hist; j ++ ) 
    {
        if( cnt_cor[j] !=0 )       outFile << "Correctable_Error_" << j+1 <<" = "<< cnt_cor[j] <<" ;" << endl;
    }
    outFile << "  ----  Uncorrectable initial Error Count --- " << endl;
    for( j = 0; j < max_hist; j ++ ) 
    {
        if( cnt_uncor[j] !=0 )     outFile << "Uncorrectable_Error_" << j+1 <<" = "<< cnt_uncor[j] <<" ;" << endl;
    }    
    outFile << "------------------------------------------------------- " << endl;
    if(flag==1) 
    {
        cout << "SNR           = " << sn               << " dB" << endl;
        cout << "Average_Error = " << avg_hard_error   << " ;"<< endl;   
        cout << "BLER          = " << (block_err_rate) <<" = "<< block_err << "/" << i << ", "<< errbit_cnt << endl;    
    }
}

void bpsk_awgn( __m256i m256z[], long *idum, double var, int *tx_code, char *lratio, int &num_awgn)
{
    #ifndef HARD_INPUT
    const char ch_idx = 1;   // default 
    #else
    const char ch_idx = 2;  
    #endif
    //
    //  if change ch_idx to 2 when hard-input decoding, 
    //      decoder need to change tuning parameter for extra correction gain
    //
    char v1, v2; 
    int i, sign;
    double n1, n2, a1, a2;
    num_awgn = 0;
    for( i = 0; i < var_N/2; i++ )
    {
        a1 = (tx_code[2*i  ]) ? -1 : 1;
        a2 = (tx_code[2*i+1]) ? -1 : 1;        
        normal( idum, var, n1, n2 );
        
        sign = ((a1+n1)>=0) ? 1 : -1;	
		v1 = ( ((a1+n1)>0.5)||((a1+n1)<-0.5) )? sign*2 : sign*ch_idx;

        sign = ((a2+n2)>=0) ? 1 : -1;
		v2 = ( ((a2+n2)>0.5)||((a2+n2)<-0.5) )? sign*2 : sign*ch_idx;
		
        lratio[2*i  ] = v1;
        lratio[2*i+1] = v2;

        if( (v1<0)^(tx_code[2*i  ]==1) )  num_awgn++;
        if( (v2<0)^(tx_code[2*i+1]==1) )  num_awgn++;

    }
    if(num_awgn>=max_hist)
    {
        num_awgn = max_hist-1;
        printf("Warning: num_awgn is larger than %d\n", max_hist);
    }  
}

void bpsk_burst(int *tx_code, char *lratio, int err_start, int num_inject)
{
    for (int i = 0; i < var_N; i++) 
    {
        lratio[i] = (tx_code[i] == 1) ? -2 : 2;
    }

    for (int i = 0; i < num_inject; i++) 
    {
        int idx = (err_start + i) % var_N;
        lratio[idx] = (-1)*lratio[idx];       
    } 
}

unsigned long lfsr113(void) {
  // Generates random 32 bit numbers.
  // NOTE: the seed MUST satisfy
  // z1 > 1, z2 > 7, z3 > 15, and z4 > 127 
  static unsigned long z1 = 0x1234;
  static unsigned long z2 = 0x5678;
  static unsigned long z3 = 0x9abc;
  static unsigned long z4 = 0xdef0;
  unsigned long b;
  b  = (((z1 <<  6) ^ z1)  >> 13);
  z1 = (((z1 & 4294967294) << 18) ^ b);
  b  = (((z2 <<  2) ^ z2)  >> 27);
  z2 = (((z2 & 4294967288) <<  2) ^ b);
  b  = (((z3 << 13) ^ z3)  >> 21);
  z3 = (((z3 & 4294967280) <<  7) ^ b);
  b  = (((z4 <<  3) ^ z4)  >> 12);
  z4 = (((z4 & 4294967168) << 13) ^ b);
  return (z1 ^ z2 ^ z3 ^ z4);
}

static inline unsigned int crc16_u64(unsigned int crc, unsigned long long data, int nbits)
{
    unsigned int poly = 0x1021u;
    int i;
    for (i = nbits - 1; i >= 0; i--) 
    {
        unsigned int fb = ((crc >> 15) & 1u) ^ (unsigned int)((data >> i) & 1ULL);
        crc = (crc << 1) & 0xFFFFu;      
        if (fb)     crc ^= poly;
    }
    return crc;
}
int info_source(unsigned long long *cw_bit, int info_length, int is_encode)
{
    int i, q, w;
    unsigned long long ran_num, qc = 0, last;
    unsigned int crc = 0xFFFFu, rx_crc;
    const int base_idx = (int)(check_M / 64);
    const int W        = info_length / 64; 

    q = info_length / 16;

    if (is_encode) 
    {
        for (i = 0; i < q; i++) 
	{           
            ran_num = lfsr113() % 0xffff;
            qc = (ran_num << 48) | (qc >> 16);
            if ((i % 4) == 3)        cw_bit[base_idx + (i / 4)] = qc;
        }
    }

    last = cw_bit[base_idx + W - 1] & ~0xFFFFULL; 
    for (w = 0; w < W - 1; w++)      crc = crc16_u64(crc, cw_bit[base_idx + w], 64);
    crc = crc16_u64(crc, last, 64);            

    if (is_encode) 
    {
        cw_bit[base_idx + W - 1] = last | (unsigned long long)crc; 
        return 1;
    }
    rx_crc = (unsigned int)(cw_bit[base_idx + W - 1] & 0xFFFFULL);
    return (crc == rx_crc) ? 1 : 0;
}

int plot_func(void)
{
#ifndef NO_VERILATOR
    int ii;
    FILE *fp = fopen("./plot.py", "w");
   
    char str[200];
    if(mode_select==0)   sprintf( str,"mode 0:2KB+16B+272B for QLC");
    if(mode_select==1)   sprintf( str,"mode 1:2KB+16B+208B for TLC");
    if(mode_select==2)   sprintf( str,"mode 2:2KB+16B+304B for QLC");
    if(mode_select==3)   sprintf( str,"mode 3:2KB+16B+240B for TLC");

    fprintf(fp, "cycle_rpt={}; cycle_rpt['%s']= { 'len_info':%d, 'inerr':[", str, var_N);
    for(int ii=0; ii<longi; ii++)  fprintf(fp, "%d,", cnt_plot[0][ii]);
    fprintf(fp, "], 'cycle':[");
    for(int ii=0; ii<longi; ii++)  fprintf(fp, "%d,", cnt_plot[1][ii]);
    fprintf(fp, "]}\n");
    fprintf(fp, "xlmt=180; gap=8; clkf=600; max_th=2500; import glob, re, os, sys, numpy as np, matplotlib.ticker, matplotlib.pyplot as plt, matplotlib.colors as colors; fig, ax1 = plt.subplots(); ss=0; dnum=int(xlmt/gap)+1; style=[['-r'],['-b'],['-g'],['-k']]; workpath='./'\n"
                "for mode in cycle_rpt.keys():\n"
                "    ydata = [0]*dnum; pltnn = [0]*dnum\n"
                "    for ii in range(len(cycle_rpt[mode]['inerr'])):\n"
                "        kk = round(cycle_rpt[mode]['inerr'][ii]/gap)\n"
                "        if kk>=dnum: kk = dnum-1\n"
                "        ydata[kk] += cycle_rpt[mode]['cycle'][ii]; pltnn[kk] += 1\n"
                "    for ii in range(len(ydata)):\n"
                "        if pltnn[ii]==0: ydata[ii] = 0\n"
                "        else: ydata[ii] = cycle_rpt[mode]['len_info']*clkf/8.0/(ydata[ii]*1.0/pltnn[ii])\n"
                "    xdata = range(0, dnum*gap, gap); mth = re.search(r'(\\d+)_(\\d+)_QC(\\d+)_DEG(\\d)_(\\d+)', mode)\n"
                "    legend = '%%s' %% ( mode )\n"
                "    ax1.plot(xdata, ydata, style[ss][0], label=legend); ss = (ss+1)%%(len(style))\n"
                "ax1.set_xlabel('random bit flip', fontsize=24); ax1.set_ylabel('throughput MBps', fontsize=24)\n"
                "ax1.xaxis.set_tick_params(labelsize=24); ax1.yaxis.set_tick_params(labelsize=24)\n"
                "ax1.tick_params(which='major', length=7); ax1.tick_params(which='minor', length=5)\n"
                "plt.xlim(0, xlmt); plt.ylim(0, max_th); plt.title(' NvLDPC-WSH verilog ip throughput for NAND clk=%%d' %% int(clkf), fontsize=20)\n"
                "plt.legend(loc='upper right', fontsize=16); ax1.grid(True, which='both'); fig.set_size_inches(12,8)\n"
                "plt.savefig(workpath+'figure.png', dpi=200); #plt.show()\n");
    fclose(fp);
#endif
    return 0;
}

typedef struct { int x; int y; float v;} point_plot;
int plot_burst(point_plot *pt, int max_inj)
{
    FILE *fp = fopen("plot.py", "w");
    if (!fp) 
    {
        printf("Failed to create plot.py\n");
        return 1;
    }
    char str[200];
    if(mode_select==0)   sprintf( str,"mode 0:2KB+16B+272B for QLC");
    if(mode_select==1)   sprintf( str,"mode 1:2KB+16B+208B for TLC");
    if(mode_select==2)   sprintf( str,"mode 2:2KB+16B+304B for QLC");
    if(mode_select==3)   sprintf( str,"mode 3:2KB+16B+240B for TLC");

    fprintf(fp, "import numpy as np\nimport matplotlib.pyplot as plt\n");
    fprintf(fp, "from matplotlib.colors import LinearSegmentedColormap, LogNorm, Normalize\n\n");
    fprintf(fp, "latency_data = {}; latency_data[\"%s\"]= [", str);
    for (int i = 0; i < max_inj; i++) 
    {
       fprintf(fp, "(%d,%d,%.2f),", pt[i].x, pt[i].y, pt[i].v);
    }
    fprintf(fp, "]\n\n");
    fprintf(fp, "def plot_latency_heatmap(dat_name, output_filename='figure.png',\n");
    fprintf(fp, "                         x_bins=150, y_bins=None, use_log_scale=True):\n");
    fprintf(fp, "    lat_data = latency_data[dat_name]; plt.figure(figsize=(9, 4.2))\n");
    fprintf(fp, "    x_data = np.array([item[0] for item in lat_data])\n");
    fprintf(fp, "    y_data = np.array([item[1] for item in lat_data])\n");
    fprintf(fp, "    latency_values = np.array([item[2] for item in lat_data])\n\n");
    fprintf(fp, "    min_latency = min(latency_values); max_latency = max(latency_values)\n");
    fprintf(fp, "    unique_y = np.unique(y_data)\n");
    fprintf(fp, "    if y_bins is None:\n");
    fprintf(fp, "        y_bins = min(len(unique_y), 80)\n\n");
    fprintf(fp, "    colors = [(0.85, 0.93, 1.0),(0.60, 0.80, 0.95),(0.35, 0.65, 0.90),(0.15, 0.45, 0.80),(0.05, 0.25, 0.60),(0.0, 0.10, 0.40)]\n");
    fprintf(fp, "    cmap = LinearSegmentedColormap.from_list('blue_cmap', colors, N=256)\n\n");
    fprintf(fp, "    cmap.set_bad(color=(0.85, 0.93, 1.0))\n\n");
    fprintf(fp, "    heatmap, xedges, yedges = np.histogram2d(\n");
    fprintf(fp, "        x_data, y_data,\nweights=latency_values,\nbins=[x_bins, y_bins])\n\n");
    fprintf(fp, "    count, _, _ = np.histogram2d(x_data, y_data, bins=[x_bins, y_bins])\n    mask = count > 0\n\n");
    fprintf(fp, "    heatmap_avg = np.full_like(heatmap, np.nan, dtype=float)\n");
    fprintf(fp, "    heatmap_avg[mask] = heatmap[mask] / count[mask]; extent = [xedges[0], xedges[-1], yedges[0], yedges[-1]]\n\n");
    fprintf(fp, "    if use_log_scale:\n");
    fprintf(fp, "        norm = LogNorm(vmin=max(min_latency, 1), vmax=max_latency); scale_type = 'Logarithmic'\n");
    fprintf(fp, "    else:\n");
    fprintf(fp, "        norm = Normalize(vmin=min_latency, vmax=max_latency); scale_type = 'Linear'\n\n");
    fprintf(fp, "    im = plt.imshow(heatmap_avg.T,extent=extent,origin='lower',aspect='auto',cmap=cmap,norm=norm,interpolation='nearest')\n\n");
    fprintf(fp, "    cbar = plt.colorbar(im); cbar.set_label('Latency (ns)', fontsize=12)\n\n");
    fprintf(fp, "    cbar.ax.text(1.5, 0.02, f'Min: {min_latency} ns',fontsize=9, transform=cbar.ax.transAxes, ha='left')\n");
    fprintf(fp, "    cbar.ax.text(1.5, 1, f'Max: {max_latency} ns',fontsize=9, transform=cbar.ax.transAxes, ha='left', va='top')\n\n");
    fprintf(fp, "    plt.title('NvLDPC-WSH verilog ip burst-err latency for NAND\\n %%s'%%dat_name, fontsize=12)\n");
    fprintf(fp, "    plt.xlabel('burst begin', fontsize=12);plt.ylabel('burst error', fontsize=12);plt.grid(True)\n\n");
    fprintf(fp, "    plt.tight_layout(); plt.savefig(output_filename, dpi=150, bbox_inches='tight')\n");
    fprintf(fp, "    #plt.show()\n\n");
    fprintf(fp, "plot_latency_heatmap(\"%s\")\n", str);
    fclose(fp);
    return 0;
}

#ifndef NO_VERILATOR
void tick()
{
    top->clk = 0;
    top->eval();
    #ifdef DUMP_VCD
    tfp->dump(main_time);
    #endif
    main_time++;

    top->clk = 1;
    top->eval();
    #ifdef DUMP_VCD
    tfp->dump(main_time);
    #endif
    main_time++;
}

void top_init(int mode_select)
{
    // ===== Reset =====
    top->rst_n = 0;
    top->clear        = 0;
    top->enc0_h1s2    = 0;
    top->which_code   = mode_select;
    top->max_iter     = (*p_max_iter); 
    top->magic_dec    = (*p_magic_dec);    // significantly affect correcting power
    top->llr_sb       = 0xEFEF2121;   // only 1,2,3,F,E,D available
    top->hb_in        = 0;
    for(int ii=0; ii<4; ii++)   top->sb_in[ii]     = 0;
    top->info_q       = 0;
    for(int ii=0; ii<8; ii++)   top->sign4d_q[ii]  = 0;
    top->enc_vdin     = 0;
    top->enc_din      = 0;
    tick();
    tick();
    top->rst_n = 1;
    tick();  
}

void top_enc(unsigned long long *cw_bit, int mode_select)
{
    top->clear = 1;
    tick();  
    top->clear = 0;
    tick();  
    //printf("num_var = %d\n", top->num_var);
    
    for(int ii=0, adr=0; ii<=var_N; ii+=64)
    {
        adr = (int)(((ii+check_M)%var_N)/64);
        top->enc_vdin = 1;
        top->enc_din  = (ii<(var_N-check_M)) ? (uint64_t) cw_bit[adr] : (uint64_t) 0;
        //printf("%d, %lx  \n", ii, top->enc_din);
        if((top->is_parity==1)&&(top->enc_vdout==1))
        {

            if(top->enc_dout!=cw_bit[adr-1])      printf("Mismatch Encoder !");
            //printf("%d, %lx vs gold %llx, \n", ii, top->enc_dout, cw_bit[adr-1]);
        }
        tick();
    }
    top->enc_vdin = 0;
}

void top_dec(char *lratio, int &rtl_cycle, int &num_rtl)
{
	static int init = 0;
    static uint64_t *hb_in;
    static uint32_t *sb_in;
    static uint64_t *info_b;
    static uint32_t *sign4d_b;	
	
	if(init==0)
	{
        hb_in       = (uint64_t *)malloc( sizeof(uint64_t)*(int)(var_N/64) );
        sb_in       = (uint32_t *)malloc( sizeof(uint32_t)*(int)(var_N/16) );
        info_b      = (uint64_t *)malloc( sizeof(uint64_t)*(int)(var_N/64) );
        sign4d_b    = (uint32_t *)malloc( sizeof(uint32_t)*(int)(var_N/8 ) );		
		init = 1;
	}
    for(int ii=0; ii<(int)(var_N/64); ii++)
    {
        int idx = (ii*64+check_M)%var_N ; 
        uint64_t hb_tmp   = 0;
        uint32_t sb_tmp[2]= {0 ,0};
        for(int jj=0; jj<64; jj++)
        {
            if( lratio[idx+jj]<0 )       hb_tmp |= (0x1ULL<<jj); 
            if((lratio[idx+jj]>1)||(lratio[idx+jj]<-1))
            {
                if(jj<32)   sb_tmp[0] |= (0x1ULL<<jj);
                else        sb_tmp[1] |= (0x1ULL<<(jj-32)); 
            }
        }
        hb_in[ii]  = hb_tmp ;
        for(int jj=0; jj<4; jj++)     sb_in[4*ii+jj] = (jj<2) ? sb_tmp[jj] : 0 ;
    }

    // ----------
    //
    // ----------
    uint64_t  hb_qin    = 0;
    uint32_t  sb_qin[4] = {0,0,0,0}; 
    uint64_t  info_qin  = 0;
    uint32_t  sign4d_qin[8] = {0,0,0,0,0,0,0,0};
    top->enc0_h1s2 = 2;   // hard-input or soft-input
    tick();  
    top->clear = 1;
    tick();  
    top->clear = 0;
    rtl_cycle  = 0;
    while(!top->out_done)
    {
        //  input
        top->hb_in = hb_qin;
        hb_qin     = hb_in[top->hb_addr];
        for(int ii = 0; ii<4; ii++)   top->sb_in[ii] = sb_qin[ii];
        for(int ii = 0; ii<4; ii++)   sb_qin[ii]     = sb_in[top->sb_addr*4+ii];
        //  output
        top->info_q = info_qin;
        if(top->info_cs)
        {
           info_qin = info_b[top->info_ar];
           if(top->info_we)
           {
               info_b[top->info_aw] = top->info_d;
           }
        } 
        //  sign4d
        for(int ii=0; ii<8; ii++)
        {
            top->sign4d_q[ii] = sign4d_qin[ii];
            if(top->sign4d_cs)
            {
               sign4d_qin[ii] = sign4d_b[top->sign4d_ar*8+ii];
               if(top->sign4d_we)
               {
                   sign4d_b[top->sign4d_aw*8+ii] = top->sign4d_d[ii];
               }
            } 
        }
        tick();
        rtl_cycle++;
    }
	tick();
    num_rtl = top->out_ecc ;
    tick();
}
#endif


typedef struct input_struct{
int      idx;
int     *encoded_bit;
char    *lratio;
char    *dec_bit;
unsigned long long *dec_cw ; 
int      block_i;
int      block_err;
int      errbit_cnt;
} pthrd_input;


void sim_burst(pthrd_input *input)
{
        int          idx           = input->idx;
        int         *encoded_bit   = input->encoded_bit;
        char        *lratio        = input->lratio;
        char        *dec_bit       = input->dec_bit;
        unsigned long long *dec_cw = input->dec_cw ; 
        int          jj, kk, dec_ok, cycle, num_dec ;

        int ii         = 0;
        int step       = 5;
        int max_inj    = 135;
        int max_ii     = (int)((max_inj/1.0/step)+2)*(int)((var_N/4.0/step)+2);
        cout << ">>> Running Burst Error Simulation...max inject = "<< max_inj << endl;
        if((*p_magic_dec) == 0x4130c50a100f0af7ULL)
        {
            printf("Warning: magic_dec is not for burst noise (NOT OPIMIZED). Plz contact NvLDPC-WSH author.\n");
        }           
        point_plot *result = (point_plot *)malloc(max_ii * sizeof(point_plot));

        for (int err_start = 0; err_start < var_N; err_start+=(step*4)) 
        {
            for (int num_inject = 5; num_inject <= max_inj; num_inject+=step) 
            {
                bpsk_burst(encoded_bit, lratio, err_start, num_inject);

                dec_ok = decoder(lratio, dec_bit, cycle, num_dec);

                // use ip run clock = 600M Hz
                result[ii].x = err_start;
                result[ii].y = num_inject;
                result[ii].v = cycle*1000.0/600 ;
                ii++;

                if((num_inject!=num_dec)&&(num_dec!=65535))
                {
                    for(int kk=0; kk<(int)(var_N/64); kk++)
                    {
                        int idx = (kk*64+check_M)%var_N ;
                        unsigned long long hb_tmp   = 0;
                        for(int jj=0; jj<64; jj++)
                        {
                            if( dec_bit[idx+jj]<0 )       hb_tmp |= (0x1ULL<<jj);
                        }
                        dec_cw[kk]  = hb_tmp ;
                    }
		            // need crc help 
                    dec_ok &= info_source( dec_cw, var_N - check_M, 0);
   
                    if(dec_ok==1)   printf("\n**start=%d | num_dec= %d, gold %d\n", err_start, num_dec, num_inject);
                    //exit(0);
                }
            }
            cout << "err_start = " << err_start << endl;
        }
        plot_burst( result, ii);
        cout << ">>> Burst simulation completed. " << endl;
        exit(0);
}

void job_thread(pthrd_input *input)
{
    int          idx           = input->idx;
    int         *encoded_bit   = input->encoded_bit;
    char        *lratio        = input->lratio;
    char        *dec_bit       = input->dec_bit;
    unsigned long long *dec_cw = input->dec_cw ; 
    __m256i     *m256z       ; 
    int          cycle , rtl_cycle, num_rtl;
    int          ii, jj, kk, this_err, ans_wrong=0, num_awgn, dec_ok, num_dec; 
    
    input->block_err  = 0;
    input->errbit_cnt = 0;
    for( ii=0; (ii<(test_per_msg*(1+1)))&&(input->block_err<min_error); ii++)
    {
         bpsk_awgn( m256z, idum, var, encoded_bit, lratio, num_awgn);  

         dec_ok = decoder( lratio, dec_bit, cycle, num_dec);

         if((dec_ok==1)&&(num_dec!=num_awgn))
         {
             for(int kk=0; kk<(int)(var_N/64); kk++)
             {
                 int idx = (kk*64+check_M)%var_N ;
                 unsigned long long hb_tmp   = 0;
                 for(int jj=0; jj<64; jj++)
                 {
                     if( dec_bit[idx+jj]<0 )       hb_tmp |= (0x1ULL<<jj);
                 }
                 dec_cw[kk]  = hb_tmp ;
             }
             // need crc help
             dec_ok &= info_source( dec_cw, var_N - check_M, 0);
             if(dec_ok==0)   num_dec = 65535 ;
         } 
         #ifndef NO_VERILATOR
         top_dec( lratio, rtl_cycle, num_rtl);
         
         // use ip run clock = 600M Hz
         printf("%3ld th, ecc=%3d, throughput= %4d MBs (%4d cycles), ", longi+ii, num_dec, (int)(var_N*600/8/cycle), cycle);
         if(((cycle!=rtl_cycle)||(num_dec!=num_rtl))&&(dec_ok==1))           
         { 
             printf("\n** Mismatch!!! cycle: c %d vs rtl %d, ", cycle, rtl_cycle);
             printf(" num_ecc: c %d vs rtl %d, crc_ok = %d\n", num_dec, num_rtl, dec_ok);
             //exit(0);
         } 
	     else 
	     {
	         if(num_dec==65535)           printf("init_err= %3d", num_awgn);
	         else                         printf("eq init");
	     }
	     printf("\n");
         cnt_plot[0][longi+ii] = num_awgn ;
         cnt_plot[1][longi+ii] = cycle    ;
         #endif
         //  ---------------------
         //   statistics summary
         //  ---------------------      
         if( dec_ok==0 )
         {
             if(longi>test_per_msg)     cout<<num_awgn<<", "<<input->block_err<<'/'<<ii<<endl;
             input->errbit_cnt += num_awgn;
             input->block_err ++;
             cnt_uncor[num_awgn-1]++;
         }
         else  cnt_cor[num_awgn-1]++;  
         
         if(ii==(test_per_msg*(idx+1)-1))   cout<<input->errbit_cnt<<':'<<input->block_err<<':'<<ii<<endl;      
    }
    input->block_i = ii ;
}

int main(int argc, char** argv)
{
    #ifndef NO_VERILATOR
    Verilated::commandArgs(argc, argv);
    #ifdef DUMP_VCD
    Verilated::traceEverOn(true);
    #endif  
    #endif

    libwsh = dlopen("./libwsh.so", RTLD_NOW);
    if (!libwsh) { fprintf(stderr, "dlopen: %s\n", dlerror()); return 1; }

    decoder = reinterpret_cast<type_dec>(dlsym(libwsh, "decoder"));
    encoder = reinterpret_cast<type_enc>(dlsym(libwsh, "encoder"));
    p_var_N      = (int *)dlsym(libwsh, "var_N");
    p_check_M    = (int *)dlsym(libwsh, "check_M");
    p_max_iter   = (int *)dlsym(libwsh, "max_iter");
    p_magic_dec  = (unsigned long long *)dlsym(libwsh, "magic_dec");
    if (!decoder || !encoder || !p_var_N || !p_check_M || !p_max_iter || !p_magic_dec) {
        fprintf(stderr, "dlsym failed\n"); return 1;
    }
    
    int  errbit_cnt , block_err , error_limit ;
    int  j , k ;
    double  all, sn , noise_var2;  
    char  report[100], run_burst;
    ofstream  outFile , hstFile ;   
    pthrd_input  pd_in[1];
    //  --------------
    //    init
    //  --------------
    mode_select    = 0 ;
    run_burst      = 0 ;
    (*p_max_iter)  = 36;
    (*p_magic_dec) = 0x4130c50a100f0af7ULL;  // Very Important!!  need to optimize !!

    if(argc>=2)    
    {
        for (int i = 1; i < argc; i++) 
        {
           if (std::string(argv[i]) == "burst" )    run_burst   = 1;
           if (std::string(argv[i]) == "m1" )       mode_select = 1;
           if (std::string(argv[i]) == "m2" )       mode_select = 2;
           if (std::string(argv[i]) == "m3" )       mode_select = 3;
        }
    }
    // ------------------
    //     
    // ------------------
    encoder ( "LDPC_QLC_TLC_SHWu.txt", 0, mode_select);    
    idum   = (long *)malloc(   1*sizeof(long) ); 
    *idum = -260205; 
    sprintf( report, "report%d_%d_QC%d_DEG4.txt", var_N, var_N - check_M, 64); 
    outFile.open(report);
    if(!outFile)
    {
        cout << "Failed to open "<< report << endl;
        exit(0);   
    } 
    cw_bit               = (unsigned long long *) malloc(sizeof(unsigned long long) * (int)(var_N/64) );     
    encoded_bit          = (int    *)malloc( var_N    *sizeof(int )  );   
    cnt_cor              = (int    *)malloc( max_hist *sizeof(int ) );
    cnt_uncor            = (int    *)malloc( max_hist *sizeof(int ) );  
    cnt_alias            = (int    *)malloc( max_hist *sizeof(int ) );
    pd_in[0].lratio      = (char   *)malloc( var_N    *sizeof(char) );
    pd_in[0].dec_bit     = (char   *)malloc( var_N    *sizeof(char) );
    pd_in[0].dec_cw      = (unsigned long long *) malloc(sizeof(unsigned long long) * (int)(var_N/64) );     
    pd_in[0].idx         = 0;
    pd_in[0].encoded_bit = encoded_bit ;
    // ------------------
    //     
    // ------------------
    info_source( cw_bit, var_N - check_M, 1);
    // ------------------
    //     
    // ------------------   
    // Notice : parity bits are put in the front of cw_bit.
    //       so data  bits start from cw_bit[ check_M/64 ] to cw_bit[ var_N/64 -1 ]
    encoder( "LDPC_QLC_TLC_SHWu.txt", cw_bit, mode_select); 
    
    for (j = 0; j < var_N; j = j + 64) 
    {
        for (k = 0; k < 64; k++) 
        {
            encoded_bit[j+k] = (int)((cw_bit[(int)(j/64)]>>k)&1);
        }
    } 
    if(run_burst==1)      sim_burst( &(pd_in[0]) );

    #ifndef NO_VERILATOR
    top = new Vldpc_wsh;
    #ifdef DUMP_VCD
    tfp = new VerilatedVcdC;
    top->trace(tfp, 99);
    tfp->open("ldpc_wsh.vcd");
    #endif
    top_init(mode_select);
    top_enc (cw_bit, mode_select);

    snr_runs     = 50 ;
    test_per_msg = snr_runs/2+1;
    k = 1600; //(int)((sn_end-sn_start)/sn_step)*2*test_per_msg+2;
    cnt_plot     = (int   **)malloc( 2 *sizeof(int *));
    cnt_plot[0]  = (int    *)malloc( k *sizeof(int ) );
    cnt_plot[1]  = (int    *)malloc( k *sizeof(int ) );
    for( j=0; j<k; j++ )   cnt_plot[0][j] = 0;
    for( j=0; j<k; j++ )   cnt_plot[1][j] = 0;
    for( sn=sn_end,   longi=0; sn>=sn_start; sn=sn-sn_step )
    #else
    if((*p_magic_dec) == 0x4130c50a100f0af7ULL)
    {
        printf("Warning: magic_dec is not for random noise (NOT OPIMIZED). Plz contact NvLDPC-WSH author.\n");
    }
    for( sn=sn_start, longi=0; sn<=sn_end  ; sn=sn+sn_step, longi=0 )
    #endif
    {
        noise_var2  = 0.5*pow(10,(sn/-10))*(static_cast<double>(var_N)/static_cast<double>(var_N-check_M));
        var         = sqrt( noise_var2 );
        binary_flip = (int)(65536.0*0.5*erfc(1.0/var/sqrt(2)));    
        seflp       = (int)(binary_flip*( 1 - RATIO_STRONG_ERROR)); 
        scflp       = (int)(binary_flip+(65535-binary_flip)*RATIO_STRONG_CORRECT);  
        errbit_cnt  = 0;
        block_err   = 0;    
        error_limit = min_error;             
        for( j=0; j<max_hist; j++ )
        {
            cnt_cor[j]    = 0;
            cnt_uncor[j]  = 0;
            cnt_alias[j]  = 0;
        }
        cout <<"max_iter= " <<(*p_max_iter) << ", SNR= "<< sn <<" db"<<endl;
        //  ---------------
        //    LDPC main
        //  ---------------        
        while( (longi<min_loop)||(block_err<error_limit) )
        {
            job_thread( &(pd_in[0]) );

            errbit_cnt += pd_in[0].errbit_cnt;
            block_err  += pd_in[0].block_err;
            longi      += pd_in[0].block_i;
            if(  longi >  snr_runs     )      break;                          
            if(  longi >= test_per_msg )      cout << errbit_cnt << ':' << block_err << ':' << longi << endl;
            if( (longi%(test_per_msg*(1+1)*5))==0 )
            {
                error_limit = 40 ; 
                
                hstFile.open ("./hstg.txt");
                write_report(hstFile, sn, errbit_cnt, block_err, longi, 0);
                hstFile.close(); 
            }
        } 
        write_report(outFile, sn, errbit_cnt, block_err, longi, 1);
    }
    plot_func();
    return 0;
}
