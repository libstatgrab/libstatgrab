# Makefile for libstatgrab/docs/statgrab
# https://libstatgrab.org/

doc_subdir =	statgrab
doc_sources =	statgrab.adoc statgrab-make-mrtg-config.adoc \
		statgrab-make-mrtg-index.adoc

if MANPAGES
if STATGRAB
dist_man1_MANS = $(doc_sources:.adoc=.1)
endif
endif

include $(top_srcdir)/docs/docs.am
