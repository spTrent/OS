PDFLATEX ?= pdflatex
TECTONIC ?= tectonic
ROOT := $(abspath ../../..)
BUILD := $(ROOT)/tmp/lab678-report
FONTS := $(ROOT)/tmp/pdfs/reports/texmf

.PHONY: pdf
pdf:
	mkdir -p "$(BUILD)" "$(ROOT)/output/pdf"
	@if command -v "$(PDFLATEX)" >/dev/null 2>&1; then \
		TEXMFHOME="$(FONTS)" $(PDFLATEX) -interaction=nonstopmode -halt-on-error -output-directory="$(BUILD)" report.tex && \
		TEXMFHOME="$(FONTS)" $(PDFLATEX) -interaction=nonstopmode -halt-on-error -output-directory="$(BUILD)" report.tex; \
	elif command -v "$(TECTONIC)" >/dev/null 2>&1; then \
		$(TECTONIC) -X compile --outdir "$(BUILD)" report.tex; \
	else \
		echo "Error: neither pdflatex nor tectonic found" >&2; exit 1; \
	fi
	cp "$(BUILD)/report.pdf" "$(ROOT)/output/pdf/lab678_report.pdf"
