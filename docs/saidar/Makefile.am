# Makefile for libstatgrab/docs/saidar
# https://libstatgrab.org/

doc_subdir =	saidar
doc_sources =	saidar.adoc

if MANPAGES
if SAIDAR
dist_man1_MANS = $(doc_sources:.adoc=.1)
endif
endif

include $(top_srcdir)/docs/docs.am
