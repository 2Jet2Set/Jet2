; Layout: stand-in (CRI's commons, defined in one object; each is a tentative definition of the member that owns it)
; CRI/data_00269A40
; The linker gives every library's commons one run behind all of .bss, in the reverse of the order it read them
; (docs/layout.md, "`.bss` and commons"), so they stand here last address first, each with the room up to the next.
; A name is the CRI SDK library's where a relocation names the address. _cri_commons is the name the link loads
; this object by.
	.386

; Address: 0x0027DBA8
; Symbol: _adxt_time_unit
COMM NEAR _adxt_time_unit:BYTE:8

; Address: 0x0027DBA4
; Symbol: _adxt_detach_func_MAYBE
COMM NEAR _adxt_detach_func_MAYBE:BYTE:4

; Address: 0x0027DBA0
; Symbol: _adxt_diff_av
COMM NEAR _adxt_diff_av:BYTE:4

; Address: 0x0027D120
; Symbol: _adxt_obj
COMM NEAR _adxt_obj:BYTE:2688

; Address: 0x0027D104
; Symbol: _adxm_vsync_thrdhn2_MAYBE
COMM NEAR _adxm_vsync_thrdhn2_MAYBE:BYTE:4

; Address: 0x0027D100
; Symbol: _adxm_vsync_tid2_MAYBE
COMM NEAR _adxm_vsync_tid2_MAYBE:BYTE:4

; Address: 0x0027D0FC
; Symbol: _adxm_vsync_thrdhn
COMM NEAR _adxm_vsync_thrdhn:BYTE:4

; Address: 0x0027D0F8
; Symbol: _adxm_cur_prio
COMM NEAR _adxm_cur_prio:BYTE:4

; Address: 0x0027D0F4
; Symbol: _adxm_mwidle_tid
COMM NEAR _adxm_mwidle_tid:BYTE:4

; Address: 0x0027D0F0
; Symbol: _adxm_main_thrdhn
COMM NEAR _adxm_main_thrdhn:BYTE:4

; Address: 0x0027D0EC
; Symbol: _adxm_vsync_tid
COMM NEAR _adxm_vsync_tid:BYTE:4

; Address: 0x0027D0E8
; Symbol: _adxm_mwidle_thrdhn
COMM NEAR _adxm_mwidle_thrdhn:BYTE:4

; Address: 0x0027D0E4
; Symbol: _adxm_safe_tid
COMM NEAR _adxm_safe_tid:BYTE:4

; Address: 0x0027D0E0
; Symbol: _adxm_safe_thrdhn
COMM NEAR _adxm_safe_thrdhn:BYTE:4

; Address: 0x0027C720
; Symbol: _adxsjd_obj
COMM NEAR _adxsjd_obj:BYTE:2496

; Address: 0x0027BD20
; Symbol: _adxstmf_obj
COMM NEAR _adxstmf_obj:BYTE:2560

; Address: 0x0027BC20
; Symbol: _adxerr_msg
COMM NEAR _adxerr_msg:BYTE:256

; Address: 0x0027BC10
; Symbol: _adxt_dbg_rna_ndata
COMM NEAR _adxt_dbg_rna_ndata:BYTE:16

; Address: 0x0027BC0C
; Symbol: _adxt_dbg_nch
COMM NEAR _adxt_dbg_nch:BYTE:4

; Address: 0x0027BC08
; Symbol: _adxt_dbg_ndt
COMM NEAR _adxt_dbg_ndt:BYTE:4

; Address: 0x0027BC04
; Symbol: _mwg_rna_tcnt1_MAYBE
COMM NEAR _mwg_rna_tcnt1_MAYBE:BYTE:4

; Address: 0x0027BC00
; Symbol: _mwg_rna_tcnt0_MAYBE
COMM NEAR _mwg_rna_tcnt0_MAYBE:BYTE:4

; Address: 0x0027B1C0
; Symbol: _mwRnaInstances
COMM NEAR _mwRnaInstances:BYTE:2624

; Address: 0x0027A9A0
; Symbol: _mwg_rna_zero_adpcm
COMM NEAR _mwg_rna_zero_adpcm:BYTE:2080

; Address: 0x0027A180
; Symbol: _mwg_rna_zero
COMM NEAR _mwg_rna_zero:BYTE:2080

; Address: 0x00277180
; Symbol: _sjrbf_obj
COMM NEAR _sjrbf_obj:BYTE:12288

; Address: 0x00276D00
; Symbol: _sjmem_obj
COMM NEAR _sjmem_obj:BYTE:1152

; Address: 0x00276C00
; Symbol: _wxci_buf
COMM NEAR _wxci_buf:BYTE:256

; Address: 0x00273780
; Symbol: _wxci_obj
COMM NEAR _wxci_obj:BYTE:13440

; Address: 0x00273640
; Symbol: _wxci_err_str
COMM NEAR _wxci_err_str:BYTE:320

; Address: 0x00273620
; Symbol: _wxci_ticksPerMs
COMM NEAR _wxci_ticksPerMs:BYTE:32

; Address: 0x00272D60
; Symbol: _mfci_obj
COMM NEAR _mfci_obj:BYTE:2240

; Address: 0x00272C20
; Symbol: _mfci_err_str
COMM NEAR _mfci_err_str:BYTE:320

; Address: 0x00272C00
; Symbol: _mwg_ds_dsound
COMM NEAR _mwg_ds_dsound:BYTE:32

; Address: 0x00272900
; Symbol: _mwg_ds_obj
COMM NEAR _mwg_ds_obj:BYTE:768

; Address: 0x002728E0
; Symbol: _mwg_ds_wait_ticks
COMM NEAR _mwg_ds_wait_ticks:BYTE:32

; Address: 0x002728C0
; Symbol: _svm_exec_cnt
COMM NEAR _svm_exec_cnt:BYTE:32

; Address: 0x002727C0
; Symbol: _svmerr_msg
COMM NEAR _svmerr_msg:BYTE:256

; Address: 0x002727A0
; Symbol: _svm_svr_exec_flag
COMM NEAR _svm_svr_exec_flag:BYTE:32

; Address: 0x0026E420
; Symbol: _lsc_obj
COMM NEAR _lsc_obj:BYTE:17280

; Address: 0x0026D0A0
; Symbol: _adxf_obj
COMM NEAR _adxf_obj:BYTE:4992

; Address: 0x0026CCA0
; Symbol: _adxf_ptinfo
COMM NEAR _adxf_ptinfo:BYTE:1024

; Address: 0x0026CC60
; Symbol: _adxf_cmd_ncall
COMM NEAR _adxf_cmd_ncall:BYTE:64

; Address: 0x0026CC44
; Symbol: _adxf_ocbi_fg
COMM NEAR _adxf_ocbi_fg:BYTE:4

; Address: 0x0026CC40
; Symbol: _adxf_hstry_no
COMM NEAR _adxf_hstry_no:BYTE:4

; Address: 0x0026BC40
; Symbol: _adxf_cmd_hstry
COMM NEAR _adxf_cmd_hstry:BYTE:4096

; Address: 0x0026BC20
; Symbol: _adxf_flno
COMM NEAR _adxf_flno:BYTE:32

; Address: 0x0026B020
; Symbol: _sjuni_obj
COMM NEAR _sjuni_obj:BYTE:3072

; Address: 0x0026A4A0
; Symbol: _adxb_obj
COMM NEAR _adxb_obj:BYTE:2944

; Address: 0x0026A484
; Symbol: _ahxdetachfunc_MAYBE
COMM NEAR _ahxdetachfunc_MAYBE:BYTE:4

; Address: 0x0026A480
; Symbol: _ahxexecfunc
COMM NEAR _ahxexecfunc:BYTE:4

; Address: 0x0026A380
; Symbol: _lsc_err_msg
COMM NEAR _lsc_err_msg:BYTE:256

; Address: 0x0026A280
; Symbol: _mwg_rna_err_msg
COMM NEAR _mwg_rna_err_msg:BYTE:256

; Address: 0x0026A080
; Symbol: _mwg_dmy_obj
COMM NEAR _mwg_dmy_obj:BYTE:512

; Address: 0x00269D80
; Symbol: _wxfic_obj
COMM NEAR _wxfic_obj:BYTE:768

; Address: 0x00269A40
; Symbol: _adxpd_obj
COMM NEAR _adxpd_obj:BYTE:832

PUBLIC _cri_commons
_cri_commons = 0

	end
