human_arch	= PowerPC 64el
build_arch	= powerpc
defconfig	= pseries_le_defconfig
flavours	= next
build_image	= vmlinux.strip
kernel_file     = arch/powerpc/boot/vmlinux.strip
install_file	= vmlinux
no_dumpfile	= true
do_extras_package = true
opal_signed       = false
do_tools_usbip    = true
do_tools_cpupower = true
do_tools_perf	  = true
do_tools_perf_jvmti = true
do_tools_bpftool  = true

#do_flavour_image_package = false

# next
do_doc_package		= false
do_libc_dev_package	= false
do_source_package	= false
do_tools_hyperv		= false
