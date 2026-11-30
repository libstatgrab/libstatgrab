# Makefile for libstatgrab/docs/libstatgrab
# https://libstatgrab.org/

doc_subdir =	libstatgrab
doc_sources =	libstatgrab.adoc sg_comp_init.adoc sg_get_cpu_stats.adoc \
		sg_get_disk_io_stats.adoc sg_get_error.adoc sg_get_fs_stats.adoc \
		sg_get_host_info.adoc sg_get_load_stats.adoc sg_get_mem_stats.adoc \
		sg_get_network_iface_stats.adoc sg_get_network_io_stats.adoc \
		sg_get_page_stats.adoc sg_get_process_stats.adoc \
		sg_get_user_stats.adoc sg_init.adoc sg_internal-intro.adoc \
		sg_intro.adoc sg_lock_mutex.adoc sg_set_error.adoc \
		sg_update_string.adoc sg_vector_create.adoc

if MANPAGES
dist_man3_MANS = $(doc_sources:.adoc=.3)
endif

include $(top_srcdir)/docs/docs.am
