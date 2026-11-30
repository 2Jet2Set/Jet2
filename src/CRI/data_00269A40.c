// Layout: stand-in (CRI's commons, which come out at these addresses only from a library link; pinned by address)
/* JSRF Decompilation: CRI/data_00269A40.c
CRI's commons: the tentative definitions of its objects, which the linker puts behind every object's .bss, one
run per library, in the reverse of the order it read them (adx_xpnd.obj's first, adx_tlk.obj's last;
docs/layout.md, "`.bss` and commons"). With every object on the command line CRI's run would follow the
runtime's, so they are spelled out in address order; the sizes run to the next address. A name is the CRI
SDK library's where a relocation names the address. */

// Address: 0x00269A40
unsigned int adxpd_obj[208] = {0};

// Address: 0x00269D80
unsigned int wxfic_obj[192] = {0};

// Address: 0x0026A080
unsigned int mwg_dmy_obj[128] = {0};

// Address: 0x0026A280
unsigned int mwg_rna_err_msg[64] = {0};

// Address: 0x0026A380
unsigned int lsc_err_msg[64] = {0};

// Address: 0x0026A480
unsigned int ahxexecfunc[1] = {0};

// Address: 0x0026A484
unsigned int ahxdetachfunc_MAYBE[7] = {0};

// Address: 0x0026A4A0
unsigned int adxb_obj[736] = {0};

// Address: 0x0026B020
unsigned int sjuni_obj[768] = {0};

// Address: 0x0026BC20
unsigned int adxf_flno[8] = {0};

// Address: 0x0026BC40
unsigned int adxf_cmd_hstry[1024] = {0};

// Address: 0x0026CC40
unsigned int adxf_hstry_no[1] = {0};

// Address: 0x0026CC44
unsigned int adxf_ocbi_fg[7] = {0};

// Address: 0x0026CC60
unsigned int adxf_cmd_ncall[16] = {0};

// Address: 0x0026CCA0
unsigned int adxf_ptinfo[256] = {0};

// Address: 0x0026D0A0
unsigned int adxf_obj[1248] = {0};

// Address: 0x0026E420
unsigned int lsc_obj[4320] = {0};

// Address: 0x002727A0
unsigned int svm_svr_exec_flag[8] = {0};

// Address: 0x002727C0
unsigned int svmerr_msg[64] = {0};

// Address: 0x002728C0
unsigned int svm_exec_cnt[8] = {0};

// Address: 0x002728E0
unsigned int mwg_ds_wait_ticks[8] = {0};

// Address: 0x00272900
unsigned int mwg_ds_obj[192] = {0};

// Address: 0x00272C00
unsigned int mwg_ds_dsound[8] = {0};

// Address: 0x00272C20
unsigned int mfci_err_str[64] = {0};

// Address: 0x00272D20
unsigned int mfci_tmp_MAYBE[16] = {0};

// Address: 0x00272D60
unsigned int mfci_obj[560] = {0};

// Address: 0x00273620
unsigned int wxci_ticksPerMs[8] = {0};

// Address: 0x00273640
unsigned int wxci_err_str[64] = {0};

// Address: 0x00273740
unsigned int wxci_tmp_MAYBE[16] = {0};

// Address: 0x00273780
unsigned int wxci_obj[3360] = {0};

// Address: 0x00276C00
unsigned int wxci_buf[64] = {0};

// Address: 0x00276D00
unsigned int sjmem_obj[288] = {0};

// Address: 0x00277180
unsigned int sjrbf_obj[3072] = {0};

// Address: 0x0027A180
unsigned int mwg_rna_zero[520] = {0};

// Address: 0x0027A9A0
unsigned int mwg_rna_zero_adpcm[520] = {0};

// Address: 0x0027B1C0
unsigned int mwRnaInstances[656] = {0};

// Address: 0x0027BC00
unsigned int mwg_rna_tcnt0_MAYBE[1] = {0};

// Address: 0x0027BC04
unsigned int mwg_rna_tcnt1_MAYBE[1] = {0};

// Address: 0x0027BC08
unsigned int adxt_dbg_ndt[1] = {0};

// Address: 0x0027BC0C
unsigned int adxt_dbg_nch[1] = {0};

// Address: 0x0027BC10
unsigned int adxt_dbg_rna_ndata[4] = {0};

// Address: 0x0027BC20
unsigned int adxerr_msg[64] = {0};

// Address: 0x0027BD20
unsigned int adxstmf_obj[640] = {0};

// Address: 0x0027C720
unsigned int adxsjd_obj[624] = {0};

// Address: 0x0027D0E0
unsigned int adxm_safe_thrdhn[1] = {0};

// Address: 0x0027D0E4
unsigned int adxm_safe_tid[1] = {0};

// Address: 0x0027D0E8
unsigned int adxm_mwidle_thrdhn[1] = {0};

// Address: 0x0027D0EC
unsigned int adxm_vsync_tid[1] = {0};

// Address: 0x0027D0F0
unsigned int adxm_main_thrdhn[1] = {0};

// Address: 0x0027D0F4
unsigned int adxm_mwidle_tid[1] = {0};

// Address: 0x0027D0F8
unsigned int adxm_cur_prio[1] = {0};

// Address: 0x0027D0FC
unsigned int adxm_vsync_thrdhn[1] = {0};

// Address: 0x0027D100
unsigned int adxm_vsync_tid2_MAYBE[1] = {0};

// Address: 0x0027D104
unsigned int adxm_vsync_thrdhn2_MAYBE[7] = {0};

// Address: 0x0027D120
unsigned int adxt_obj[672] = {0};

// Address: 0x0027DBA0
unsigned int adxt_diff_av[1] = {0};

// Address: 0x0027DBA4
unsigned int adxt_detach_func_MAYBE[1] = {0};

// Address: 0x0027DBA8
unsigned int adxt_time_unit[6] = {0};
